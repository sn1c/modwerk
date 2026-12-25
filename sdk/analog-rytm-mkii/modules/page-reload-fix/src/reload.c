// SPDX-License-Identifier: GPL-2.0-only
// page-reload-fix: a SYNTH page's RELOAD PAGE ([SRC]+NO) brings back a digital voice's type (BD ANALOG's 808/909)
// with the page's knobs. The type is the base's sound field mw_voice_type, which stock's copy of the page's words
// does not reach, and stock's apply there (0x4011f5c4) is not the one the base follows (0x4011f60a), so the base
// would go on playing the edited type until the next kit or sound load.

#include "analog-rytm-mk2/store.h"

STORE_FIELD(mw_voice_type);

void mw_voice_applied(void *sound, int track);

#define TRACKS 12
#define KIT_SOUNDS 0x2a     // a kit's first drum-track sound
#define SOUND_LEN 152
#define SOUND_MACHINE 104   // the byte the copy compares between the saved and the live sound

// From site.s, before stock applies the reloaded sound: live and saved are the live kit and its saved copy.
void page_reload_fix(unsigned char *live, unsigned char *saved, int track, int machine)
{
    unsigned type = 0;
    if (machine == -1 || (unsigned)track >= TRACKS)
        return;
    live += KIT_SOUNDS + SOUND_LEN * track;
    saved += KIT_SOUNDS + SOUND_LEN * track;
    // Stock gives the page's knobs their saved values when the machine is the saved one and their defaults
    // otherwise; the type follows the same rule (0 is the default).
    if ((signed char)saved[SOUND_MACHINE] == (signed char)live[SOUND_MACHINE])
        type = core_store_get(STORE(mw_voice_type), saved, 0);
    core_store_set(STORE(mw_voice_type), live, 0, type);
    mw_voice_applied(live, track);
}
