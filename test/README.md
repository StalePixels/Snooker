# Tests

`test/rules` compares the rules with the original. It compiles `src/rules` on this computer, and runs the player's own copy of the original in a small Spectrum, `test/spectrum`. `test/next` runs the NEX in an emulator.

The tests find what they need in variables of the shell:

| Variable | What it is |
|---|---|
| `SN_ROM` | the ROM of a 48K Spectrum, 16384 bytes |
| `SN_ORIGINAL` | the original, `Snooker (Currys).tzx`, with its full path |
| `PINESY_HARNESS` | the folder of pinesy-harness, for `test/next` |
| `SN_IMAGES` | a folder for SD card images, for `test/next` |

A C compiler with the name `cc` and Python with Pillow are needed too, and Docker for `z80.py`.

## The rules

```
python3 test/rules/run.py 5 60      60 shots with seed 5
python3 test/rules/run.py speeds    the speed of a shot, with all close calls of its rounding
python3 test/rules/run.py places    each place of the cross: in the D, and free
python3 test/rules/run.py turns     what is on, and where the colours go back to
python3 test/rules/z80.py           the rules as z88dk compiles them, in its simulator
```

In a shot, every ball is the same after every pass: place, speed and state. So are the points, the foul and the spin.

## The program

```
python3 test/next/games.py 11 8 15
python3 test/next/run.py test/next/steps/mouse.steps 70
```

`games.py` plays a whole game on the NEX with a seed, a number of shots and a number of reds. The original then gets the same choices, and both have the same state at each one. With 0 reds, only the black ball is left, near a pocket, so that the game ends.

`run.py` does a file of steps: the keys, and what to write or show at which frame. `test/next/drive.lua` has the list of commands. The second number is how many seconds the machine runs at most. The output and the pictures go to `build/test/next`.

| Steps | What they do |
|---|---|
| `look` | from the start to the end of a first shot, with pictures |
| `time` | a break with all power: the frames that came too late, and the time |
| `mouse` | the options, a game of one with the mouse, and balls that are deleted |
| `abort` | the questions, and the end of a game |
| `shots` | the pictures of the release |

With `--debug` they take the debug build, and with `SN_60=1` the machine runs at 60 Hz. `run.py missing` starts the program with no original on the card. With WiFi it gets the file from the server. `run.py splash` waits for the splash, its end, and the loading screen.

## The original in other files

`python3 test/leaks.py` looks for data, texts and code of the original in the NEX and in every file that git would take.
