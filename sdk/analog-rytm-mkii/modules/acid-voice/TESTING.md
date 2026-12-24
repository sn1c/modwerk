# Acid Voice: testing

Local prototype. Host tests: `tools/run_host_test.sh`. Emulator runs are recorded in the owner's MODLOG.

ACID GEN (0.0.4), rytm-emu: SRC on the SYNTH page of an SY ACID 303 track opens it and again closes it, and a BD track
never opens it; knob turns write the line, NO puts back the track's trigs and notes as they were, YES keeps the line
(NO after it changes nothing), leaving by SRC keeps it, a turn while playing rewrites the line as it plays, and the line
survives the power-fail save and a cold boot.

0.0.5, rytm-emu: the title on stock's header rows; LEN a step a detent and OCT, DENS, ACC, SLD 5 % a detent however
fast the knob turns (8 quick detents: LEN 16 to 8, OCT 20 to 60 %); accents three rows tall, slides joined to the next
note; the 0.0.4 cases again.

0.0.6, rytm-emu: ACID GEN behind AMP (AMP pressed twice on an SY ACID 303 track, again for the AMP page; BD's AMP
never shows it); SRC pressed twice stays on the SYNTH page, stock's again. A pattern with stock's swing trigs on every
even step keeps them all through lines, NO, YES and more lines, and over the power-fail save (0.0.5 cleared them on
the steps a line left empty). The 0.0.4 and 0.0.5 cases again.

0.0.7, rytm-emu: stock plays note bytes 36 (C1, 32.7 Hz) to 95 (B5) at their pitch, every note below 36 at one wrong
pitch and every note above 95 at B5. ROOT a semitone a detent from C1 to B4, shown with its octave (14 detents down
from C2 stop at C1; 40 up stop at B4); played lines at C1 and at B4 (OCT 50 %) sound each trig's note within 0.15
semitone, and at B4 with OCT 100 % no note passes 95. On the host over 1000 seeds (MIN, OCT 20 %, ACC 30 %): the root
30 % of the notes, 3rd, 5th and 7th 53 %, the other scale notes 18 %; octave up 19 % of all notes, 40 % of accented
ones, 12 % of plain ones. The 0.0.6 cases again.

0.0.8, rytm-emu: OCT's jumps half an octave down, half up; one past C1 or B5 goes the other way. Host, 1000 seeds,
ROOT C2, MIN, OCT 20 %: 19 % of the notes jump, 9 % down, notes 36-70; ROOT C1: every jump up; B4: notes 71-95. Played
lines at C2, C1 and B4 (OCT 50 %) sound each trig's note within 0.15 semitone; the line drawn from an octave under
the root, three octaves up. The 0.0.7 cases again.

0.0.9, rytm-emu: SLD 100 % with DENS 100 % went silent from the third bar (0.0.8: LT's peak 0.245, 0.014, 0.003,
then 0): every step slid into the next, round the loop too, so the envelopes never restarted. Now at most three slides
run in a row, counted round the phrase's loop (host, 1000 seeds, LEN 1-64, DENS 70/100, SLD 25/100: longest run 3;
SLD 100 % still slides 60-75 % of the trigs). Played, the same settings hold LT's peak at 0.24-0.28 every bar. The
0.0.8 cases again.

0.0.10, rytm-emu: ACID GEN up on LT, then BD selected: 0.0.9 left the AMP view on ACID GEN's page, hidden for BD,
so stock drew empty knob boxes; now the view goes back to AMPLITUDE (BD's knobs drawn), LT again shows AMPLITUDE,
and AMP twice on BD stays on AMPLITUDE. The 0.0.9 cases again.

0.0.11, after Endless Acid Banger: a line keeps to the root and one to four other scale notes picked by SEED, and
DENS fills the beats first. Host, 1000 seeds, 16 steps, MIN: palettes of one, two, three, four other notes 13/36/30/21 %;
the root 39 % of the notes; 4.4 different notes a line at DENS 50 % (5.8 at 100 %); DENS 50 % fills beats 89 %, every
third step 70 %, other even steps 41 %, odd steps 15 % (8.4 trigs); DENS 0 only step 1, 100 % every step. rytm-emu
(AC36): played lines at C2, C1 and B4 (OCT 50 %) sound each trig's note within 0.17 semitone; SLD 100 % at DENS 100 %
holds LT's peak at 0.23-0.27 every bar; the 0.0.10 cases again.
