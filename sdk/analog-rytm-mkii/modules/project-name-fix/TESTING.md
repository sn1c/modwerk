# Project Name Fix: tests

## The stock bug (rytm-emu, stock OS 1.74, cb0f99d6…)

From a cold boot with NEW PROJECT current: SAVE PROJECT AS, rename to PRESETS, save; CREATE NEW; LOAD PROJECT
PRESETS (NO at "save before loading", YES to proceed); SAVE PROJECT AS offers PRESETSJECT.

- A write watch on the current name shows it written during the load by `strncpy` (0x40163924) from set_name
  (0x4002b794), called at 0x4000cda2 with the field, the loaded name and 16. The field was not cleared before.
- set_name's five other callers clear their field with 0x40097c40(field, 16) first; 0x4000cda2 is the only one
  that does not.
- Over the same run 0x4000cda2 runs twice: once at power-on and once at LOAD PROJECT.
