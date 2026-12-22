# HH Alloy testing

Record only what was observed, on a named build.

## 0.2.0-experimental (22 Dec 2026, sn1c)

What changed from 0.1.0: notes repitch the hit (the base's `mw_voice_play.ratio`); E is STR, a switch (TAPE: a
higher note is also shorter, as a sampler; FIX: two read heads keep the length DEC sets); F and G are stock's empty
boxes (`MW_VOICE_NONE`, repeat98/modwerk#2402); HH ALLOY is listed after HH LAB on both tracks (`home` 9). STR
borrows stock's two-value widget: `ha_tick` copies HH BASIC's RST record (id 224, checked to be slot 24's index 14,
0..1) into STR's encoder profile, picture and FUNC jump words, and `hh_alloy_params` names its value TAPE or FIX.

Source: `shasum -a 256 build.json src/* | shasum -a 256` in this folder, `a95d005c…` (the manifest's
`sourceSha256`). Package `hh-alloy-0.2.0-experimental-os1.74.elemod` SHA-256
`5999972fb2ea58d38a6627000aa862d7df474a0352a45cea1744d2204e401c6a`, built twice the same.

### Host tests

`tools/run_host_test.sh` (UBSan, `HA_CFLAGS="-isysroot $(xcrun --show-sdk-path)"`): all 31 checks pass, the 21 of
0.1.0 and ten new:

- Notes 48, 60 and 72 end at 993.3, 497.2 and 249.1 ms; a fifth up reads 698.3 cents faster; note 95 plays (peak
  0.47, 66.4 ms).
- FIX at its own pitch is TAPE's hit sample for sample; FIX's first 16 ms (the strike) are TAPE's at the same note.
- No click where FIX's heads cross: the largest step 0.465 against TAPE's 0.522. Notes −12 to +12 and TUN 0 and 127
  end within 15.1 ms of the hit at its own pitch (DEC 127 and 90). The level swings at most 0.83 dB over the heads'
  16 ms cycle. A new hit restarts the heads.
- STR turned to FIX 100 ms into a TAPE hit leaves that hit TAPE.

### rytm-emu (2ac0f1f), HA30

`HA30` SHA-256 `995b76c3feff80ae483f5ce95f5e8d746caaf968951ecfb62b897f1decfe033b`: `scripts/link-image.mjs` with the
voices base (`modwerk-base-analog-rytm-mkii-93c5cf27`) and this package alone on stock OS 1.74. ramSpare 3,811,136 B
against 3,831,392 B for the base alone: 20,256 B for the module. For comparison, `HC10` (`088276b6…`, never to be
flashed): the same base with the pinned 0.1.0 package. Both cold-booted from the same card image (YES, NO, NO, saved at
5G); `cpu exceptions` only TRAP #0. HH ALLOY chosen on CH by CC 15 = 41, the neutral voice path of
`hh-alloy-select.case`, DEC 127, notes on the auto channel; length to −50 dB under the hit's peak, on the CH/OH voice
output.

| case | result |
|---|---|
| TAPE, notes 24 30 36 43 48 55 | 991.9 701.5 496.1 331.1 248.0 165.5 ms; HC10 (0.1.0) 495.7 to 496.1 ms for every note |
| note 36 (the track's note) against HC10 | CH/OH voice and MAIN L sample for sample the same (95,838 samples, 0 differ; HA30 one 32-sample block earlier) |
| FIX by CC 23 = 127, the same notes | 506.5 502.7 496.1 490.7 487.8 485.2 ms |
| CC 23 = 1 | FIX (506.5 / 485.2 ms at notes 24 / 55) |
| STR by two panel steps of E | FIX (the same lengths); one step of the emulator's `--nudge` (4 counts) can leave a switch where it was, stock's RST alike (6 counts a step) |
| step lock: GRID RECORDING, step 5 held, E turned, then PLAY (TUN 127) | against a plain trig on step 5, the locked hit is the same for 16.02 ms from its onset (FIX's strike), then differs, in both bars; every other step the same |
| CH machine list | … CH METALLIC, OH CLASSIC, OH METALLIC, HH BASIC, HH LAB, HH ALLOY, then UT NOISE, UT IMPULSE |
| OH machine list | OH CLASSIC, OH METALLIC, HH BASIC, HH LAB, HH ALLOY, CH CLASSIC, CH METALLIC, then UT |
| screenshots (`media/capture.json`) | the machine list, the SYNTH page with STR off, STRETCH / FIX after two steps |

CPU in rytm-emu (the base's `mw_voice_meter` for slot 41, six notes at DEC 127, ticks a block), measured on the
development builds with this render: 0.1.0's voice with notes added 1241 (max 1531), TAPE 1407 (max 1697), FIX 2149
(max 2534). The emulator's timer is not cycle-exact; scaled by 0.1.0's unit figure (2.27 % mean, 3.06 % at the
dearest block, HA21): TAPE about 2.6 %, FIX about 3.9 % and 5.1 % at its dearest block. Not measured on HA30.

### On the unit: TSM6, sn1c

`TSM6` SHA-256 `1e584555503df4c6906965558e87acee52f210676d164de66cf42e0b34fe86ea`: the voices base `93c5cf27` with
this module's code (labelled `0.1.4-local`, built from the same source but for one comment in `src/ha_rom.c`) and
nine library packages: Track Swing 0.4.3, Dice Lock, Euclid Accents, Filter Hz, Improved FLTR, LFO RND, Light Taps,
Quick Trig Conditions and Improved Modulation. Its HH Alloy package equals this version's in every field but
`version` and `description`.

Analog Rytm MKII, OS 1.74, flashed, 22 December 2026, about 30 minutes, tested by sn1c: chose HH ALLOY on CH and OH;
HH ALLOY after HH LAB in the machine list; the SYNTH page with STR as a switch and F and G as empty boxes; notes from
CHRO mode's pads; TAPE and FIX by ear (FIX keeps the length when pitched); STR and other parameters locked on steps;
played in patterns beside the other modules; saved the project and got it back. Reported as working.

### Test procedure: hh-alloy 0.2.0-experimental, 2026-12-22

Build: revision `ae37f76a8708` (the module folder as committed there; the uncommitted changes were the import
records), package `hh-alloy.syx` SHA-256 `96d2a7262e63f24997b9e4dff966f656e192b1d297e1933d425a3acc7fdb99c2` (HA31:
a voices development base, `machine:base -- analog-rytm-mkii --dev`, `f88f4a32`, so that the runner can drive it).
`npm run test:procedure -- analog-rytm-mkii:hh-alloy --stock ../../firmware/stock/Analog-Rytm_MKII_OS1.74.syx --elemod /tmp/hh020-devbase/modwerk-base-analog-rytm-mkii-dev-f88f4a32.elemod --label HA31 --emu ../rytm-emu/target/release/dtboot --no-unit --out ../../out/procedure-hh-dev`,
47 s. The same with the released voices base (`93c5cf27`) rebuilds HA30 (`995b76c3…`) at step 3; its step 5 cannot
drive a release base (the link answers `bad request`). Emulator results are not hardware evidence; only what ran on
the unit is.

| # | Step | Layer | Result | Command | Evidence |
|---|---|---|---|---|---|
| 1 | Software checks | host | passed | `npm run module:doctor -- hh-alloy` | logs/01-software.log |
| 2 | Beside every other module | contract | not run: modules:compat compares the Octatrack's modules only; Analog Rytm MKII has no gate beside every other module yet |  |  |
| 3 | Name the build | host | passed | `node scripts/link-image.mjs --stock …/Analog-Rytm_MKII_OS1.74.syx --version HA31 --out …/hh-alloy.syx --elemod …/modwerk-base-analog-rytm-mkii-dev-f88f4a32.elemod --module analog-rytm-mkii:hh-alloy` | logs/03-build.log |
| 4 | DSP cost model | contract | not run: the DSP cycle scan models the Octatrack's DSP only |  |  |
| 5 | Emulator rehearsal | emulator | passed: the page case (its emulator reference recorded on this build after looking at the PNG: TUN DEC STK COL, STR off, two empty boxes, LEV); the six sound cases are the unit's | `python3 -B sdk/machines/analog-rytm-mkii/tools/rytm_test.py emu …/hh-alloy.syx sdk/machines/analog-rytm-mkii/tools/cases/hh-alloy --emu …/dtboot` | logs/05-emulator.log |
| 6 | Read the unit | unit | not run: left alone with --no-unit |  |  |
| 7 | Scripted unit pass | unit | not run: left alone with --no-unit (no development link on the tester's unit) |  |  |
| 8 | Soak | unit | not run: no soak for Analog Rytm MKII yet |  |  |
| 9 | Cost on the unit | unit | not run: no price on the unit for the Rytm yet; the emulator estimate above |  |  |
| 10 | Put back | unit | not run: left alone with --no-unit |  |  |
| 11 | Agent by hand | unit | not run: the agent has no link to the unit; the rytm-emu runs above |  |  |
| 12 | Submitter's own stage | unit | sn1c's TSM6, above |  |  |

#### Edge cases for this change

| Case | Why this change makes it a risk | How run | Result |
|---|---|---|---|
| a 0.1.0 sound at the track's note | TAPE must stay 0.1.0's hit | rytm-emu, HA30 against HC10 (0.1.0) | pass: sample for sample |
| a 0.1.0 sound with E set | E was an unlabelled dial in 0.1.0 and is STR now | rytm-emu on HC10: the CH track's index 16 (`0x8000e870`, `0x8000fa68`) after CC 23 = 127 and after 20 panel steps of E | known issue: CC 23 wrote 127, so such a sound opens in FIX; panel steps left 0 (README, changelog) |
| notes far from the track's note | the new repitch and FIX's heads | host (−12..+12, note 95); rytm-emu notes 24..55 | pass |
| STR changed while a hit rings | a hit keeps the mode it started with | host check | pass |
| STR locked on a step | the lock reaches the voice through the borrowed switch record | rytm-emu, step 5 | pass: FIX from 16.02 ms, both bars |
| STR's record borrowed from RST (id 224) | `ha_tick` writes STR's RAM record; RST's must stay as it is | rytm-emu (TSM6): RST and STR flip alike; `ha_tick` checks id 224 first and writes only STR's record | pass |
| F and G | `MW_VOICE_NONE`: CCs and turns must not write them | rytm-emu on a scratch image (the base and HH Alloy with the empty-box change, before the STR switch): CC 19 and 21 at 127 leave indices 12 and 14, turns of F and G do nothing; without the change CC wrote 127 | pass |
| the machine lists | `home` 9 moves HH ALLOY | rytm-emu, CH and OH lists | pass: after HH LAB on both |
| project save and reload | STR lives in the sound | sn1c's unit (TSM6) | pass |
| beside other modules | Track Swing times the trig the voice plays | sn1c's unit (TSM6, nine modules) | pass by ear |
| FIX's CPU | two read heads | rytm-emu meter, scaled | about 3.9 % mean, 5.1 % dearest block (estimate); not measured on a unit |

#### For the pull request

Tested on a unit: TSM6 (`1e584555…`; this version's code, labelled 0.1.4-local, beside nine library modules), Analog Rytm MKII, OS 1.74, flashed, by sn1c.
Edge cases: the table above, one row a case.

### Not tested

- This build alone (HA30) on a unit, and the seven unit cases in
  `sdk/machines/analog-rytm-mkii/tools/cases/hh-alloy/` (updated for STR); on the unit the page case needs a new
  reference (0.1.0's showed three unlabelled dials).
- The CPU on the unit with FIX, a soak, FIX with slides by ear.

## Host tests (0.1.0-experimental, 28 Nov 2026)

`tools/run_host_test.sh` builds the voice (`src/ha_rom.c`, `tools/rom_test.c`) for the host with dsp.h's EMAC model and UBSan and runs it; on this macOS it needs `HA_CFLAGS="-isysroot …/MacOSX26.5.sdk"`. All 21 checks passed:

- The table: 16,000 samples at 32 kHz (500 ms), every one a 6-bit value. TUN 64 reads 2/3 of a table sample an output sample (32 kHz); TUN 0 and 127 move it −750 and +738 cents.
- DEC 127 follows the table's own fall (the gain moves 0.58 dB from 100 to 400 ms) and the hit ends with the table at 497 ms. The last 32 ms step at most 0.006 a sample against a 0.68 peak: no click at the end. DEC 0 is under −90 dB after 300 ms; DEC 64 rings 68 dB louder than DEC 0 from 200 to 300 ms. A DEC change after the hit leaves its tail as it was.
- STK 127's first 4 ms are 4.3 dB over STK 64's, STK 0's first 2 ms 14.6 dB under; after 10 ms STK changes nothing. COL 0, 64 and 127 brighten it in order. Velocity 127 is 8.6 dB over velocity 30.
- The defaults at velocity 127 peak at 0.68; every knob at its ends peaks at 0.70 and never wraps. The mean is 0.011: the hit's own DC, kept (README). TUN 127 ends at 325 ms, TUN 0 at 766 ms. A retrigger starts no louder than the ringing hit.

## Test procedure: hh-alloy 0.1.0-experimental, 2026-12-01 (the pinned package)

Build: revision `c2e582ffa`, image `HA24` SHA-256 `c541926e4e29f3167e666d73470bc606567d8190f049bc836f3546579e655f27`: the pinned package `hh-alloy-0.1.0-experimental-os1.74.elemod` (`94b25152`) alone on a voices development base built from main (`d430033c`), linked by `scripts/link-image.mjs` from the package, not from source. `HA25` SHA-256 `6551fab2cd650d38e40e6e83f55fa4b41a32845a6b5fd7664ff6e091b46780d3`: the same with the pinned SY RAVE and SY MONO packages, the same store layout.

`npm run test:procedure -- analog-rytm-mkii:hh-alloy --package HA24.syx --link --emu DTBOOT`: steps 1 (module:doctor), 3, 5 (rytm-emu: the page case; the six sound cases are the unit's), 6 and 10 (ident: the flashed DV01 unchanged) passed. Step 7 stopped before its first case because the runner's `python3` had no numpy; the same command, `rytm_test.py unit cases/hh-alloy --label DV01 --image HA24.syx --allow-state-change`, then ran from the agent's virtual environment on the image the procedure had RAM-booted. Steps 2, 4, 8 and 9 have no Rytm tool yet; step 9's whole-unit load was not measured (the slot meter gave 2.27 % for this voice on HA21).

Cases on the developer's MKII (OS 1.74, flash DV01, a scratch project; CH output over USB, dBFS):

| Case | Result |
| --- | --- |
| page | pass: TUN DEC STK COL, three unlabelled dials, LEV (reference re-recorded: the stored one was HA01's page) |
| select | pass: −79.5 while choosing, then one hit at −13.0 |
| decay | pass: `len20` 43 / 127.5 / 257.5 ms at DEC 0 / 90 / 127; −80.7 after a short hit |
| dec-hold | pass: `len20` 128.0 with DEC set to 0 50 ms into a DEC 90 hit, 128.0 left at 90 |
| choke | pass: the open hat's tail 400 ms in −80.1 when a CH hit came 150 ms in, −51.5 alone (the case now checks the tail by 25 dB; the first design's `len20` test cannot tell a choke for this hit, which falls 20 dB in 258 ms on its own) |
| velocity | pass: −30.5 at 30, −10.0 at 127 |
| beside (HA25) | pass: SY RAVE on BD and SY MONO on SD (their pages read on the unit) hit with HH ALLOY on CH: CH −13.2 alone, −12.9 with both, `len20` 258.5 both times, no dip |

After merging main with the Rytm base-next (#1934), 2 Dec 2026: `HA26` SHA-256 `42e6c289d87e717f5cbd5b49cb283f941a8591f7ce11b19f1f801aaed8c1d0f7`, the same pinned package on a voices development base built from the merged tree (`5dcbcf6f5`, dev base `7814615b`), RAM-booted on the same MKII: page, select, decay, dec-hold, choke and velocity pass (CH −12.95 dBFS, `len20` 43 / 127.5 / 257.5 ms at DEC 0 / 90 / 127, choked tail −79.9 against −51.7). `HA27` SHA-256 `2fa69e3c4e1054ade9f0d38e8783f6dbcde16425ad7e02b0de0a595327d3e4d9`, HA26 with the pinned SY RAVE and SY MONO: `beside` passes (CH −12.96 alone and with both, no dip).

By hand, the developer on the unit with HA24 (reported): HH ALLOY on CH and OH, knob values set on both and DEC locked on steps 5 (CH) and 11 (OH); the project saved, the unit power-cycled (it came up on the flashed DV01, where the agent's capture showed the CH track's eight knobs as stock's empty boxes: the base without the module shows nothing and does not hang); HA24 RAM-booted again and the project loaded: "todo vuelve", both machines, their values and the locks.

## Builds

On the development base's voices variant (`879c6c23`), linked by `scripts/link-image.mjs` on stock OS 1.74, store layout 0x92b7e214:

- `HA21`: the ROM voice as a prototype beside the synth engine of the earlier designs (`-DHA_ROM`), sha256 `123d5e153b6f068981b6438e58bad3d94758dc847b7cddccf434e99b4820aa4a`.
- `HA22`: this version, sha256 `42906dbb2e872144cab4609c6f0ef89e5d4bbc258ad9d4f0cb6e16736276a884`, ramSpare 86,528 B against 105,256 B for the base alone (18,728 B for the module). HA22 adds to HA21 the fade of the table's end in playback, the single type and the unlabelled E, F and G; its voice is the same.

## rytm-emu (2ac0f1f, 28 Nov 2026)

HA22, two scratch cases (not in the repository): HH ALLOY chosen on CH, notes with DEC, STK, COL and TUN at their ends, then the link still answers and slot 41's meter counted blocks: pass. The SYNTH page reads TUN DEC STK COL above, three unlabelled dials and LEV below. The six cases in `sdk/machines/analog-rytm-mkii/tools/cases/hh-alloy/` need a unit (sound): not run.

## Unit (28 Nov 2026)

One MKII on OS 1.74, its flash holding the development base SC02; every build RAM-booted over the link (`rytm_link.py ramboot`), nothing written to the flash.

- `HA21`, the base's `mw_voice_meter` for slot 41, the developer's pattern on pad 10 (OH), 10 s: 2.27 % of the audio block mean over 9,429 blocks (the voice rang 63 % of the time), the dearest block since boot 3.06 %. By ear, the developer: "the best hat I've ever heard"; with DEC at 127 the end of the hit clicked.
- `HA22`, by ear, the developer: no click at the end with DEC at 127.
- `HA23` (29 Nov 2026): HA22's voice with E, F and G marked as having no parameter (`MW_VOICE_NONE`, names 0), linked on a voices development base built from the base change in repeat98/modwerk#2402 (`7a0920789`, dev base `3168fcf2`), sha256 `00342a00c3e18cf3ff96550fdac9b10de85309b67c134a5652311fc6f6ef89a3`. The developer, on the unit: HH ALLOY opens on pads 9 and 10, and E, F and G show stock's dithered boxes, as on CY CLASSIC. In rytm-emu the same image passed that base's `knob-none` case (CCs, turns and a lock on E, F and G change nothing; TUN takes all three). This version keeps the unlabelled dials until that base is in `main`.

The design before this one, the synth engine (twelve sine partials and three noise bands, HA06 to HA20 on the same unit and day), measured 8.8 to 10.6 % mean and 13 to 15 % at the dearest block, and the whole unit at 81.2 % mean against 68.5 % with stock's OH CLASSIC on the same pattern (`core_audio_load`, HA17); that cost is why the hit became a ROM. The synth engine left the folder before this release; Git history keeps it.

A lesson for C or assembly in a voice: HA16, with inline assembly that loaded `%0` (a `"+m"` operand: the struct's first word) where it meant `%1` (its address), hung the unit at the first note; a power cycle brought SC02 back. rytm-emu gave `FAULT vector 4` on the same image and passed the corrected one (HA18), whose assembly then matched its C on every block (3,718 blocks, 0 differing words). Run a new image in rytm-emu before the unit.

## Not tested

- The whole unit's load with this voice (`core_audio_load`), a Part or kit reload while it rings, the analog filter after the voice by ear, a soak.
