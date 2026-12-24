# Project Name Fix

A loaded project keeps its own name. Stock OS 1.74 copies a loaded project's name over the current one without
clearing it first, so a shorter name keeps the end of the longer one: 303 ACID loaded over NEW PROJECT shows, and
SAVE PROJECT AS offers, 303 ACIDECT. This fix clears the 16-character name field before the copy, as stock already
does for kits, sounds and settings.

It changes one call in the project load (0x4000cda2, `src/project-name-fix.s`), which runs at power-on and at
LOAD PROJECT. Saving, CREATE NEW, kits and sounds are untouched.

A project already saved under a wrong name keeps it; rename it once with SAVE PROJECT AS.

Local build (0.1.0-local) for the author's unit. Stock fixes go into the Rytm base upstream, not a module.
