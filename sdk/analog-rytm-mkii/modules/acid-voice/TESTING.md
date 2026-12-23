# Acid Voice: testing

Local prototype. Host tests: `tools/run_host_test.sh`. Emulator runs are recorded in the owner's MODLOG.

ACID GEN (0.0.4), rytm-emu: SRC on the SYNTH page of an SY ACID 303 track opens it and again closes it, and a BD track
never opens it; knob turns write the line, NO puts back the track's trigs and notes as they were, YES keeps the line
(NO after it changes nothing), leaving by SRC keeps it, a turn while playing rewrites the line as it plays, and the line
survives the power-fail save and a cold boot.
