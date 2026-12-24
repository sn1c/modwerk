// SPDX-License-Identifier: GPL-3.0-or-later
// ACID GEN: a random bassline written into the active track, a page behind AMP on an SY ACID 303 track (AMP pressed
// again: core_view_pages).
//
// A ROOT (the line's home octave starts there, C1 to B4), B SCALE, C OCT (the share of notes an octave down or up, half
// each way), D LEN (the phrase, repeated over the track's 64 steps), E DENS (the chance of a trig), F ACC, G SLD, H SEED.
// Every turn writes the line again at once, while it plays: plain trigs with notes, accents and slides, the same line
// for the same settings. Each choice rolls on its own for each step, so DENS adds and takes away notes without moving
// the others, and SEED gives another line. As in David Whiting's Endless Acid Banger, a line keeps to a few notes and
// to the beat: SEED picks one to four of the scale's notes besides the root (its 3rd, 5th and 7th three times as
// likely as the others), the root takes 40 % of the notes and those the rest; DENS fills the beats first, then every
// third step, the other even steps and the odd ones last. An accented note jumps an octave twice as often as OCT, a
// plain one less, so OCT stays the share. At most three slides run in a row.
//
// The first turn keeps the track's trigs, notes and conditions as they were; NO puts them back, YES keeps the line
// (and the next turn keeps it as the one NO returns to). Leaving the page keeps the line too. A step's parameter locks
// are left alone.
#include <stdint.h>

#include "analog-rytm-mk2/pages.h"

// ---------------------------------------------------------------- OS 1.74
#define PROJECT_AT 0x4017fa0a           // () -> the project
#define PROJECT_SEQ_AT 0x400ae492       // project -> sequencer state
#define SELECTED_TRACK_AT 0x400b693e    // sequencer state -> selected track, 12 the FX track
#define PATTERN_OF_AT 0x400af0ac        // project -> the live pattern
#define PATTERN_TRACK_AT 0x400ab29e     // (pattern, track) -> the pattern's track
#define TRACK_MACHINE_AT 0x8000ea00     // each track's machine, a byte
#define IS_KEY_HELD_AT 0x40081c28
#define FILLRECT_AT 0x40070726          // (bmp, x0, y0, x1, y1, on), y from the bottom
#define TEXT_DRAW_AT 0x4007154c         // (bmp, font, x, y, centred, 0, width, fmt, ...)
#define TEXT_FONT_AT 0x40071be8
#define TEXT_CTX_AT 0x417e389c
#define BRAIN_AT 0x419f28f8             // stock's UI brain: +32 its view manager
#define VIEW_INVALIDATE_AT 0x40078580   // (view): the view draws again
#define MANAGER_LIST 20                 // the manager's list of views, the sentinel
#define MANAGER_LAST 24                 // its top node; a node's previous at +4, its view at +8
#define VT_SCENE_FX 0x401e2ee8          // views that leave the page in sight
#define VT_PERF_FX 0x401e2a54
#define VT_SCENE 0x401e305c
#define VT_PERF 0x401e26c4
#define VT_SAMPLER_LEDS 0x4023502c
#define VT_QUICK_PERF 0x402310a8
#define VT_HELP_BUBBLE 0x401cbf84
#define VT_PATTERN_SEL 0x401cccb4
#define VT_QUICK_MUTE 0x401e2bbc
#define VT_CHROM_PADS 0x401e1394
#define VT_PLAY_MODE 0x40234f80

#define VT_DATA 0x28                    // a pattern track: its live bytes
#define VT_NOTICE 16                    // its change notice
#define STEPS 64
#define ROW_NOTE 128                    // a step's note, -1 the track's
#define ROW_COND 576                    // its condition, -1 none
#define TRACK_LENGTH 709
#define W_TRIG 0x0381                   // a trig with its SYN, SMP and ENV switches, as stock places one
#define W_LOCK_TRIG 0x0004
#define W_ACCENT 0x0008
#define W_SWING 0x0010
#define W_SLIDE 0x0020
#define W_OURS (W_TRIG | W_ACCENT | W_SLIDE)    // the bits a line writes; the rest (stock's swing trigs on every
                                                // other step, a trigless lock) stay as the pattern has them

#define SLOT_ACID 42
#define SOUND_TRACKS 12
#define PAGE_GEN 18                     // a page id no stock page or other module uses
#define VIEW_PAGES 124                  // a view: its page list
#define VIEW_SEL 140                    // and the selected index in it
#define KEY_FUNC 0x80
#define KEY_YES 0x44
#define KEY_NO 0x45
#define KEY_PRESSED 1
#define KEY_REPEAT 8
#define CTRL_REDRAW 0x20
#define LIST_DETENTS 2                  // SCALE steps every two detents, as stock's lists; ROOT a semitone a detent
#define PERCENT_STEP 5                  // OCT, DENS, ACC and SLD: 5 % a detent, whatever the knob's speed
#define POP_TICKS 20                    // a turned knob shows its value about a second

typedef uint32_t word_t;
typedef word_t (*project_t)(void);
typedef word_t (*of_t)(word_t);
typedef word_t (*pattern_track_t)(word_t pattern, int track);
typedef int (*is_key_held_t)(int key);
typedef void (*fillrect_t)(void *bmp, int x0, int y0, int x1, int y1, int on);
typedef void *(*text_font_t)(void *ctx);
typedef void (*text_draw_t)(void *bmp, void *font, int x, int y, int centred, int zero, const char *width,
                            const char *fmt, ...);
typedef void (*notice_t)(void *self, void *info);

// ---------------------------------------------------------------- the settings
enum { K_ROOT, K_SCALE, K_OCT, K_LEN, K_DENS, K_ACC, K_SLD, K_SEED, KNOBS };
#define NOTE_LOW 36                     // ROOT C1 (32.7 Hz): stock plays every note below it at one pitch
#define ROOT_NOTES 48                   // C1 to B4
#define NOTE_HIGH 95                    // B5: stock plays every note above it at B5
                                        // (a jump past C1 or B5 goes the other way)
static int val[KNOBS] = { 12, 0, 20, 16, 50, 30, 15, 0 };
static const int val_max[KNOBS] = { ROOT_NOTES - 1, 5, 100, STEPS, 100, 100, 100, 999 };
static const int val_min[KNOBS] = { 0, 0, 0, 1, 0, 0, 0, 0 };
static const char knob_name[KNOBS][5] = { "ROOT", "SCAL", "OCT", "LEN", "DENS", "ACC", "SLD", "SEED" };
static const char root_name[12][3] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const char scale_name[6][5] = { "MIN", "PHR", "DOR", "PENT", "MAJ", "CHR" };
static const signed char scales[6][13] = {
    { 0, 2, 3, 5, 7, 8, 10, -1 },
    { 0, 1, 3, 5, 7, 8, 10, -1 },
    { 0, 2, 3, 5, 7, 9, 10, -1 },
    { 0, 3, 5, 7, 10, -1 },
    { 0, 2, 4, 5, 7, 9, 11, -1 },
    { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -1 },
};
#define ROOT_SHARE 40                   // of the notes, in percent, the root
#define STRONG_WEIGHT 3                 // the 3rd, 5th and 7th against the scale's other notes
#define PALETTE_MAX 4                   // the notes besides the root a line keeps to
static const unsigned char palette_odds[PALETTE_MAX] = { 15, 35, 30, 20 };     // percent: one, two, three, four

static int weight(int semis)
{
    return semis == 3 || semis == 4 || semis == 7 || semis == 10 || semis == 11 ? STRONG_WEIGHT : 1;
}

// ---------------------------------------------------------------- the line
static unsigned char line_trig[STEPS], line_note[STEPS], line_acc[STEPS], line_sld[STEPS];

static uint32_t mix(uint32_t a)
{
    a ^= a >> 16;
    a *= 0x7feb352du;
    a ^= a >> 15;
    a *= 0x846ca68bu;
    a ^= a >> 16;
    return a;
}

// A step's own roll for one choice: the same seed, step and choice give the same number, whatever the other knobs.
static uint32_t roll(int step, int choice)
{
    return mix(mix((uint32_t)val[K_SEED] + 0x51ed27u) ^ (uint32_t)(step << 4 | choice));
}

static int chance(int step, int choice, int percent)
{
    return (int)(roll(step, choice) % 100u) < percent;
}

// An accented note's chance of the octave up, twice OCT's, and a plain note's, what keeps the two at OCT's share.
static int oct_chance(int accent)
{
    int oct = val[K_OCT], acc = val[K_ACC], up = oct * 2 > 100 ? 100 : oct * 2, plain;
    if (acc >= 100)
        return oct;
    if (accent)
        return up;
    plain = (100 * oct - acc * up) / (100 - acc);
    return plain < 0 ? 0 : plain;
}

// A slid-into note keeps the voice's envelopes, so a chain of slides fades out: at most SLIDE_RUN slides in a row,
// counted on round the phrase's loop.
#define SLIDE_RUN 3
static void slide_runs(int len)
{
    int start = 0, run = 0, k, i;
    while (start < len && line_sld[start])
        start++;
    if (start == len)
        line_sld[start = len - 1] = 0;
    for (k = 1; k <= len; k++) {
        i = (start + k) % len;
        run = line_sld[i] ? run + 1 : 0;
        if (run > SLIDE_RUN) {
            line_sld[i] = 0;
            run = 0;
        }
    }
}

// The line's notes besides the root, rolled on SEED alone (past the steps' rolls), so every knob but SCALE keeps them.
static signed char palette[PALETTE_MAX];
static int palette_n;

static void palette_make(const signed char *sc)
{
    int left[12], n = 0, total = 0, size, r, i, k;
    for (i = 1; sc[i] >= 0; i++) {
        left[n++] = sc[i];
        total += weight(sc[i]);
    }
    r = (int)(roll(STEPS, 9) % 100u);
    for (size = 1; size < PALETTE_MAX && r >= palette_odds[size - 1]; size++)
        r -= palette_odds[size - 1];
    size = size > n ? n : size;
    for (k = 0; k < size; k++) {
        r = (int)(roll(STEPS + 1 + k, 9) % (unsigned)total);
        for (i = 0; r >= weight(left[i]); i++)
            r -= weight(left[i]);
        palette[k] = (signed char)left[i];
        total -= weight(left[i]);
        left[i] = left[--n];
    }
    palette_n = size;
}

// A step's chance of a trig by its place in the bar; at DENS 100 % every step plays.
static int trig_chance(int step)
{
    int dens = val[K_DENS], k = step % 4 == 0 ? 170 : step % 3 == 0 ? 140 : step % 2 == 0 ? 85 : 30;
    int p = dens * k / 100;
    p = p < 2 * dens - 100 ? 2 * dens - 100 : p;
    return p > 100 ? 100 : p;
}

static void line_make(void)
{
    int len = val[K_LEN], i;
    palette_make(scales[val[K_SCALE]]);
    for (i = 0; i < len; i++)
        line_trig[i] = i == 0 || chance(i, 1, trig_chance(i));
    for (i = 0; i < len; i++) {
        int note = NOTE_LOW + val[K_ROOT];
        line_acc[i] = line_trig[i] && chance(i, 5, val[K_ACC]);
        if (line_acc[i] && i > 0 && line_acc[i - 1])
            line_acc[i] = chance(i, 6, val[K_ACC] / 4);     // rarely two in a row
        if (!chance(i, 2, ROOT_SHARE))
            note += palette[roll(i, 3) % (unsigned)palette_n];
        if (chance(i, 4, oct_chance(line_acc[i]))) {
            int jump = chance(i, 8, 50) ? -12 : 12;
            note += note + jump < NOTE_LOW || note + jump > NOTE_HIGH ? -jump : jump;
        }
        line_note[i] = (unsigned char)note;
        line_sld[i] = line_trig[i] && len > 1 && line_trig[(i + 1) % len] && chance(i, 7, val[K_SLD]);
    }
    slide_runs(len);
}

// ---------------------------------------------------------------- the track
static struct {
    int valid, track;
    word_t pattern;
    unsigned short words[STEPS];
    unsigned char notes[STEPS], conds[STEPS];
} keep;

static int selected_track(void)
{
    return (int)((of_t)SELECTED_TRACK_AT)(((of_t)PROJECT_SEQ_AT)(((project_t)PROJECT_AT)()));
}

static word_t live_pattern(void)
{
    return ((of_t)PATTERN_OF_AT)(((project_t)PROJECT_AT)());
}

static void *track_of(word_t pattern, int track)
{
    return (void *)((pattern_track_t)PATTERN_TRACK_AT)(pattern, track);
}

static unsigned char *track_data(void *trk)
{
    return (unsigned char *)(*(word_t (**)(void *))(*(word_t *)trk + VT_DATA))(trk);
}

static void notice(void *trk)
{
    (*(notice_t *)(*(word_t *)trk + VT_NOTICE))(trk, 0);
}

static int track_is_acid(int track)
{
    return track >= 0 && track < SOUND_TRACKS && ((volatile unsigned char *)TRACK_MACHINE_AT)[track] == SLOT_ACID;
}

// The line into the selected track, over all 64 steps; the first write keeps the track as it was for NO.
static void line_write(void)
{
    int track = selected_track(), j;
    word_t pattern = live_pattern();
    void *trk;
    unsigned char *d;
    unsigned short *w;

    if (!track_is_acid(track) || !pattern)
        return;
    trk = track_of(pattern, track);
    d = trk ? track_data(trk) : 0;
    if (!d)
        return;
    w = (unsigned short *)d;
    if (!keep.valid || keep.pattern != pattern || keep.track != track) {
        for (j = 0; j < STEPS; j++) {
            keep.words[j] = w[j];
            keep.notes[j] = d[ROW_NOTE + j];
            keep.conds[j] = d[ROW_COND + j];
        }
        keep.pattern = pattern;
        keep.track = track;
        keep.valid = 1;
    }
    line_make();
    for (j = 0; j < STEPS; j++) {
        int i = j % val[K_LEN];
        if (line_trig[i]) {
            w[j] = (unsigned short)((keep.words[j] & ~W_OURS & ~W_LOCK_TRIG) | W_TRIG | (line_acc[i] ? W_ACCENT : 0)
                                    | (line_sld[i] ? W_SLIDE : 0));
            d[ROW_NOTE + j] = line_note[i];
            d[ROW_COND + j] = 0xff;
        } else {
            w[j] = (unsigned short)(keep.words[j] & ~W_OURS);
            d[ROW_NOTE + j] = keep.notes[j];
            d[ROW_COND + j] = keep.conds[j];
        }
    }
    notice(trk);
}

// NO: the track as it was before the first turn.
static void line_undo(void)
{
    void *trk;
    unsigned char *d;
    int j;

    if (!keep.valid || keep.pattern != live_pattern())
        return;
    trk = track_of(keep.pattern, keep.track);
    d = trk ? track_data(trk) : 0;
    if (d) {
        for (j = 0; j < STEPS; j++) {
            ((unsigned short *)d)[j] = keep.words[j];
            d[ROW_NOTE + j] = keep.notes[j];
            d[ROW_COND + j] = keep.conds[j];
        }
        notice(trk);
    }
    keep.valid = 0;
}

// ---------------------------------------------------------------- the page
static char *gen_view;                  // the AMP view, as core last asked shown with it
static int redraw, pad_mode, pop_knob = -1, pop_ticks, list_turns[2], len_set;

static const struct core_page gen_page = { PAGE_GEN, "ACID GEN", { 0 } };

static const struct core_page *gen_info(int32_t page)
{
    (void)page;
    return &gen_page;
}

static int32_t gen_shown(void *view)
{
    gen_view = (char *)view;
    return track_is_acid(selected_track());
}

const struct core_page_fn acid_gen_page_fn = { PAGE_GEN, gen_info };
const struct core_view_page acid_gen_view = { CORE_VIEW_AMP, PAGE_GEN, gen_shown };

// The view stock shows under any views that leave it in sight (scenes, help, the LEDs' views; MUTE, CHRO and PLAY
// held set pad_mode): 0 when a menu or another view hides it.
static char *top_view(void)
{
    char *brain = *(char *volatile *)BRAIN_AT, *views = brain ? *(char **)(brain + 32) : 0, *node;
    int n;
    pad_mode = 0;
    if (!views)
        return 0;
    for (node = *(char **)(views + MANAGER_LAST), n = 0; node && node != views + MANAGER_LIST && n < 32;
         node = *(char **)(node + 4), n++) {
        char *view = *(char **)(node + 8);
        unsigned vt;
        if (!view)
            continue;
        vt = *(unsigned *)view;
        if (vt == VT_QUICK_MUTE || vt == VT_CHROM_PADS || vt == VT_PLAY_MODE) {
            pad_mode = 1;
            continue;
        }
        if (vt != VT_SCENE_FX && vt != VT_PERF_FX && vt != VT_SCENE && vt != VT_PERF && vt != VT_SAMPLER_LEDS
            && vt != VT_QUICK_PERF && vt != VT_HELP_BUBBLE && vt != VT_PATTERN_SEL)
            return view;
    }
    return 0;
}

// The AMP view in sight with ACID GEN selected, whatever the track.
static char *gen_selected(void)
{
    char *v = gen_view;
    return v && top_view() == v && (*(int **)(v + VIEW_PAGES))[*(int *)(v + VIEW_SEL)] == PAGE_GEN ? v : 0;
}

// ACID GEN is the AMP view's page and in sight, on an SY ACID 303 track.
static int up(void)
{
    return gen_selected() && track_is_acid(selected_track());
}

// Another track selected (or another machine loaded) while ACID GEN is up: the page key only skips a hidden page, so
// the view would stay on it with nothing drawn. It goes back to its first page, stock's AMPLITUDE.
static void gen_leave_hidden(void)
{
    char *v = gen_selected();
    if (v && !track_is_acid(selected_track())) {
        *(int *)(v + VIEW_SEL) = 0;
        ((void (*)(void *))VIEW_INVALIDATE_AT)(v);
    }
}

// -------- drawing: y counts down from the top row (0) here
static void *g_bmp;

static void rect(int x0, int y0, int x1, int y1, int on)
{
    ((fillrect_t)FILLRECT_AT)(g_bmp, x0, 63 - y1, x1, 63 - y0, on);
}

static void text(int cx, int y, const char *fmt, int v, const char *s)
{
    void *font = ((text_font_t)TEXT_FONT_AT)((void *)TEXT_CTX_AT);
    if (!fmt)
        ((text_draw_t)TEXT_DRAW_AT)(g_bmp, font, cx, 63 - y, 1, 0, "XXXX", "%s", s);
    else if (s)
        ((text_draw_t)TEXT_DRAW_AT)(g_bmp, font, cx, 63 - y, 1, 0, "XXXX", fmt, s, v);
    else
        ((text_draw_t)TEXT_DRAW_AT)(g_bmp, font, cx, 63 - y, 1, 0, "XXXX", fmt, v);
}

#define HEAD_X1 68                      // the header's left box, as stock draws the kit's name
#define HEAD_Y 6                        // the bottom row of the title, as stock's kit name (rows 2-6)
#define HEAD_INK 1                      // the title dark on the light box

static void title(const char *t)
{
    void *font = ((text_font_t)TEXT_FONT_AT)((void *)TEXT_CTX_AT);
    ((text_draw_t)TEXT_DRAW_AT)(g_bmp, font, 2, 63 - HEAD_Y, 0, HEAD_INK, "XXXXXXXXXX", "%s", t);
}

// A knob's name where it sits (A-D over the line, E-H under it), its value while it turns; ROOT and SCALE always
// show their values.
static void knob_label(int i)
{
    int cx = 16 + (i & 3) * 32, y = i < 4 ? 17 : 52;
    if (i == K_ROOT)
        text(cx, y, "%s%d", 1 + val[i] / 12, root_name[val[i] % 12]);
    else if (i == K_SCALE)
        text(cx, y, 0, 0, scale_name[val[i]]);
    else if (i == pop_knob)
        text(cx, y, i == K_LEN || i == K_SEED ? "%d" : "%d%%", val[i], 0);
    else
        text(cx, y, 0, 0, knob_name[i]);
}

// The line as the track plays it: a bar a trig at its pitch (an octave under the root at the bottom, three octaves up),
// three rows tall on an accent; a slide runs on to the step's end and climbs or falls to the next note.
#define ROLL_TOP 22
#define ROLL_BOTTOM 44
#define ROLL_SPAN 35                    // semitones, bottom row to top
#define ROLL_X0 4
#define ROLL_X1 123
#define ACCENT_ROWS 3
static void draw_line(void)
{
    int track = selected_track(), shown, i, sw, lo = NOTE_LOW + val[K_ROOT] - 12;
    signed char ys[STEPS];
    word_t pattern = live_pattern();
    void *trk = pattern && track_is_acid(track) ? track_of(pattern, track) : 0;
    unsigned char *d = trk ? track_data(trk) : 0;
    unsigned short *w = (unsigned short *)d;

    if (!d)
        return;
    shown = d[TRACK_LENGTH];
    shown = shown < 1 ? 1 : shown > STEPS ? STEPS : shown;
    sw = (ROLL_X1 - ROLL_X0 + 1) / shown;
    sw = sw < 1 ? 1 : sw;
    for (i = 0; i < shown; i++) {
        int note = d[ROW_NOTE + i], k = note == 0xff ? 0 : note - lo;
        k = k < 0 ? 0 : k > ROLL_SPAN ? ROLL_SPAN : k;
        ys[i] = (signed char)(w[i] & 1 ? ROLL_BOTTOM - k * (ROLL_BOTTOM - ROLL_TOP) / ROLL_SPAN : -1);
    }
    for (i = 0; i < shown; i++) {
        int x = ROLL_X0 + i * sw, y = ys[i], slide = (w[i] & W_SLIDE) && sw > 2, x1, next;
        if (y < 0)
            continue;
        x1 = slide ? x + sw - 1 : x + (sw > 2 ? sw - 2 : 0);
        rect(x, y - ((w[i] & W_ACCENT) ? ACCENT_ROWS - 1 : 0), x + (sw > 2 ? sw - 2 : 0), y, 1);
        if (!slide)
            continue;
        rect(x, y, x1, y, 1);
        next = ys[(i + 1) % shown];
        if (next >= 0)
            rect(x1, next < y ? next : y, x1, next < y ? y : next, 1);
    }
}

static void draw_page(void *bmp)
{
    int i;
    g_bmp = bmp;
    rect(0, 0, HEAD_X1, 8, 1);          // the title again, with the unkept mark; the tempo and the bottom bar stay
    title(keep.valid ? "ACID GEN *" : "ACID GEN");    // * an unkept line, until YES or NO
    rect(0, 10, 127, 53, 0);
    draw_line();
    for (i = 0; i < KNOBS; i++)
        knob_label(i);
}

void acid_gen_draw(void *bmp, void *ctrl)
{
    (void)ctrl;
    if (up())
        draw_page(bmp);
}

void acid_gen_tick(char *ctrl)
{
    if (keep.valid && keep.pattern != live_pattern())
        keep.valid = 0;                 // another pattern: the line stays where it was written
    gen_leave_hidden();
    if (pop_ticks && !--pop_ticks) {
        pop_knob = -1;
        redraw = 1;
    }
    if (redraw) {
        redraw = 0;
        ctrl[CTRL_REDRAW] = 1;
    }
}

void acid_gen_project(int how, unsigned dropped)
{
    (void)how;
    (void)dropped;
    keep.valid = 0;
    redraw = 1;
}

int acid_gen_enc(void *brain, char *event)
{
    int k = *(int *)(event + 12), d = *(int *)(event + 16), v;

    (void)brain;
    if (k < 0 || k >= KNOBS || !up() || pad_mode)
        return 0;
    if (!len_set) {                     // LEN starts at the track's length
        word_t pattern = live_pattern();
        void *trk = pattern ? track_of(pattern, selected_track()) : 0;
        unsigned char *dd = trk ? track_data(trk) : 0;
        if (dd && dd[TRACK_LENGTH] >= 1 && dd[TRACK_LENGTH] <= STEPS)
            val[K_LEN] = dd[TRACK_LENGTH];
        len_set = 1;
    }
    v = val[k];
    if (k == K_SCALE) {
        int *t = &list_turns[k];
        if ((d > 0) != (*t > 0))
            *t = 0;
        *t += d > 0 ? 1 : d < 0 ? -1 : 0;
        if (*t >= LIST_DETENTS || *t <= -LIST_DETENTS) {
            v += *t > 0 ? 1 : -1;
            *t = 0;
        }
    } else if (k == K_SEED)
        v += d;                         // any seed will do: stock's speed-up
    else if (k == K_LEN || k == K_ROOT)
        v += d > 0 ? 1 : d < 0 ? -1 : 0;
    else
        v += d > 0 ? PERCENT_STEP : d < 0 ? -PERCENT_STEP : 0;
    v = v < val_min[k] ? val_min[k] : v > val_max[k] ? val_max[k] : v;
    pop_knob = k;
    pop_ticks = POP_TICKS;
    redraw = 1;
    if (v != val[k]) {
        val[k] = v;
        line_write();
    }
    return 1;
}

int acid_gen_key(void *brain, char *event)
{
    int key = *(int *)(event + 12), flags = *(int *)(event + 16);
    int press = (flags & KEY_PRESSED) && !(flags & KEY_REPEAT);

    (void)brain;
    if ((key == KEY_YES || key == KEY_NO) && up() && !pad_mode
        && !((is_key_held_t)IS_KEY_HELD_AT)(KEY_FUNC)) {
        if (press) {
            if (key == KEY_NO)
                line_undo();
            else
                keep.valid = 0;
            redraw = 1;
        }
        return 1;
    }
    return 0;
}
