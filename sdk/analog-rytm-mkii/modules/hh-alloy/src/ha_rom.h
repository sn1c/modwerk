/* SPDX-License-Identifier: GPL-3.0-or-later */
/* HH ALLOY's voice: one original hit played from a table (ha_rom.c). The same C builds on
 * the host with -DMW_DSP_HOST for tools/rom_test.c. */
#ifndef HA_ROM_H
#define HA_ROM_H

#include <stdint.h>

#define HA_ROM_FRAMES 32

/* The knobs and the hit, as the base gives them (0..127). */
struct ha_rom_knobs {
    uint8_t tun, dec, stk, col;
    uint8_t velocity;               /* 1..127 */
    int32_t ratio;                  /* the note against 60, Q28 (1 << 28 at 60) */
    uint8_t fixed;                  /* STR at FIX: pitch leaves the length alone (taken at the hit) */
};

struct ha_rom_voice {
    uint32_t pos;                   /* the place in the table, Q16 (FIX: head A) */
    uint32_t pos2, anchor;          /* FIX: head B, and where the hit is at its own speed */
    uint16_t nb;                    /* FIX: blocks since the heads' schedule started */
    uint8_t fixed;                  /* FIX for this hit */
    uint8_t stretched;              /* FIX: the heads play (the pitch has left 1.0 in this hit) */
    int32_t tune, col;              /* TUN (octaves Q24) and COL (Q31), smoothed */
    int32_t env, dmul, amp;         /* the envelope, its multiplier a block (DEC, at the hit), the hit's gain */
    int32_t lp;                     /* COL's one-pole */
    int32_t sgain;                  /* the strike's extra gain, falling to 0 over 6 ms */
    uint16_t sleft;
    uint8_t hold, attack, ready;
};

void ha_rom_hit(struct ha_rom_voice *s, const struct ha_rom_knobs *k);
void ha_rom_render(struct ha_rom_voice *s, const struct ha_rom_knobs *k, int32_t *out);

/* Pieces, exported for the host tests. */
int32_t ha_rom_tune(int knob);                      /* TUN, octaves Q24 */
uint32_t ha_rom_step(int32_t tune);                 /* the table's step a sample, Q16 */
int32_t ha_rom_gain(int velocity);                  /* the hit's gain, Q31 */

#endif
