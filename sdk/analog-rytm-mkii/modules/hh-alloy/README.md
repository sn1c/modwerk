# HH Alloy

## Overview

HH ALLOY, a digital hi-hat for the Analog Rytm MKII (OS 1.74), by @chevyone. Version 0.2.0-experimental.

The classic 909-style hat of house music. One open hat, played from a small sample ROM: chevyone's own hit, 500 ms, mono, kept at 6 bits and read at 32 kHz, the depth and fixed hat clock of the early-80s drum machines' hat ROMs. The quantisation and the reading's images give it the grain of those machines. An envelope shapes it from a closed hat to the whole ring, the strike's first milliseconds and the colour can be pushed, and the voice's stream then goes through the track's own analog filter, AMP and OVR, as Analog BD's does. It costs about 2.3 % of the audio block while it rings (3.1 % at its dearest block), measured on a MKII with 0.1.0; 0.2.0's FIX costs more (Tests and measurements).

From 0.2.0 the hat follows notes, a semitone a note, and STR chooses how: TAPE, as a sampler repitches (a higher hat is also shorter), or FIX, as an analog hat's tune (the length stays).

## Controls

| A TUN | B DEC | C STK | D COL |
| --- | --- | --- | --- |
| **E STR** | **F** – | **G** – | **H LEV** |

- **TUN**, Tune: the ROM's reading rate, centred at 64 (32 kHz), 3/8 of a semitone a step over ±0.625 octave. In TAPE faster is higher and shorter, slower lower and longer: at 127 the hit lasts about 324 ms, at 0 about 771 ms. In FIX it moves the pitch only.
- **DEC**, Decay: the envelope over the hit's own ring. 127 leaves it open: the hit sounds as recorded, all 500 ms. Lower closes it: it holds for a twentieth of its fall (at most 20 ms), then falls 60 dB in 132 ms at 0 up to 1.5 s at 126, evenly on a log scale.
- **STK**, Strike: the hit's first 6 ms. 64 as recorded, 127 up to twice as loud, 0 down to nothing.
- **COL**, Colour: a tilt around 2 kHz. 64 as recorded, 0 darker, 127 brighter.
- **STR**, Stretch (0.2.0): a switch, TAPE (the default) or FIX, below.
- **LEV**, Level: the voice's level into the filter, as every Rytm machine has.
- F and G have no parameter: stock's empty boxes, as on UT IMPULSE; no turn, CC or NRPN reaches them.

**Notes** (0.2.0) move the hat a semitone a note: CHRO mode's pads, MIDI notes and a trig's NOTE. The track's own note plays the hit as 0.1.0 did, sample for sample.

**STR**, Stretch, on E: how TUN and the note play, taken at the hit like DEC, so a lock sets it for one step. It is drawn, stepped and named as stock's switches (HH BASIC's RST lends its picture and encoder profile) and reads TAPE or FIX. CC 23: 0 TAPE, 1 to 127 FIX (any value but 0).

- **TAPE** (0, the default): TUN and the note move the reading, so a higher hat is also shorter, as a sampler repitches.
- **FIX** (1): TUN and the note move the pitch only; DEC alone sets the length, as an analog hat's tune does (at DEC 127 the hit lasts about 490 ms at every note). Two read heads take turns from where the hit is, crossfading every 16 ms. The first 16 ms, the stick, play as in TAPE; at TUN 64 on the track's own note FIX is TAPE, sample for sample. Far from the track's note it smears a little and, with a short DEC, sounds 1 to 2.5 dB quieter (4.5 dB at two octaves up).

**Velocity** plays the hit louder (127 at full, 100 at 82 %, 30 at 37 %) and with more strike (STK up 1 for every 2 of velocity over 100, down below).

**Locks and turns.** DEC, STK, STR and the velocity are taken when the hit starts and hold for the hit: a step locked to a long DEC rings out even when the next step goes back to a short one, so closed and open hats alternate on one track. TUN and COL follow a turn or a lock while the hit rings, gliding over about 5 ms.

## Usage

The CH and OH tracks' machine lists, in the HH section after HH BASIC and HH LAB (FUNC + SRC). CH and OH share one voice, as on stock, so a closed hat on CH cuts an open one on OH: the new hit starts from where the old one's level is, without a click. Only that voice runs HH ALLOY, so at most one rings at a time.

### Quick tutorial

1. Select the CH track, press FUNC + SRC, choose HH ALLOY in the HH section and press YES. Play the pad: the whole open hat.
2. Put a trig on every 16th step and turn DEC down to 20 for a closed hat.
3. Lock DEC to 127 on steps 3, 7, 11 and 15 (hold the trig, turn B): open hats between the closed ones, on one track.
4. Turn STK up for a harder stick, COL down for a darker hat, TUN down for a lower, longer one.
5. Play it from CHRO mode's pads: in TAPE a higher pad is also shorter; turn E to FIX and every pad keeps the length DEC sets.
6. Choose HH ALLOY on the OH track too: a closed hat on CH cuts the open one on OH, as stock's hats do.

### Changes to stock flows

None: HH ALLOY is a machine of its own in the machine list. Choosing another machine, kits, sound locks and saving work as for a stock machine.

### From 0.1.0

0.1.0 played every note at the track's own pitch. A project saved with 0.1.0 opens with STR at TAPE and plays as before on trigs at the track's own note; a trig with a NOTE lock, a CHRO pad or a MIDI note other than the track's now plays the hat at that note, which 0.1.0 ignored. One exception: 0.1.0's E was an unlabelled dial that MIDI CC 23 could still set (panel turns could not); a sound saved with E set opens in FIX. Turn STR back to TAPE.

## Compatibility and limitations

- Built for OS 1.74 on the Modwerk base's digital voices (the voices variant; send-bus when the set also holds a send effect). It takes machine slot 41 and, for STR's switch, gives STR's own entry in stock's parameter table in RAM (`0x419a4888`) the picture and encoder profile of HH BASIC's RST, after checking that entry 224 is RST (`0x401bfbc8`); no stock site, no key gesture.
- The CH/OH voice only: not CY or CB.
- The hit keeps its own DC offset (about 4 % of full scale): at 6 bits its quiet tail rides on it and rings to the end; taken out, the tail rounded to silence from 430 ms.
- FIX far from the track's note smears a little and, with a short DEC, is 1 to 2.5 dB quieter than TAPE (above).
- In rytm-emu a single encoder step can leave STR where it was, and so does stock's RST; on the unit STR turned as expected (TESTING.md).
- Memory: about 20.3 KB of the shared module area (the 16 KB ROM most of it).

## Tests and measurements

Host tests of the voice (`tools/rom_test.c`). 0.1.0 on a MKII: the seven cases (beside SY RAVE and SY MONO too), a project save and a power cycle, and the CPU. 0.2.0 in rytm-emu: notes, STR by turn, CC and lock, the screens and the machine lists; on sn1c's MKII beside other modules: notes, TAPE and FIX, locks and saving; FIX's cost: [TESTING.md](TESTING.md).

## Authorship and licences

Original work by chevyone, GPL-3.0-or-later ([LICENSE](LICENSE)). The hit in `src/ha_rom_table.h` is chevyone's own sound, made from a synth patch with no factory sample or recording, and released with the module under the same licence; `tools/gen_rom.py` turns the recording into the table. 0.2.0's notes, STR (TAPE and FIX), the empty F and G boxes and the list position: sn1c, under the same licence. The build carries no Elektron code or tables and no instrument's samples.

## Screens and audio

Captured in rytm-emu on HA30, the voices base and the 0.2.0-experimental package alone on stock OS 1.74 ([capture.json](media/capture.json)):

- ![HH ALLOY in the machine list](media/machine-list.png) HH ALLOY in the HH section of the CH track's machine list (FUNC + SRC), after HH BASIC and HH LAB.
- ![HH ALLOY's SYNTH page](media/synth-page.png) The SYNTH page: TUN, DEC, STK, COL; STR, the empty F and G, LEV.
- ![STR at FIX](media/synth-fix.png) STR turned to FIX.

No audio yet.
