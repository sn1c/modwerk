/* SPDX-License-Identifier: GPL-3.0-or-later */
// HH Alloy for the Analog Rytm MKII (OS 1.74): HH ALLOY, a digital hi-hat. One original
// hit by chevyone plays from a 6-bit table at 32 kHz through an envelope, with a strike
// and a colour tilt (ha_rom.c), computed on the ColdFire. The track's own analog filter,
// AMP and OVR come after it: the Modwerk base sends the voice's stream there
// (modwerk/voice.h).

#include <stdint.h>
#include "analog-rytm-mk2/machines.h"
#include "analog-rytm-mk2/pages.h"
#include "modwerk/voice.h"

#define SLOT 41

// The knobs, by sound index (play.knob[i] is index 9 + i). Slot 41's SYNTH page shows
// A 10, B 13, C 15, D 11 / E 16, F 14, G 12, H 9 (sdk/machines/analog-rytm-mkii/README.md).

// The page reads TUN DEC STK COL / STR - - LEV.
#include "ha_rom.h"

enum { K_LEV, K_TUN, K_COL, K_DEC = 4, K_STK = 6, K_STR };

static struct ha_rom_voice voices[8];

static void knobs(const struct mw_voice_play *p, struct ha_rom_knobs *k)
{
    k->tun = p->knob[K_TUN];
    k->dec = p->knob[K_DEC];
    k->stk = p->knob[K_STK];
    k->col = p->knob[K_COL];
    k->velocity = p->velocity;
    k->ratio = p->ratio;
    k->fixed = p->knob[K_STR] != 0;
}

static void ha_on_hit(int v, const struct mw_voice_play *p)
{
    struct ha_rom_knobs k;
    knobs(p, &k);
    ha_rom_hit(&voices[v], &k);
}

static void ha_block(int v, const struct mw_voice_play *p, int32_t *out)
{
    struct ha_rom_knobs k;
    knobs(p, &k);
    ha_rom_render(&voices[v], &k, out);
}

// One sound: no type to step, so a tap of C does nothing. STR (E) chooses how TUN and the note
// play, at the hit: TAPE (0), they move the read, so the length with them, as a sampler's
// repitch; FIX (1), they move the pitch only and DEC alone sets the length, as an analog hat's
// tune (ha_rom.c's two heads). A switch, drawn and stepped as stock's (below). G and F have no
// parameter: stock's dithered boxes, as on UT IMPULSE.
const struct mw_voice hh_alloy_voice = {
    MW_VOICE_ABI, SLOT, 1, 0, 0, MW_VOICE_NONE(12) | MW_VOICE_NONE(14), 0, 0, ha_on_hit, ha_block,
};

#define KNOBS                                                                        \
    {                                                                                \
        { "Level", "LEV", 0, 127, 100, 0 },          /* sound index 9: H */          \
        { "Tune", "TUN", 0, 127, 64, 1 },            /* 10: A */                     \
        { "Color", "COL", 0, 127, 64, 0 },           /* 11: D */                     \
        { "", "", 0, 0, 0, 0 },                      /* 12: G, none */               \
        { "Decay", "DEC", 0, 127, 127, 0 },          /* 13: B, 127: the hit as recorded */ \
        { "", "", 0, 0, 0, 0 },                      /* 14: F, none */               \
        { "Strike", "STK", 0, 127, 64, 0 },          /* 15: C */                     \
        { "Stretch", "STR", 0, 1, 0, 0 },            /* 16: E, 0 TAPE, 1 FIX */      \
    }


static void ha_engine(int32_t v, void *frame, uint16_t *blk, int32_t pitch)
{
    mw_voice_run(&hh_alloy_voice, v, frame, blk, pitch);
}

const struct core_machine hh_alloy_machine = {
    // CH/OH only. Home OH, as stock's HH BASIC and HH LAB: in machine-number order it follows HH LAB on
    // both tracks' lists. Stock reads home only in the list builder (0x400bebce).
    SLOT, ha_engine, 9, CORE_VOICE_HH, 0, "HH ALLOY", "HHAL",
    KNOBS,
};

// STR as stock's switches are: HH BASIC's RST (id 224) lends its encoder profile (6 counts a
// step, no acceleration), its picture and its empty FUNC jump. The base gives every knob of the
// slot the plain dial on its first tick (order 50), so this runs after it (order 60) and puts
// STR's words back whenever they differ. The profile is shared data, the picture's storage holds
// the same flags for every widget (seen in rytm-emu), as Audio In FX shares VOL's picture.
#define RECORD(id) ((const int32_t *)(PARAM_RECORDS_AT + 52 * (id)))    // owner +0, index +4, max +12
#define RAM_RECORD(id) ((volatile int32_t *)(0x419a4888 + 84 * (id)))   // stock's widgets, 21 words
#define RECORD_FIRST 334            // the hidden slots 34..43's records (the base's voice.c)
#define RECORD_LAST 407
#define REF_SWITCH 224              // HH BASIC's RST: slot 24, index 14, 0..1
#define W_PROFILE 4
#define W_DRAW 9                    // words 9..12: the picture's std::function
#define W_JUMP 17                   // words 17..20: FUNC's jump, none on a switch

static int str_id = -1;

// Apart, so GCC cannot merge two copies into one move with a post-increment.
__attribute__((noinline)) static void copy_word(volatile int32_t *to, const volatile int32_t *from)
{
    *to = *from;
}

static int find_str(void)
{
    const int32_t *ref = RECORD(REF_SWITCH);
    int id;
    if (ref[0] != 24 || ref[1] != 14 || ref[3] != 1 << 8)
        return 0;
    for (id = RECORD_FIRST; id <= RECORD_LAST; id++)
        if (RECORD(id)[0] == SLOT && RECORD(id)[1] == 9 + K_STR)
            return id;
    return 0;
}

void ha_tick(char *ctrl)
{
    volatile int32_t *to, *from;
    int w;
    (void)ctrl;
    if (str_id < 0)
        str_id = find_str();
    if (!str_id)
        return;
    to = RAM_RECORD(str_id);
    from = RAM_RECORD(REF_SWITCH);
    if (to[W_DRAW + 3] == from[W_DRAW + 3] && to[W_PROFILE] == from[W_PROFILE])
        return;
    copy_word(to + W_PROFILE, from + W_PROFILE);
    for (w = 0; w < 4; w++) {
        copy_word(to + W_DRAW + w, from + W_DRAW + w);
        copy_word(to + W_JUMP + w, from + W_JUMP + w);
    }
}

// STR's value reads TAPE or FIX. Stock asks each knob's text when it draws the page; this entry
// comes before the base's (order 9 against its 10) and passes every other record on.
static int ha_text(struct core_text *t)
{
    const int32_t *r = RECORD(t->id);
    const char *name;
    char *b = t->buf;
    if (r[0] != SLOT || r[1] != 9 + K_STR)
        return CORE_TEXT_PASS;
    name = t->value >> 8 ? "FIX" : "TAPE";
    while (*name)
        *b++ = *name++;
    *b = 0;
    return CORE_TEXT_DONE;
}

const struct core_param hh_alloy_params = { RECORD_FIRST, RECORD_LAST, 0, 0, ha_text };
