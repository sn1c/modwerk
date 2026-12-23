/* SPDX-License-Identifier: GPL-3.0-or-later */
// SY ACID for the Analog Rytm MKII (OS 1.74): digital voice machines for 303-style lines.
// A band-limited saw and square glide between notes on the sequencer's slide trigs and get
// louder on its accent trigs. Two machines share the voice:
// - SY ACID 303 (slot 42) filters itself with its own 303-style filter, on a 303's panel;
// - SY ACID VCF (slot 38) leaves the filtering to the track's analog filter. On the trig a slide
//   lands on, ac_trig.s turns off the filter envelope's trig, so the envelope runs on through
//   the slide as a 303's does.
// The track's analog filter, AMP and OVR come after either (modwerk/voice.h).
//
// The trig's flags come from stock's word for the track's playing trig, which it writes as the
// trig plays: the final flag word (every module's change included) with bit 16 set for the
// sequencer's, without it for a pad or a MIDI note, which play with none. trig_fire runs a step
// ahead and, about every 8 bars, before the hit of the trig it follows, so its word
// (ac_trig.s) only serves the next trig's slide.

#include <stdint.h>
#include "analog-rytm-mk2/machines.h"
#include "modwerk/voice.h"
#include "ac_dsp.h"

#define SLOT 42
#define SLOT_A 38
#define TRACKS 16
#define MACHINE_TRACKS 12
#define PLAYING_FLAGS ((volatile const uint32_t *)0x8000e53cu)  // [track]: the playing trig's flags
#define FROM_SEQUENCER 0x10000u

// The knobs, by sound index (play.knob[i] is index 9 + i). Slot 42's SYNTH page shows
// A 10, B 12, C 13, D 11 / E 16, F 14, G 15, H 9 (sdk/machines/analog-rytm-mkii/README.md),
// so SY ACID 303's page reads TUN CUT RES ENV / DEC ACC WAV LEV, a 303's panel order.
enum { F_LEV, F_TUN, F_ENV, F_CUT, F_RES, F_ACC, F_WAV, F_DEC };
#define FIXED_SLD 62                // tau 48 ms: Open303's 60 ms slide in Hz, fitted (rms 0.5 semitone)
#define FIXED_ADC 40                // tau 108 ms
// Slot 38's page shows A 10, B 12, C 16, D 11 / E 13, F 14, G 15, H 9 (rytm-emu, PRB1), so
// SY ACID VCF reads TUN . . . / SLD ACC WAV LEV, SY ACID 303's places without its filter knobs.
enum { A_LEV, A_TUN, A_SLD = 4, A_ACC, A_WAV };
#define FIXED_ADC_A 60              // tau 231 ms

// Written by ac_trig_fire (ac_trig.s): each track's last flag word and a count of them.
struct ac_trig { uint32_t marker; uint32_t flags[TRACKS]; uint32_t seq[TRACKS]; };
volatile struct ac_trig ac_trig = { 0x61637472u };

// What each voice's last hit took, for a memory read in the emulator.
struct ac_seen { uint32_t marker; uint32_t hits[8], flags[8], legato[8]; int32_t ratio[8]; };
volatile struct ac_seen ac_seen = { 0x61637365u };

static struct ac_voice voices[8];

static void knobs_f(const struct mw_voice_play *p, struct ac_knobs *k)
{
    k->tun = p->knob[F_TUN];
    k->wav = p->knob[F_WAV];
    k->acc = p->knob[F_ACC];
    k->ratio = p->ratio;
    k->sld = FIXED_SLD;
    k->drv = 0;
    k->adc = FIXED_ADC;
    k->sub = 0;
    k->filter = 1;
    k->cut = p->knob[F_CUT];
    k->res = p->knob[F_RES];
    k->env = p->knob[F_ENV];
    k->dec = p->knob[F_DEC];
}

static void knobs_a(const struct mw_voice_play *p, struct ac_knobs *k)
{
    k->tun = p->knob[A_TUN];
    k->wav = p->knob[A_WAV];
    k->acc = p->knob[A_ACC];
    k->ratio = p->ratio;
    k->sld = p->knob[A_SLD];
    k->drv = 0;
    k->adc = FIXED_ADC_A;
    k->sub = 0;
    k->filter = 0;
    k->cut = k->res = k->env = k->dec = 0;
}

static void hit(int v, const struct mw_voice_play *p, const struct ac_knobs *k)
{
    unsigned t = p->track, flags = 0;
    if (t < MACHINE_TRACKS && (PLAYING_FLAGS[t] & FROM_SEQUENCER))
        flags = PLAYING_FLAGS[t];
    int legato = ac_hit(&voices[v], k, flags);
    ac_seen.hits[v]++;
    ac_seen.flags[v] = flags;
    ac_seen.legato[v] = (uint32_t)legato;
    ac_seen.ratio[v] = p->ratio;
}

static void ac_on_hit(int v, const struct mw_voice_play *p)
{
    struct ac_knobs k;
    knobs_f(p, &k);
    hit(v, p, &k);
}

static void ac_block(int v, const struct mw_voice_play *p, int32_t *out)
{
    struct ac_knobs k;
    knobs_f(p, &k);
    ac_render(&voices[v], &k, out);
}

static void ac_on_hit_a(int v, const struct mw_voice_play *p)
{
    struct ac_knobs k;
    knobs_a(p, &k);
    hit(v, p, &k);
}

static uint8_t acc_a[8];            // ACC as SY ACID VCF's last block read it, for its engine

static void ac_block_a(int v, const struct mw_voice_play *p, int32_t *out)
{
    struct ac_knobs k;
    knobs_a(p, &k);
    ac_render(&voices[v], &k, out);
    acc_a[v] = (uint8_t)k.acc;
}

static void ac_engine(int32_t v, void *frame, uint16_t *blk, int32_t pitch);
static void ac_engine_a(int32_t v, void *frame, uint16_t *blk, int32_t pitch);

const struct mw_voice acid_voice = {
    MW_VOICE_ABI, SLOT, 1, 0, 0, 0, 0, 0, ac_on_hit, ac_block,
};

const struct mw_voice acid_voice_a = {
    MW_VOICE_ABI, SLOT_A, 1, 0, 0, MW_VOICE_NONE(11) | MW_VOICE_NONE(12) | MW_VOICE_NONE(16), 0, 0,
    ac_on_hit_a, ac_block_a,
};

static void ac_engine(int32_t v, void *frame, uint16_t *blk, int32_t pitch)
{
    mw_voice_run(&acid_voice, v, frame, blk, pitch);
}

// The accent's sweep opens the analog filter: added to the voice's frequency word in the control
// frame (+58 + 2 x voice), which stock writes from FRQ each block before the engines run.
#define FRAME_FRQ 58

static void ac_engine_a(int32_t v, void *frame, uint16_t *blk, int32_t pitch)
{
    mw_voice_run(&acid_voice_a, v, frame, blk, pitch);
    if ((uint32_t)v >= 8)
        return;
    struct ac_knobs k;
    k.acc = acc_a[v];
    volatile int16_t *frq = (volatile int16_t *)((uint8_t *)frame + FRAME_FRQ) + v;
    int32_t f = *frq + ac_frq_offset(&voices[v], &k);
    *frq = (int16_t)(f > 32767 ? 32767 : f);
}

#define ACID_VOICES (CORE_VOICE_BD | CORE_VOICE_SD | CORE_VOICE_RS | CORE_VOICE_BT | CORE_VOICE_LT | CORE_VOICE_MT)

const struct core_machine acid_machine = {
    SLOT, ac_engine, 0, ACID_VOICES, 0, "SY ACID 303", "A303",
    {
        { "Level", "LEV", 0, 127, 100, 0 },          // sound index 9: H
        { "Tune", "TUN", 0, 127, 64, 1 },            // 10: A
        { "Env Mod", "ENV", 0, 127, 70, 0 },         // 11: D
        { "Cutoff", "CUT", 0, 127, 40, 0 },          // 12: B
        { "Resonance", "RES", 0, 127, 90, 0 },       // 13: C
        { "Accent", "ACC", 0, 127, 64, 0 },          // 14: F
        { "Waveform", "WAV", 0, 127, 0, 0 },         // 15: G
        { "Decay", "DEC", 0, 127, 50, 0 },           // 16: E
    },
};

const struct core_machine acid_machine_a = {
    SLOT_A, ac_engine_a, 0, ACID_VOICES, 0, "SY ACID VCF", "AVCF",
    {
        { "Level", "LEV", 0, 127, 100, 0 },          // sound index 9: H
        { "Tune", "TUN", 0, 127, 64, 1 },            // 10: A
        { 0 },                                       // 11: D
        { 0 },                                       // 12: B
        { "Slide Time", "SLD", 0, 127, 62, 0 },      // 13: E
        { "Accent", "ACC", 0, 127, 64, 0 },          // 14: F
        { "Waveform", "WAV", 0, 127, 0, 0 },         // 15: G
        { 0 },                                       // 16: C
    },
};
