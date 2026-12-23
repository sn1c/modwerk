# Acid Voice: testing

Local prototype. Host tests: `tools/run_host_test.sh`. Emulator runs are recorded in the owner's MODLOG.

ACID GEN (0.0.4), rytm-emu: SRC on the SYNTH page of an SY ACID 303 track opens it and again closes it, and a BD track
never opens it; knob turns write the line, NO puts back the track's trigs and notes as they were, YES keeps the line
(NO after it changes nothing), leaving by SRC keeps it, a turn while playing rewrites the line as it plays, and the line
survives the power-fail save and a cold boot.

0.0.5, rytm-emu: the title on stock's header rows; LEN a step a detent and OCT, DENS, ACC, SLD 5 % a detent however
fast the knob turns (8 quick detents: LEN 16 to 8, OCT 20 to 60 %); accents three rows tall, slides joined to the next
note; the 0.0.4 cases again.

0.0.6, rytm-emu: a pattern with stock's swing trigs on every even step keeps them all through lines, NO, YES and more
lines, and over the power-fail save (0.0.5 cleared them on the steps a line left empty).

0.0.6, rytm-emu: ACID GEN behind AMP (AMP pressed twice on an SY ACID 303 track, again for the AMP page; BD's AMP
never shows it); SRC pressed twice stays on the SYNTH page, stock's again. A pattern with stock's swing trigs on every
even step keeps them all through lines, NO, YES and more lines, and over the power-fail save (0.0.5 cleared them on
the steps a line left empty). The 0.0.4 and 0.0.5 cases again.
