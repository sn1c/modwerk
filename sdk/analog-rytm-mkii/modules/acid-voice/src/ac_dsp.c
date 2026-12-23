/* SPDX-License-Identifier: GPL-3.0-or-later */
/* SY ACID's voice (ac_dsp.h). 32-bit fixed point throughout: the core has no FPU and the
 * module links no libgcc, so no float, no 64-bit division and no clz call at run time.
 *
 * Pitch is the note's ratio times 2^(TUN + glide). A hit after a slide trig keeps the
 * oscillator and adds the old note's distance to the glide, which then falls to 0 with
 * SLD's time constant, as a 303's slide does in its pitch CV. Any other hit jumps to the
 * note at once.
 *
 * The accent's envelope jumps to 1 on an accented trig and falls with ADC's time
 * constant (ADC 127 holds it); the output's gain is 1 + accent x ACC, up to 2 (+6 dB).
 *
 * The oscillator is one phase: the saw falls at its wrap, the square is Open303's 303 square
 * (a rise at half the period, a tanh-shaped fall at 31/32 of it, high 47 % of the period), and
 * the sub flips at each wrap (an octave down). Every hard edge gets a two-sample polyBLEP; the
 * square's fall is one too above 343 Hz, where its tanh is under two samples wide. WAV
 * crossfades saw to square; DRV drives a cubic soft clip.
 *
 * With ac_knobs.filter the voice is Open303's TB-303 model (MIT, Robin Schmidt 2009):
 * - a 44.5 Hz high pass, then the TB_303 mode of its TeeBeeFilter, then high passes at 24 Hz
 *   and 37 Hz (the second stands for Open303's 7.5 Hz notch, within 0.2 dB from 30 Hz up), four coupled stages
 *   like the 303's diode ladder with the fourth fed back through a 150 Hz high pass, run
 *   twice a sample (96 kHz) on the held input, the two outputs averaged. Its coefficient,
 *   feedback and make-up gain against cutoff come from ac_tb_table.h, and RES is skewed as
 *   Open303's is; the gain also makes up the pass band the larger 96 kHz feedback takes away. Where the feedback meets the input the sum is held to 3x the input's
 *   range, which only a filter past self-oscillation reaches.
 * - the cutoff is CUT's 314 Hz .. 2.4 kHz times 2^(s (env - o) + ACC x sweep), with
 *   Open303's measured scale s and offset o from ENV and CUT (0.7 to 5 octaves). The
 *   envelope restarts on every hit that does not slide and falls with DEC's time constant
 *   (200 ms .. 2 s), 200 ms for an accented note; the sweep is the accented note's
 *   envelope through a 15 ms lag.
 * - the gain is amp + 0.45 env, plus 4 x ACC x env on an accented note, where amp is Open303's
 *   amp envelope: 1 at a hit that does not slide, falling with a 1.23 s time constant.
 * The coefficients are computed a block at a time and ramped across it. */
#include "ac_dsp.h"
#include "ac_tb_table.h"
#include "modwerk/dsp.h"

#define Q31(x) ((int32_t)((x) * 2147483648.0))
#define HALF (1 << 30)
#define OCT (1 << 24)

#define INC_C3 11704929              /* note 60 plays C3 (130.81 Hz): a whole uint32 a period */
#define INC_MAX 0x40000000u          /* 12 kHz: the BLEP's two regions never meet */
/* Open303's 303 square, -tanh(70 saw + 4.37): a hard rise at half the period, and a fall
 * of -tanh(140 x the phase from 31/32), high 47 % of the period */
#define SQ_RISE 0x80000000u
#define SQ_FALL 0xf8000000u
#define SQ_SPAN 92000000             /* the fall's half width, |140 x phase| < 3 */
#define SQ_SOFT_INC 30700000u        /* above it (343 Hz) the fall is under 2 samples: a hard step */
#define GLIDE_MAX (4 * OCT)
#define SMOOTH 3                     /* knobs: a one-pole of 1/8 a block */
/* a block is 2/3 ms: k = (2/3 ms) / tau, Q24 */
#define BLOCK_MS_Q24 11184811u
/* SLD: tau = 200 ms x (sld / 127)^2, so k = BLOCK_MS_Q24 x 127^2 / 200 / sld^2 */
#define GLIDE_NUM ((uint32_t)(11184811.0 * 16129.0 / 200.0))

/* the filter (Open303's constants) */
#define Q24(x) ((int32_t)((x) * 16777216.0))
#define LOG2_314 Q24(8.294621)          /* CUT 0: 314 Hz, log2 Hz */
#define CUT_STEP Q24(2.930625 / 127)    /* CUT 127: 2394 Hz */
#define S_LO_E Q24(3.773996325111173 / 127)     /* the envelope's scale at CUT 0: a step of ENV */
#define S_LO Q24(0.736965594166206)
#define S_HI_E Q24(4.194548788411135 / 127)     /* and at CUT 127 */
#define S_HI Q24(0.864344900642434)
#define OFF Q31(0.294391201442418)      /* the envelope's offset, and a step of CUT's */
#define OFF_CUT Q31(0.048292930943553 / 127)
#define PRE_HP Q31(0.0058064)           /* 1 - exp(-w): 44.5 Hz at 48 kHz */
#define FB_HP Q31(0.0097701)            /* 150 Hz at 96 kHz */
#define POST_HP Q31(0.0031586)          /* 24.2 Hz at 48 kHz */
#define POST_HP2 Q31(0.0048839)         /* 37.4 Hz */
#define SWEEP_K Q31(0.0444444)          /* (2/3 ms) / 15 ms */
#define AMP_K Q31(0.00054201)           /* (2/3 ms) / 1230 ms */
#define FRQ_OCTAVE 6144                 /* the analog FRQ word: (FRQ - 0x4000) x 2 in 8.8, a semitone a step */
#define DEC_200 ((int32_t)((11184811u / 200u) << 7))   /* the envelope's fall a block at 200 ms */
#define DEC_DECADE Q24(3.321928 / 127)  /* DEC 127 is ten times as long */
#define UNIT_SHIFT 4                    /* the ladder's input: the oscillator / 16, 1/32 of full scale */
#define Y0_MAX (3 << (31 - 5))          /* the ladder's input held to 3 units */
#define FB_MAX ((4 << (31 - 5)) >> 6)   /* the feedback, / 64, held to 4 units */
#define AMP_NORM Q31(1.0 / 1.45)        /* a plain note's peak gain, 1.45, to 1 */

/* 2^f on [0, 1) as 1 + f P(f), P a cubic fitted within 0.035 cents */
int32_t ac_exp2_q30(int32_t oct, int *shift)
{
    int32_t f = (int32_t)(((uint32_t)oct & 0xffffffu) << 7);
    int32_t p = Q31(0.6931088389753985) + qmul(f, Q31(0.24079678966967555) + qmul(f, Q31(0.053284598069389254)
                + qmul(f, Q31(0.012770028800595289))));
    *shift = oct >> 24;
    return HALF + (qmul(f, p) >> 1);
}

/* log2 of a Q28 ratio, Q24: log2(1 + f) as f Q(f), Q a quartic within 0.2 cents (halved,
 * as Q(0) is past 1) */
int32_t ac_log2_q24(int32_t ratio)
{
    if (ratio <= 0)
        return -GLIDE_MAX;
    uint32_t m = (uint32_t)ratio;
    int e = 3;                       /* bit 31 of a Q28 is 2^3 */
    while (!(m & 0x80000000u)) {
        m <<= 1;
        e--;
    }
    int32_t f = (int32_t)((m << 1) >> 1);   /* the mantissa past its 1, Q31 */
    int32_t q = Q31(1.4424324944310027 / 2) + qmul(f, Q31(-0.7147025751313733 / 2) + qmul(f, Q31(0.4346823391309669 / 2)
                + qmul(f, Q31(-0.21922114935573403 / 2) + qmul(f, Q31(0.05697364622197044 / 2)))));
    return (int32_t)((uint32_t)e << 24) + (qmul(f, q) >> 6);
}

static uint32_t shift_inc(uint32_t x, int e)
{
    if (e >= 0) {
        if (e > 30 || x > (INC_MAX >> e))
            return INC_MAX;
        return x << e;
    }
    return e < -31 ? 0 : x >> -e;
}

uint32_t ac_osc_inc(int32_t ratio, int32_t oct)
{
    int e;
    int32_t m = ac_exp2_q30(oct, &e);
    int32_t x = sshl(qmul(INC_C3, ratio), 3);   /* ratio is Q28 */
    x = sshl(qmul(x, m), 1);                    /* m is Q30 */
    uint32_t inc = shift_inc((uint32_t)x, e);
    return inc ? inc : 1;
}

int32_t ac_glide_k(int sld)
{
    if (sld <= 0)
        return MW_QMAX;
    uint32_t k = GLIDE_NUM / (uint32_t)(sld * sld);
    return k >= (1u << 24) ? MW_QMAX : (int32_t)(k << 7);
}

int32_t ac_accent_k(int adc)
{
    if (adc >= 127)
        return 0;                               /* held */
    uint32_t tau = 10u + (uint32_t)(990 * adc * adc) / 16129u;     /* 10 ms .. 1 s */
    uint32_t k = BLOCK_MS_Q24 / tau;
    return k >= (1u << 24) ? MW_QMAX : (int32_t)(k << 7);
}

static int32_t level(int knob);

/* the ladder's coefficients at a cutoff (log2 Hz, Q24), with RES's skewed r (Q31) */
void ac_tb_coeffs(int32_t log2_hz, int32_t r, struct ac_tb *c)
{
    int32_t x = log2_hz - AC_TB_LOG2_LO;
    int i = x < 0 ? 0 : x >> AC_TB_STEP_BITS;
    int32_t f = x < 0 ? 0 : (int32_t)(((uint32_t)x & ((1u << AC_TB_STEP_BITS) - 1)) << (31 - AC_TB_STEP_BITS));
    if (i >= AC_TB_N - 1) {
        i = AC_TB_N - 2;
        f = MW_QMAX;
    }
    c->b0 = ac_tb_b0[i] + qmul(ac_tb_b0[i + 1] - ac_tb_b0[i], f);
    int32_t kf = ac_tb_kf[i] + qmul(ac_tb_kf[i + 1] - ac_tb_kf[i], f);
    int32_t gf = ac_tb_gf[i] + qmul(ac_tb_gf[i + 1] - ac_tb_gf[i], f);
    int32_t kr = ac_tb_kr[i] + qmul(ac_tb_kr[i + 1] - ac_tb_kr[i], f);
    c->k = qmul(kf, r);
    int32_t t = qmul(gf - (1 << 28), r) + (1 << 28);    /* ((gf - 1) r + 1) (1 + r), Q28 */
    /* times (1 + k) / (1 + k at 192 kHz), Q30: 1 + k is Q25 from k / 64 in Q31 */
    int32_t ratio = ((1 << 25) + c->k) / (((1 << 25) + qmul(kr, r)) >> 15) << 15;
    c->g = qmul(t + qmul(t, r), ratio) * 2;
}

/* DEC: the envelope's tau, 200 ms x 10^(dec / 127) */
static int32_t decay_k(int dec)
{
    int e;
    int32_t m = ac_exp2_q30(-dec * DEC_DECADE, &e);    /* e <= 0 */
    return -e > 30 ? 0 : (int32_t)((uint32_t)sshl(qmul(DEC_200, m), 1) >> -e);
}

/* the cutoff, log2 Hz, Q24: CUT, then ENV's scale x (envelope - offset), then ACC x the sweep */
int32_t ac_cutoff(const struct ac_knobs *k, int32_t env, int32_t sweep)
{
    int32_t lo = k->env * S_LO_E + S_LO, hi = k->env * S_HI_E + S_HI;
    int32_t scale = lo + (hi - lo) / 127 * k->cut;
    int32_t off = OFF + k->cut * OFF_CUT;
    return LOG2_314 + k->cut * CUT_STEP + qmul(scale, env - off) + (qmul(sweep, level(k->acc)) >> 7);
}

/* Without the filter: the accent's sweep (its envelope through the 15 ms lag) x ACC, in units of
 * the analog filter's frequency word, up to an octave (Open303's accent, at ACC 127) */
int32_t ac_frq_offset(const struct ac_voice *s, const struct ac_knobs *k)
{
    return qmul(qmul(s->sweep, level(k->acc)), FRQ_OCTAVE);
}

/* the amp's gain, Q28: (amp + 0.45 env + 4 ACC env on an accented note) x AMP_NORM */
static int32_t amp_gain(const struct ac_voice *s, const struct ac_knobs *k)
{
    int32_t g = (s->amp >> 3) + (qmul(s->env, Q31(0.45)) >> 3) + (s->acc_on ? qmul(s->env, level(k->acc)) >> 1 : 0);
    return qmul(g, AMP_NORM);
}

/* TUN: 3/16 semitone a step, +-12 semitones */
static int32_t tune(int knob)
{
    return (int32_t)((uint32_t)(knob - 64) << 18);
}

static int32_t level(int knob)
{
    return knob >= 127 ? MW_QMAX : knob * 16909320;     /* 0..127 to 0..1, Q31 */
}

static void targets(const struct ac_knobs *k, int32_t *lvl, int32_t *drive)
{
    lvl[0] = level(127 - k->wav);
    lvl[1] = level(k->wav) >> 1;                        /* Open303 mixes its square at half */
    lvl[2] = level(k->sub);
    *drive = OCT + k->drv * 924660;             /* 1 .. 8, Q24 */
}

int ac_hit(struct ac_voice *s, const struct ac_knobs *k, unsigned flags)
{
    int legato = s->ready && s->slide_next;
    s->slide_next = (flags & AC_SLIDE) != 0;
    if (!s->ready) {
        s->phase = 0;
        s->count = 0;
        s->glide = 0;
        s->accent = 0;
        targets(k, s->lvl, &s->drive);
        s->ratio = k->ratio;
        for (int i = 0; i < 4; i++)
            s->y[i] = 0;
        s->fbl = 0;
        s->hpl = 0;
        s->phl = 0;
        s->ph2 = 0;
        s->env = 0;
        s->sweep = 0;
        ac_tb_coeffs(LOG2_314, 0, &s->tb);
        s->ready = 1;
    }
    /* as Open303: a slide keeps the envelope, but the new note's accent sets its fall */
    s->acc_on = (flags & AC_ACCENT) != 0;
    s->env_k = decay_k(s->acc_on ? 0 : k->dec);
    if (!legato) {
        s->env = MW_QMAX;
        s->amp = MW_QMAX;
    }
    if (legato) {
        int32_t g = s->glide + ac_log2_q24(s->ratio) - ac_log2_q24(k->ratio);
        s->glide = g > GLIDE_MAX ? GLIDE_MAX : g < -GLIDE_MAX ? -GLIDE_MAX : g;
    } else {
        s->glide = 0;
        s->inc = ac_osc_inc(k->ratio, tune(k->tun));
    }
    s->ratio = k->ratio;
    if (flags & AC_ACCENT)
        s->accent = MW_QMAX;
    else if (!legato)
        s->accent = 0;
    return legato;
}

/* (1 - x)^2 / 2 for x = t / dt, from the phase distance t (< dt) and r = 2^32 / dt, Q31:
 * the correction of a step of 1 (a half-scale square's or saw's edge) */
static inline int32_t blep(uint32_t t, uint32_t r)
{
    int32_t u = (int32_t)(~(t * r) >> 1);
    return qmul(u, u) >> 1;
}

#define SUBSQ(c) (((c) & 1) ? HALF - 1 : -HALF)

/* the square's soft fall at d (the phase from SQ_FALL, |d| < SQ_SPAN): -tanh(z) x HALF for
 * z = 140 d / 2^32, with tanh z = z (27 + z^2) / (27 + 9 z^2) */
static inline int32_t soft_fall(int32_t d)
{
    int32_t zz = d * 17 + (d >> 1);             /* z / 4, Q31 */
    int32_t w = qmul(zz, zz) >> 3;              /* z^2, Q24 */
    int32_t a = 27 * OCT + w, b = 27 * OCT + 9 * w;
    int32_t r = a / (b >> 14);                  /* Q14 */
    int32_t t = (zz >> 14) * r;                 /* tanh z / 4, Q31 */
    t = t > HALF / 2 ? HALF / 2 : t < -HALF / 2 ? -HALF / 2 : t;
    return -t * 2;
}

void ac_render(struct ac_voice *s, const struct ac_knobs *k, int32_t *out)
{
    int32_t tl[3], td;
    targets(k, tl, &td);
    s->ratio = k->ratio;

    s->glide -= qmul(s->glide, ac_glide_k(k->sld));
    if (s->glide > -256 && s->glide < 256)
        s->glide = 0;
    uint32_t end = ac_osc_inc(k->ratio, tune(k->tun) + s->glide);
    uint32_t inc = s->inc;
    int32_t dinc = (int32_t)(end - inc) / AC_FRAMES;
    uint32_t r = 0xffffffffu / (end > inc ? end : inc);
    s->inc = end;

    /* the gain, Q29, ramped over the block: 1 + accent x ACC (up to 2), or with the filter
     * Open303's amp (amp_gain) */
    int filt = k->filter;
    int32_t g0, g1;
    struct ac_tb c0 = s->tb, dc = { 0, 0, 0 };
    if (filt) {
        g0 = amp_gain(s, k) << 1;
        s->env -= qmul(s->env, s->env_k);
        s->amp -= qmul(s->amp, AMP_K);
        s->sweep += qmul((s->acc_on ? s->env : 0) - s->sweep, SWEEP_K);
        g1 = amp_gain(s, k) << 1;
        ac_tb_coeffs(ac_cutoff(k, s->env, s->sweep), ac_tb_res[k->res & 127], &s->tb);
        dc.b0 = (s->tb.b0 - c0.b0) / AC_FRAMES;
        dc.k = (s->tb.k - c0.k) / AC_FRAMES;
        dc.g = (s->tb.g - c0.g) / AC_FRAMES;
    } else {
        g0 = (1 << 29) + (qmul(s->accent, level(k->acc)) >> 2);
        s->accent -= qmul(s->accent, ac_accent_k(k->adc));
        g1 = (1 << 29) + (qmul(s->accent, level(k->acc)) >> 2);
        s->sweep += qmul(s->accent - s->sweep, SWEEP_K);
    }
    int32_t dg = (g1 - g0) / AC_FRAMES, g = g0;
    int32_t y1 = s->y[0], y2 = s->y[1], y3 = s->y[2], y4 = s->y[3], fbl = s->fbl, hpl = s->hpl, phl = s->phl, ph2 = s->ph2;

    int32_t lv[3], dl[3];
    for (int i = 0; i < 3; i++) {
        int32_t t = s->lvl[i] + ((tl[i] - s->lvl[i]) >> SMOOTH);
        dl[i] = (t - s->lvl[i]) / AC_FRAMES;
        lv[i] = s->lvl[i];
        s->lvl[i] = t;
    }
    s->drive += (td - s->drive) >> SMOOTH;
    int32_t drive = s->drive << 3;              /* Q27: 8 fits */
    int shaped = s->drive > OCT + 4096;

    uint32_t ph = s->phase, cnt = s->count;
    for (int i = 0; i < AC_FRAMES; i++) {
        inc += (uint32_t)dinc;
        uint32_t old = ph;
        ph += inc;
        if (ph < old)
            cnt++;
        int32_t saw = (int32_t)(ph ^ 0x80000000u) >> 1;     /* rises -1/2 .. 1/2 */
        int32_t df = (int32_t)(ph - SQ_FALL), sq;
        int soft = inc < SQ_SOFT_INC;
        if (soft && df > -SQ_SPAN && df < SQ_SPAN)
            sq = soft_fall(df);
        else
            sq = ph >= SQ_RISE && ph < SQ_FALL ? HALF - 1 : -HALF;
        int32_t sub = SUBSQ(cnt);

        uint32_t back = 0u - ph;
        if (ph < inc) {                         /* just after the wrap */
            int32_t b = blep(ph, r);
            saw += b;
            sub += (cnt & 1) ? -b : b;
        } else if (back < inc) {                /* just before it */
            int32_t b = blep(back, r);
            saw -= b;
            sub += (cnt & 1) ? -b : b;
        }
        uint32_t q = ph - SQ_RISE;              /* the square's rise */
        if (q < inc)
            sq -= blep(q, r);
        else if ((0u - q) < inc)
            sq += blep(0u - q, r);
        if (!soft) {                            /* its fall, as a step */
            q = ph - SQ_FALL;
            if (q < inc)
                sq += blep(q, r);
            else if ((0u - q) < inc)
                sq -= blep(0u - q, r);
        }

        lv[0] += dl[0];
        lv[1] += dl[1];
        lv[2] += dl[2];
        int32_t y = sadd(qsum2(saw, lv[0], sq, lv[1]), qmul(sub, lv[2]));
        if (filt) {
            hpl += qmul(y - hpl, PRE_HP);
            int32_t in = (y - hpl) >> UNIT_SHIFT, sum = 0;
            c0.b0 += dc.b0;
            c0.k += dc.k;
            c0.g += dc.g;
            for (int j = 0; j < 2; j++) {
                fbl += qmul(y4 - fbl, FB_HP);
                int32_t fb = qmul(y4 - fbl, c0.k);
                fb = fb > FB_MAX ? FB_MAX : fb < -FB_MAX ? -FB_MAX : fb;
                int32_t y0 = in - fb * 64;
                y0 = y0 > Y0_MAX ? Y0_MAX : y0 < -Y0_MAX ? -Y0_MAX : y0;
                y1 += 2 * qmul(c0.b0, y0 - y1 + y2);
                y2 += qmul(c0.b0, y1 - 2 * y2 + y3);
                y3 += qmul(c0.b0, y2 - 2 * y3 + y4);
                y4 += qmul(c0.b0, y3 - 2 * y4);
                sum += y4;
            }
            y = sshl(qmul(sum, c0.g), 7);       /* the mean x 2 g, back from the units */
            phl += qmul(sadd(y, -phl), POST_HP);
            y = sadd(y, -phl);
            ph2 += qmul(sadd(y, -ph2), POST_HP2);
            y = sadd(y, -ph2);
        }
        g += dg;
        y = sshl(qmul(y, g), 2);
        if (shaped) {
            int32_t u = sshl(qmul(y, drive), 4);
            if (u < -MW_QMAX)
                u = -MW_QMAX;                   /* qmul(MIN, MIN) wraps */
            y = sadd(u, (u - qmul(qmul(u, u), u)) >> 1);    /* 1.5 u - 0.5 u^3: 1 at 1 */
        }
        out[i] = y;
    }
    s->phase = ph;
    s->count = cnt;
    s->y[0] = y1;
    s->y[1] = y2;
    s->y[2] = y3;
    s->y[3] = y4;
    s->fbl = fbl;
    s->hpl = hpl;
    s->phl = phl;
    s->ph2 = ph2;
}
