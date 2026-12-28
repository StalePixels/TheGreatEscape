# The tests

| Test | What it checks | It needs |
|---|---|---|
| `rules/run.sh [SECONDS]` | the original plays a list of moves in MAME's Spectrum, `src/rules` plays the same on the computer, and the whole state is compared after each pass | `ESCAPE_MAME`, the command for MAME, a C compiler, Python 3, the tape file in `original/` |
| `next/replay.sh [SECONDS]` | the same moves on the Next against the rules on the computer | `ESCAPE_HARNESS`, a C compiler |
| `next/stage.sh NAME "STEPS" SECONDS TIME ...` | runs the NEX from NextZXOS with steps from `next/stage.lua`: keys, places, values of variables. It saves pictures and prints | `ESCAPE_HARNESS`, the folder of pinesy-harness |

`next/ay.py LOG MEMORY` judges the sounds and the tune from a run of `stage.sh` with the step `ay`. MEMORY is the file from `tools/map/memory.py`.

`leaks.py NEX` looks for bytes of the tape in the NEX and in every file for git.

With `ESCAPE_TIMES=1`, `next/stage.sh` also logs how long the parts of a turn take.

All runs of MAME are without sound.

`python3 tools/map/check.py` checks the map of the tape.
