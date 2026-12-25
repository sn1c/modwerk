# Page Reload Fix

[SRC]+NO (RELOAD PAGE on a drum track's SYNTH page) brings back a digital voice's saved type with its knobs. Stock's
page reload copies the page's parameter words from the saved kit, but a digital voice's type (BD ANALOG's 808/909)
is the Modwerk base's sound field `mw_voice_type`, which that copy does not reach; and the copy applies the sound
through 0x4011f5c4, not 0x4011f60a, the apply the base follows. So on a kit saved with 808, tapping B to 909 and
pressing [SRC]+NO brought the knobs back and left the voice on 909. NO+MUTE and NO+PLAY MODE were already right.

It detours the copy's apply of a drum-track sound (0x400af45c in 0x400af32c, `src/site.s`). On a SYNTH page (the
copy's machine argument is not -1) it sets the live sound's type from the saved sound when the two have the same
machine, and to 0 otherwise, as stock gives the page's knobs their saved values or their defaults; then it calls the
base's `mw_voice_applied`, so the voice plays the type from the next hit and every `ev_sound_applied` subscriber
reads the sound again (`src/reload.c`). Other pages and the FX track are left to stock.

It needs a set with a digital voice machine (the base's voices or send-bus variant). Local build (0.1.0-local) for
the author's unit.
