# Snooker

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/Snooker.nex`. `make release` builds `build/release/Snooker.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## This game

`docs/map.md` describes the original: its data, its rules, its times and its faults. `tools/map/map.json` has every item, and `tools/map/check.py` decodes them.

| Place | What is there |
|---|---|
| `src/splash/` | bank 22: the Stale Pixels splash, the first thing that `main` calls. It runs once, and its bank is free after it. `keys.bin` and `keys.h` go in git |
| `src/main.c` | the splash, the start and the loading screen, then the options and a game, again and again |
| `src/rules/` | bank 16: `balls.c` the way of the balls, `turn.c` what is on and where the colours go back to, `real.c` the ROM's arithmetic. `state.c` is in main memory |
| `src/view/` | bank 17: `draw.c` Layer 2, `view.c` the sprites, `cue.c` the cue |
| `src/front/`, `src/play/` | bank 18: `menu.c` the options, `play.c` a game. `play/state.c` is in main memory |
| `src/sys.c` | the interrupt, the clock, bytes of the original, texts, boxes |
| `src/sound.c` | samples, which the copper writes to a DAC, and the tunes on the AY |
| `src/keys.c` | keyboard, joystick, mouse |

`src/game.h` has the table of pages, and what the parts give each other.

- **Rules never draw.** They compile on any computer, and `test/rules` compares them with the original. Run it after each change of `src/rules`.
- **Rounding decides shots.** `real.c` rounds as the ROM's calculator does, with its fault in the division. Do not replace it with other arithmetic.
- **Time is in units of 16 T-states of the original.** `tick()` waits for a frame and returns the units that went by, so the speed is the same at 50 and 60 Hz. The passes of a shot come at a fixed rate, and the picture is between the last two.
- **Texts are not in the source.** `text(address, ...)` prints from the original. The word for the mouse in the options is the one exception, because the original has no mouse.
- **MMU2 and MMU3 are windows.** Each function that uses one maps it first. Before a read of the card, MMU3 has page 11.
- **Banks call each other through main memory** with `CALL`, `CALL_U8` and `ASK`. `sp.py audit` finds a call that does not.
- **One struct for each ball.** With one array for each value, zsdcc can drop one of two reads at the same index (z88dk array-same-index-one-read). For the same reason, a loop over two arrays goes with pointers.

### The picture

Layer 2 is 320x256. The middle of a ball is at 9.25 + 1.25 x and 221 - 1.25 y of the rules' places: `screen_x` and `screen_y` in `view.c`, `ball_x` and `ball_y` in `tools/art/scenes.py`. Change both or none.

All pictures are painted from nothing, because the original draws its table with tiles and its balls with one bit for each pixel. `python3 tools/art/scenes.py` writes `data/scenes.bin`, `src/scenes.h` and `gfx/palettes/sprites.nxp`, and with `--png` the pictures to `build/art`. `loading.py` has the loading screen, `font.py` the letters, `sprites.py` the balls, `samples.py` the sounds. No picture has a dither.

Sprites, from the top: the cross, the cue, the balls, those that fall into a pocket, the shadows. `cue_make` draws the cue once for each shot, into tiles that then move together.

### What is not as in the original

- With more than one ball in motion the original gets slower, and it stops for each touch and each sound. Here the balls keep the speed that one ball has.
- All keys that are down count together. The original takes one at a time.
- The mouse. In the options its name is in the place of Interface 2. The keys of Interface 2 still work.
- The cue, the shadows, the balls that fall, and the sounds of the balls.
- With the cross exactly on the white ball, the shot has no speed. The original stops with an error.
- A colour that finds all homes taken goes to its own. The original never ends its search.
