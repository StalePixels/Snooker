# Snooker

Snooker, written by T. Bell for Visions in 1983, on the ZX Spectrum Next. It is the same game with a new engine: a table and balls in up to 256 colours, balls that move at every frame, a cue that you see, a mouse, and the sound of real balls. It is made with [SPO/OGE](https://github.com/StalePixels/SPOOGE).

It plays your own copy of the original. The texts, the places of the balls, the keys and the tunes come from that file, and the game does nothing without it.

<img src="docs/screenshots/title.png" width="320" height="256" alt="The loading screen: a cue points at the white ball, with the reds under the lamp"> <img src="docs/screenshots/break.png" width="320" height="256" alt="The reds roll apart after a hard shot"> <img src="docs/screenshots/aim.png" width="320" height="256" alt="The cue is drawn back and the power grows">

## Get the game

The game is on SPUN, the Next's package manager: [Snooker Enhancer](https://spun.nextbestnetwork.com/catalogue/z7we12). On a Next with SPUN:

```
.spun get z7we12
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/z7we12/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/snooker](https://www.stalepixels.com/dev/spooge/snooker/).

## What you need

- A ZX Spectrum Next, with 1 MB or 2 MB.
- The original, `Snooker (Currys).tzx`, 6370 bytes with CRC32 `CD96EF84`, in the folder of `Snooker.nex`. When it is not there and the Next has WiFi, the game downloads it at the first start.

## How to play

Put the white ball in the D. Then put the cross where the white ball must go, hold fire for the power, and let go. While fire is down, a direction gives spin, which counts when the first ball touches something.

A red comes first, then any colour, and so on until the reds are gone. Then come yellow, green, brown, blue, pink and black. The arrow in the panel points at the ball that is on.

| Play | |
|---|---|
| Mouse | moves the cross. The left button is fire. Push the mouse while the button is down for spin |
| Q W E, A D, Z X C | the eight directions around S |
| T Y U, G J, B N M | the same around H |
| 6 7 8 9 | left, right, down, up |
| S, H, 0 | fire |
| Kempston joystick | when it is on in the options |

| While you aim | |
|---|---|
| 1 | take balls away, for practice: fire deletes the one that flashes, any other key goes on |
| 2 | end the game: Y or N |
| 3 | after a foul of the other player: Y gives the turn back, N makes any colour the ball that is on |

| Options | |
|---|---|
| 1, 2, 3 | joystick, one or two players, 10 or 15 reds |
| S, or the left button | start |

In a game of one, your fouls are counted in place of the second player's points.

## Build it

You need git, GNU make, Python 3.9 or later, and Docker with the image `z88dk/z88dk:latest`.

```
git submodule update --init
make release
```

The result is `build/release/Snooker.nex`. The build does not need the original.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
