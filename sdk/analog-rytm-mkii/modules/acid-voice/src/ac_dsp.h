/* SPDX-License-Identifier: GPL-3.0-or-later */
/* SY ACID's voice: a band-limited saw and square with a 303-style glide and accent. */
#ifndef AC_DSP_H
#define AC_DSP_H

#include <stdint.h>

#define AC_FRAMES 32

/* stock's trig flags (trig_fire's word, TRIG_BIT_* in ar2-1.74.inc) */
#define AC_ACCENT 0x08u
#define AC_SLIDE 0x20u

struct ac_knobs {
    int tun, wav, sld, acc, drv, adc, sub;
    int32_t ratio;                  /* the note against note 60, Q28 */
    int filter;                     /* 1: the voice's own 303 filter, with the four below */
    int cut, res, env, dec;
};

struct ac_voice {
    uint32_t phase, inc, count;
    int32_t glide;                  /* log2 offset from the note, Q24; falls to 0 */
    int32_t accent;                 /* the accent's envelope, Q31; falls to 0 */
    int32_t lvl[3];                 /* saw, square, sub: Q31, smoothed */
    int32_t drive;                  /* Q24, smoothed */
    int32_t ratio;                  /* the note the voice last played */
    int32_t y[4];                   /* the ladder's stages, 1/32 of full scale a unit */
    int32_t fbl, hpl, phl, ph2;     /* the low passes of the feedback's, input's and output's high passes */
    int32_t env, env_k;             /* the envelope and its fall a block, Q31 */
    int32_t amp;                    /* the amp envelope, Q31 */
    int32_t sweep;                  /* an accented note's envelope through a 15 ms lag, Q31 */
    struct ac_tb { int32_t b0, k, g; } tb;  /* the ladder's coefficients at the last block's end:
                                       b0 Q31, k / 64 Q31, make-up gain Q28 */
    uint8_t ready, slide_next, acc_on;
};

/* A new hit with the trig's flags (0 for a pad or MIDI note). Returns 1 when it slides
 * from the last note instead of starting a new one. */
int ac_hit(struct ac_voice *s, const struct ac_knobs *k, unsigned flags);
/* One block: AC_FRAMES samples into out, Q31. */
void ac_render(struct ac_voice *s, const struct ac_knobs *k, int32_t *out);

int32_t ac_exp2_q30(int32_t oct, int *shift);
int32_t ac_log2_q24(int32_t ratio);
uint32_t ac_osc_inc(int32_t ratio, int32_t oct);
int32_t ac_glide_k(int sld);
int32_t ac_accent_k(int adc);
void ac_tb_coeffs(int32_t log2_hz, int32_t r, struct ac_tb *c);
int32_t ac_cutoff(const struct ac_knobs *k, int32_t env, int32_t sweep);
int32_t ac_frq_offset(const struct ac_voice *s, const struct ac_knobs *k);

#endif
