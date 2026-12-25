# Page Reload Fix: tests

In rytm-emu, OS 1.74, on the author's set with and without the module: TM21 (without) and TM22 (TM21 plus Page
Reload Fix 0.1.0-local, package `8937e332…`), each from its own cold boot with BD ANALOG on BD (808, its defaults).
The scripts are `srcno.py`, `srcno2.py` and `srcno3.py` in the author's `out/scratch/prf/`. Hits are compared from
their onset, 0.4 s, on BD's USB channel.

## PR01: [SRC]+NO brings back the saved type

BD selected, SYNTH page, kit saved (YES+PLAY MODE) on 808; hit A. B tapped (909) and TUN turned; hit B. [SRC]+NO;
hit C.

| | A | B | C |
| --- | --- | --- | --- |
| TM21 | 0.349 | 0.445 | 0.445: still 909 (the bug) |
| TM22 | 0.349 | 0.445 | 0.349, sample for sample as A |

On TM22 the screen reads RELOAD PAGE with B's label back to TON (808) and TUN back at its saved position.

## PR02: other pages leave the type

After PR01, B tapped (909) again and [FLTR]+NO: the next hit is still 909 on TM22 (peak 0.445).

## PR03: another machine saved

BD HARD on BD, kit saved; BD ANALOG chosen, B tapped (909), [SRC]+NO. Stock gives the page its defaults (the saved
sound has another machine); TM22 sets 808 with them, the hit sample for sample as a fresh BD ANALOG's. TM21 stays
on 909 (peak 0.445).

## PR04: LFO 2 follows the live sound

Kit saved, BD's LFO 2 changed without saving (WAV 0 to 256, DEP 16384 to 16640), [SRC]+NO: LFO 2's settings for BD
(its engine's row) are the same before and after, on both builds. `ev_sound_applied` reads the live sound, which
LFO 2's page writes.

## PR05: nothing else changes

Each custom machine's pad hit (BD ANALOG, SY RAVE on SD, SY KEYS on RS, SY MONO on BT, HH Alloy on CH, SY ACID 303
on LT and MT) sample for sample as TM21's. SD: kit saved, hit, [SRC]+NO, hit: the two hits differ by the same amount
on TM21 and TM22 (max 0.4918), so not from this module. The image's lockfile is identical to TM21's.

## Not tested

Hardware; the type of a digital voice machine other than BD ANALOG.
