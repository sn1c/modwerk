/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Host tests of SY ACID's voice (src/ac_dsp.c). Build: tools/run_host_test.sh */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ac_dsp.h"

#define RATE 48000.0
#define R1 (1 << 28)

static int failed;

static void check(int ok, const char *what)
{
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    failed |= !ok;
}

static int32_t ratio_of(double semis)
{
    return (int32_t)lround(pow(2.0, semis / 12.0) * R1);
}

static struct ac_knobs knobs_default(void)
{
    struct ac_knobs k = { 64, 0, 40, 64, 0, 60, 0, R1, 0, 0, 0, 0, 0 };
    return k;
}

/* the oscillator's frequency now, from its step */
static double hz(const struct ac_voice *s)
{
    return s->inc * RATE / 4294967296.0;
}

static double cents(double a, double b)
{
    return 1200.0 * log2(a / b);
}

static double peak(const int32_t *x, int n)
{
    double m = 0;
    for (int i = 0; i < n; i++)
        m = fmax(m, fabs(x[i] / 2147483648.0));
    return m;
}

/* render n blocks, keep the last block's samples and the whole run's peak */
static double run(struct ac_voice *s, const struct ac_knobs *k, int blocks, int32_t *last)
{
    int32_t out[AC_FRAMES];
    double m = 0;
    for (int b = 0; b < blocks; b++) {
        ac_render(s, k, out);
        m = fmax(m, peak(out, AC_FRAMES));
    }
    if (last)
        memcpy(last, out, sizeof out);
    return m;
}

int main(void)
{
    /* exp2 and log2 against libm */
    double worst = 0;
    for (int i = -4 * 64; i <= 3 * 64; i++) {
        int sh;
        int32_t oct = i * (1 << 18);
        double got = ac_exp2_q30(oct, &sh) / (double)(1 << 30) * pow(2.0, sh);
        worst = fmax(worst, fabs(cents(got, pow(2.0, i / 64.0))));
    }
    printf("      exp2 worst %.4f cents\n", worst);
    check(worst < 0.05, "exp2 within 0.05 cents over -4..+3 octaves");
    worst = 0;
    for (int s = -48; s <= 35; s++) {
        double got = ac_log2_q24(ratio_of(s)) / 16777216.0;
        worst = fmax(worst, fabs(1200.0 * (got - s / 12.0)));
    }
    printf("      log2 worst %.4f cents\n", worst);
    check(worst < 0.3, "log2 within 0.3 cents for notes -48..+35");

    /* note 60 is C3; notes and TUN move it */
    struct ac_voice v = { 0 };
    struct ac_knobs k = knobs_default();
    ac_hit(&v, &k, 0);
    run(&v, &k, 4, NULL);
    printf("      note 60: %.3f Hz\n", hz(&v));
    check(fabs(cents(hz(&v), 130.8128)) < 0.1, "note 60 plays C3 (130.81 Hz)");
    k.ratio = ratio_of(-24);
    ac_hit(&v, &k, 0);
    check(fabs(cents(hz(&v), 130.8128 / 4)) < 0.1, "note 36 jumps to C1 at its hit");
    k.ratio = R1;
    k.tun = 0;
    ac_hit(&v, &k, 0);
    check(fabs(cents(hz(&v), 130.8128 / 2)) < 0.1, "TUN 0 is an octave down");
    k.tun = 64;

    /* no slide: each hit jumps; a slide trig makes the next hit glide */
    memset(&v, 0, sizeof v);
    k = knobs_default();
    ac_hit(&v, &k, 0);
    run(&v, &k, 50, NULL);
    k.ratio = ratio_of(7);
    check(ac_hit(&v, &k, 0) == 0, "a hit after a plain trig does not slide");
    check(fabs(cents(hz(&v), 130.8128 * pow(2, 7 / 12.0))) < 0.1, "and jumps to its note");
    k.ratio = R1;
    ac_hit(&v, &k, AC_SLIDE);                   /* this trig slides into the next */
    run(&v, &k, 50, NULL);
    k.ratio = ratio_of(12);
    check(ac_hit(&v, &k, 0) == 1, "the hit after a slide trig slides");
    check(fabs(cents(hz(&v), 130.8128)) < 0.5, "and starts from the old note");
    double t63 = -1;
    for (int b = 1; b <= 600 && t63 < 0; b++) {
        run(&v, &k, 1, NULL);
        if (cents(hz(&v), 130.8128) >= 1200 * (1 - exp(-1.0)))
            t63 = b * AC_FRAMES / RATE * 1000;
    }
    double tau = 200.0 * (40 / 127.0) * (40 / 127.0);
    printf("      glide to 63%%: %.1f ms (SLD 40: tau %.1f ms)\n", t63, tau);
    check(t63 > 0.8 * tau && t63 < 1.25 * tau, "SLD 40 glides with its time constant");
    run(&v, &k, 600, NULL);
    check(fabs(cents(hz(&v), 2 * 130.8128)) < 0.1, "and ends on the new note exactly");
    k.ratio = R1;
    check(ac_hit(&v, &k, 0) == 0, "the slide is used up: the next hit jumps");

    k.sld = 0;
    ac_hit(&v, &k, AC_SLIDE);
    k.ratio = ratio_of(5);
    ac_hit(&v, &k, 0);
    run(&v, &k, 1, NULL);
    check(fabs(cents(hz(&v), 130.8128 * pow(2, 5 / 12.0))) < 0.1, "SLD 0 slides at once");

    /* accent: +6 dB at ACC 127, nothing at ACC 0, falling with ADC */
    k = knobs_default();
    double plain, acc;
    memset(&v, 0, sizeof v);
    ac_hit(&v, &k, 0);
    plain = run(&v, &k, 20, NULL);
    /* a C3 period is 367 samples: measure over 16 blocks (512) */
    k.acc = 127;
    k.adc = 127;
    ac_hit(&v, &k, AC_ACCENT);
    run(&v, &k, 1, NULL);
    acc = run(&v, &k, 16, NULL);
    printf("      accent: %.3f against %.3f (%.2f dB)\n", acc, plain, 20 * log10(acc / plain));
    check(fabs(20 * log10(acc / plain) - 6.0) < 0.5, "an accent at ACC 127 is about 6 dB louder");
    run(&v, &k, 1500, NULL);
    acc = run(&v, &k, 16, NULL);
    check(acc > 1.9 * plain, "ADC 127 holds it");
    k.adc = 60;
    ac_hit(&v, &k, AC_ACCENT);
    run(&v, &k, 1500, NULL);                    /* ADC 60: tau 231 ms; 1 s is 4.3 tau */
    double later = run(&v, &k, 16, NULL);
    check(later < plain * 1.05, "ADC 60: it falls back within a second");
    k.acc = 0;
    ac_hit(&v, &k, AC_ACCENT);
    acc = run(&v, &k, 16, NULL);
    check(fabs(acc / plain - 1) < 0.02, "ACC 0: an accent changes nothing");

    /* without the filter, the accent's sweep into the analog FRQ word: up to an octave (6144) */
    k = knobs_default();
    k.acc = 127;
    memset(&v, 0, sizeof v);
    ac_hit(&v, &k, 0);
    run(&v, &k, 100, NULL);
    check(ac_frq_offset(&v, &k) == 0, "a plain note does not move the analog cutoff");
    ac_hit(&v, &k, AC_ACCENT);
    run(&v, &k, 22, NULL);                      /* 15 ms */
    int32_t o15 = ac_frq_offset(&v, &k), top = 0;
    for (int b = 0; b < 600; b++) {
        run(&v, &k, 1, NULL);
        int32_t o = ac_frq_offset(&v, &k);
        top = o > top ? o : top;
    }
    printf("      accent sweep: %d after 15 ms, top %d (an octave 6144), %d after 400 ms\n", o15, top,
           ac_frq_offset(&v, &k));
    check(o15 > 0.3 * 6144 && top < 6144 && ac_frq_offset(&v, &k) < 0.2 * 6144,
          "an accent sweeps the analog cutoff up, under an octave, and back");
    k.acc = 0;
    check(ac_frq_offset(&v, &k) == 0, "ACC 0: no sweep");

    /* extremes: no wrap, everything within full scale */
    memset(&v, 0, sizeof v);
    struct ac_knobs x = { 127, 127, 127, 127, 127, 0, 127, ratio_of(35), 0, 0, 0, 0, 0 };
    ac_hit(&v, &x, AC_ACCENT);
    double m = run(&v, &x, 200, NULL);
    x.wav = 0;
    x.ratio = ratio_of(-48);
    ac_hit(&v, &x, AC_ACCENT);
    m = fmax(m, run(&v, &x, 2000, NULL));
    check(m <= 1.0, "loudest settings stay within full scale");
    int32_t last[AC_FRAMES];
    x.drv = 0;
    x.sub = 0;
    x.acc = 0;
    run(&v, &x, 50, last);
    int ok = 1;
    for (int i = 1; i < AC_FRAMES; i++)
        ok &= labs((long)last[i] - last[i - 1]) < (1L << 31);
    check(ok, "a low saw has no jumps past one step");

    /* the saw's level: half scale at WAV 0 */
    memset(&v, 0, sizeof v);
    k = knobs_default();
    ac_hit(&v, &k, 0);
    plain = run(&v, &k, 100, NULL);
    printf("      saw peak %.3f\n", plain);
    check(plain > 0.45 && plain < 0.56, "the saw peaks near half scale");

    /* the filter's cutoff: Open303's measured mapping (Open303::calculateEnvModScalerAndOffset) */
    worst = 0;
    for (int cut = 0; cut <= 127; cut += 9)
        for (int env = 0; env <= 127; env += 9)
            for (double e = 0; e <= 1.0; e += 0.25)
                for (double sw = 0; sw <= 1.0; sw += 0.5) {
                    struct ac_knobs ck = { 64, 0, 40, 127, 0, 40, 0, R1, 1, cut, 0, env, 0 };
                    double c = cut / 127.0, em = env / 127.0;
                    double scale = (1 - c) * (3.773996325111173 * em + 0.736965594166206)
                                   + c * (4.194548788411135 * em + 0.864344900642434);
                    double off = 0.048292930943553 * c + 0.294391201442418;
                    double want = log2(314.0 * pow(2394.0 / 314.0, c)) + scale * (e - off) + sw;
                    int32_t ei = e >= 1 ? 0x7fffffff : (int32_t)(e * 2147483648.0);
                    int32_t si = sw >= 1 ? 0x7fffffff : (int32_t)(sw * 2147483648.0);
                    worst = fmax(worst, fabs(ac_cutoff(&ck, ei, si) / 16777216.0 - want));
                }
    printf("      cutoff mapping worst %.2f cents\n", 1200 * worst);
    check(worst < 2.0 / 1200, "the cutoff within 2 cents of Open303's mapping");

    /* the ladder's coefficients: Open303's fits (TeeBeeFilter::calculateCoefficientsApprox4, TB_303), b0 and k
     * moved a few % by tools/gen_tb_table.py to keep Open303's resonance at 96 kHz, g Open303's at 192 kHz */
    double wb = 0, wk = 0, wg = 0;
    for (double f = 200; f <= 19500; f *= 1.037)
        for (int res = 0; res <= 127; res += 21) {
            double r = (1 - exp(-3 * res / 127.0)) / (1 - exp(-3));
            double fx = f / 96000.0 / sqrt(2), fr = f / 192000.0 / sqrt(2);
            double b0 = (0.00045522346 + 6.1922189 * fx) / (1.0 + 12.358354 * fx + 4.4156345 * fx * fx);
            double kk = fx * (fx * (fx * (fx * (fx * (fx + 7198.6997) - 5837.7917) - 476.47308) + 614.95611) + 213.87126) + 16.998792;
            double kr = fr * (fr * (fr * (fr * (fr * (fr + 7198.6997) - 5837.7917) - 476.47308) + 614.95611) + 213.87126) + 16.998792;
            double g = ((kr / 17 - 1) * r + 1) * (1 + r);
            struct ac_tb c;
            int32_t ri = res == 127 ? 0x7fffffff : (int32_t)lround(r * 2147483648.0);
            ac_tb_coeffs((int32_t)lround(log2(f) * 16777216.0), ri, &c);
            wb = fmax(wb, fabs(c.b0 / 2147483648.0 / b0 - 1));
            wk = fmax(wk, fabs(c.k / 2147483648.0 * 64 - kk * r));
            g *= (1 + c.k / 2147483648.0 * 64) / (1 + kr * r);
            wg = fmax(wg, fabs(c.g / 268435456.0 / g - 1));
        }
    printf("      ladder coefficients against Open303's fits at 96 kHz: b0 %.2f %%, k %.3f; g against 192 kHz %.3f %%\n",
           100 * wb, wk, 100 * wg);
    check(wb < 0.08 && wg < 0.003, "b0 within 8 % of Open303's fit at 96 kHz, g within 0.3 % of its level-matched value");

    /* the fixed-point filter against the same filter in double on the same oscillator samples:
     * env and sweep at rest, so the coefficients hold still */
    for (int res = 0; res <= 127; res += 63) {
        struct ac_voice vf = { 0 }, vo = { 0 };
        struct ac_knobs kf = { 64, 0, 40, 0, 0, 40, 0, ratio_of(-12), 1, 50, res, 64, 0 };
        struct ac_knobs ko = kf;
        ko.filter = 0;
        ac_hit(&vf, &kf, 0);
        ac_hit(&vo, &ko, 0);
        int32_t of[AC_FRAMES], oo[AC_FRAMES];
        for (int b = 0; b < 4000; b++) {
            ac_render(&vf, &kf, of);
            ac_render(&vo, &ko, oo);
        }
        double e = vf.env / 2147483648.0;
        double b0 = vf.tb.b0 / 2147483648.0, kk = vf.tb.k / 2147483648.0 * 64, g = vf.tb.g / 268435456.0;
        double cp = 1 - exp(-2 * M_PI * 44.486 / 48000), cf = 1 - exp(-2 * M_PI * 150 / 96000);
        double cq = 1 - exp(-2 * M_PI * 24.167 / 48000), phl = vf.phl / 2147483648.0;
        double c2 = 1 - exp(-2 * M_PI * 37.4 / 48000), ph2 = vf.ph2 / 2147483648.0;
        double hpl, fbl = vf.fbl / 2147483648.0 * 32;
        double y[5] = { 0, vf.y[0] / 2147483648.0 * 32, vf.y[1] / 2147483648.0 * 32, vf.y[2] / 2147483648.0 * 32,
                        vf.y[3] / 2147483648.0 * 32 };
        hpl = vf.hpl / 2147483648.0;
        double err = 0, sig = 0;
        (void)e;
        for (int b = 0; b < 200; b++) {
            double a0 = (vf.amp + 0.45 * vf.env) / 2147483648.0 / 1.45;
            ac_render(&vf, &kf, of);
            double a1 = (vf.amp + 0.45 * vf.env) / 2147483648.0 / 1.45;
            ac_render(&vo, &ko, oo);
            for (int i = 0; i < AC_FRAMES; i++) {
                double x = oo[i] / 2147483648.0;
                hpl += cp * (x - hpl);
                double in = (x - hpl) * 2, sum = 0;      /* the ladder's units: the oscillator / 16 x 32 */
                for (int j = 0; j < 2; j++) {
                    fbl += cf * (y[4] - fbl);
                    double y0 = in - kk * (y[4] - fbl);
                    y[1] += 2 * b0 * (y0 - y[1] + y[2]);
                    y[2] += b0 * (y[1] - 2 * y[2] + y[3]);
                    y[3] += b0 * (y[2] - 2 * y[3] + y[4]);
                    y[4] += b0 * (y[3] - 2 * y[4]);
                    sum += y[4];
                }
                double lad = sum * g / 2;            /* the units are twice the oscillator */
                phl += cq * (lad - phl);
                ph2 += c2 * ((lad - phl) - ph2);
                double want = (lad - phl - ph2) * (a0 + (a1 - a0) * (i + 1) / AC_FRAMES);
                double got = of[i] / 2147483648.0;
                err += (got - want) * (got - want);
                sig += want * want;
            }
        }
        printf("      RES %3d: fixed point against double, error %.2f %% rms (signal rms %.3f)\n", res,
               100 * sqrt(err / sig), sqrt(sig / (200 * AC_FRAMES)));
        check(sqrt(err / sig) < 0.01, "the fixed-point ladder within 1 % rms of the same filter in double");
    }

    /* the envelope and accent: Open303's behaviour */
    struct ac_knobs fk = { 64, 0, 70, 64, 0, 40, 0, ratio_of(-12), 1, 40, 100, 100, 60 };
    memset(&v, 0, sizeof v);
    ac_hit(&v, &fk, 0);
    run(&v, &fk, 300, NULL);                    /* 200 ms */
    tau = 200 * pow(10, 60 / 127.0);
    double want = exp(-200 / tau);
    printf("      envelope after 200 ms at DEC 60: %.3f (tau %.0f ms: %.3f)\n", v.env / 2147483648.0, tau, want);
    check(fabs(v.env / 2147483648.0 - want) < 0.01, "DEC 60's fall is 200 ms x 10^(60/127)");
    ac_hit(&v, &fk, AC_SLIDE);
    run(&v, &fk, 20, NULL);
    int32_t before = v.env;
    fk.ratio = ratio_of(-5);
    ac_hit(&v, &fk, AC_ACCENT);
    check(v.env == before, "a hit that slides keeps the envelope where it was");
    run(&v, &fk, 75, NULL);
    check(fabs(v.env / (double)before - exp(-50.0 / 200)) < 0.01, "and its accent sets a 200 ms fall");
    ac_hit(&v, &fk, 0);
    check(v.env == 0x7fffffff, "the next plain hit restarts it");

    memset(&v, 0, sizeof v);
    ac_hit(&v, &fk, AC_ACCENT);
    run(&v, &fk, 23, NULL);                     /* 15 ms */
    double sweep = v.sweep / 2147483648.0, e15 = exp(-15.0 / 200);
    printf("      accent sweep after 15 ms: %.3f (a 15 ms lag of a 200 ms fall: %.3f)\n", sweep,
           (exp(-15.0 / 200) - exp(-1.0)) / (1 - 15.0 / 200));
    check(sweep > 0.55 && sweep < 0.7 && v.env / 2147483648.0 < e15 + 0.01, "the sweep lags the accented envelope by 15 ms");
    fk.acc = 127;
    memset(&v, 0, sizeof v);
    ac_hit(&v, &fk, 0);
    plain = run(&v, &fk, 20, NULL);
    memset(&v, 0, sizeof v);
    ac_hit(&v, &fk, AC_ACCENT);
    acc = run(&v, &fk, 20, NULL);
    printf("      accent at ACC 127: %.3f against %.3f (%.1f dB)\n", acc, plain, 20 * log10(acc / plain));
    check(acc > 2.5 * plain && acc <= 1.0, "an accent at ACC 127 is far louder (up to 5.45 / 1.45) and fits");

    memset(&v, 0, sizeof v);
    fk = (struct ac_knobs){ 127, 127, 70, 127, 0, 40, 0, ratio_of(-48), 1, 40, 127, 127, 127 };
    double mean = 0, energy = 0;
    for (int n = 0; n < 4; n++) {
        ac_hit(&v, &fk, n & 1 ? AC_ACCENT : AC_SLIDE);
        for (int b = 0; b < 1500; b++) {
            int32_t o[AC_FRAMES];
            ac_render(&v, &fk, o);
            for (int i = 0; i < AC_FRAMES; i++) {
                mean += o[i] / 2147483648.0;
                energy += pow(o[i] / 2147483648.0, 2);
            }
        }
        fk.ratio = ratio_of(n * 11 - 20);
        fk.cut = 127 - fk.cut;
    }
    mean /= 4 * 1500 * AC_FRAMES;
    energy = sqrt(energy / (4 * 1500 * AC_FRAMES));
    printf("      RES 127, extremes: mean %.4f, rms %.3f\n", mean, energy);
    check(fabs(mean) < 0.02 && energy > 0.02, "RES 127 at the extremes: bounded, no offset, still sounding");

    printf(failed ? "FAILED\n" : "all passed\n");
    return failed;
}
