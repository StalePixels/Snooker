# The map of the original

Snooker, written by T. Bell for Visions in 1983. It is machine code for a Spectrum with 16K or more. `tools/map/map.json` has every item with its place in the file, and `tools/map/check.py` decodes all of them. Every byte of the file is in an item.

## The file

`Snooker (Currys).tzx`, 6370 bytes, CRC32 `CD96EF84`. It has a BASIC loader and one block of code, both in standard blocks. The code is 6144 bytes at offset 225. It loads to 0x6800, starts there, and stays there.

```
offset in the file = 225 + (address - 0x6800)
```

Nothing is packed or scrambled. The tape has no loading screen. The letters are those of the ROM, and the arithmetic of the shot and of two balls is the ROM's calculator.

## The options

The byte at 0x69D8 has the choices: bit 0 is Kempston, bit 1 two players, bit 2 fifteen reds. The start value is 6. Keys 1, 2 and 3 turn them, and S starts. The byte stays when a game ends and the options come back.

## The balls

| Number | Ball | Kind and worth |
|---|---|---|
| 0 | white | 0 |
| 1 to 6 | yellow, green, brown, blue, pink, black | 2 to 7 |
| 7 to 21 | reds | 1 |

With ten reds, balls 17 to 21 are gone from the start.

Each ball has a byte in each of these arrays. `n` is the number of the ball.

| Address | What |
|---|---|
| 0x6C03 + n, 0x6C19 + n | home, x and y |
| 0x6C2F + n | kind |
| 0x6C8B + n, 0x6CA2 + n | x and y. Entry 22 is the cross |
| 0x6C5D + n, 0x6C46 + n | the fraction of x and y, of 256 |
| 0x6CB9 + n, 0x6CCF + n | speed in x and y, its size |
| 0x6CE5 + n, 0x6C74 + n | the sign, 0xFF is minus |
| 0x6CFB + n | state: 0 at rest, 0xFF gone, otherwise the passes until the ball slows |

x grows to the right and y upwards. The picture of a ball is 6 pixels wide and high. Its middle is at x + 3.5 from the left edge of the screen, and at line 166.5 - y.

## A turn

1. The ball that is on (0x7471). A free colour (`any_colour`, 0x7262) comes from the shot before.
   - When a red is on the table, or `any_colour` is set, the ball on is a red, and all six colours that are gone come back.
   - Otherwise `any_colour` becomes 1, and the ball on is the first colour that is still there. Colours after it come back, and those before it do not. With no colour left, the game is over.
2. The points of the last shot go to the scores (0x79FB), see [Points](#points).
3. The table is drawn again. When the white ball is gone, the player places it (0x72C9).
4. When `any_colour` is set and the ball on is a red, the player says which colour (0x79BD).
5. The player aims (0x727F), then sets the power (0x7541).
6. The shot (0x75BD).

A colour comes back to its home. When a ball is within 7 of that place in x and in y, it takes the next home: the order is that of the numbers up to ball 7, then ball 0.

### Place the white ball

The cross starts at 52, 50. It goes one unit for each step and stays where x is below 62 and (50 - y)² + (64 - x)² is below 600. Fire puts the ball there. When a ball is within 7 in x and in y, a text says so, and the cross starts again.

### Say which colour

The mark starts at yellow. Up and down move it by 2, left and right to the other column. It stays from 2 to 7. Fire takes it.

### Aim

The cross starts at 124, 49. x is from 8 to 233 and y from 3 to 93. The name of the ball under the cross flashes in the panel. These keys do more:

- **1** takes balls away, for practice. It goes from ball 1 to ball 21. The ball flashes, fire deletes it, and any other key goes on. Then step 1 of the turn comes again.
- **2** asks if the game ends.
- **3** is for a player who comes after a foul, in a game of two. It asks if that player passes. With yes, the other player goes again. With no, `any_colour` becomes 1, so any colour is on.

### Power and spin

Fire starts the power at 0. It grows by 1 for each step while any key is down, to 179 at most. When it is even, a direction that is held down adds 1 to the spin of that direction. The power of the shot is 5 more than the bar.

The shot starts when no key was down for 256 looks at the keyboard.

## The shot

The white ball gets the power as its speed, toward the cross: with dx and dy from the ball to the cross, and r the distance, the speed is dx · power / r and dy · power / r. Both are rounded to whole numbers.

A pass moves each ball once, in the order of the numbers. For a ball that is not at rest:

1. Its count goes down by 1. At 0 it becomes 18, and each speed of 4 or more is multiplied by 230 / 256 and cut to a whole number. When the sum of the two speeds is below 8, the ball stops. The first count of the white ball is 10.
2. The new place is the old one plus 10 / 256 of the speed. The fraction is stored at once.
3. When x is below 7 or from 234 on, the ball is at a short side. With y below 4 or from 89 on, it is in a pocket. Otherwise its speed in x turns round. It keeps its old place.
4. When y is below 2 or from 92 on, the ball is at a long side. With x below 12, from 230 on, or from 118 to 125, it is in a pocket. Otherwise its speed in y turns round. It keeps its old place.
5. When another ball is closer than 6 in x and in y, they touch. With d the line from the ball to the other one, from the whole part of its old place and its new fraction, and v its speed:
   - q = (dy · vx - dx · vy) / (dx² + dy²)
   - the ball gets (q · dy, -q · dx), and the other one v less that
   - both counts become 1
6. After 3, 4 and 5, the spin is added to the speed of the ball, and is then 0. So it goes to the first ball that touches anything.
7. Otherwise the ball has its new place.

The ROM's calculator rounds a half up. Its division loses the last bit of some results, and so a half can go down. `src/rules/real.c` does the same.

## Points

- A ball in a pocket counts its worth when it is the ball on and the white ball touched that kind first. After a red, any colour is on, and after a colour a red.
- Everything else in a pocket is a foul. So is a white ball that touches nothing, or another kind first.
- A foul is worth the ball on or the ball of the foul, the larger one, and at least 4. The largest foul of a shot counts, and its points do not.
- The points of a foul go to the other player, or to the fouls in a game of one.
- A player who scores goes on, and a text has the points of the whole break. Otherwise the turn changes.

Scores have one byte, so 256 is 0. GOES counts the shots of both players.

## Time

In fiftieths of a second, 69888 T-states each. The memory of the program is slow, and the numbers have that in them.

| What | Time |
|---|---|
| a pass with one moving ball | 0.84 |
| each further moving ball | 0.27 more |
| a step of the cross, aim | 0.385 |
| a step of the cross, place | 0.43 |
| a step of the power | 1.08 |
| from the last key to the shot | 16 |
| between the turns | 3.8 |
| a tune | 116 |

Nothing in the game waits for the interrupt. When two balls touch, the calculator stops everything for about 4 fiftieths.

## The sound

The ROM's beeper. A tune is a row of bytes to 0xFE. A byte is the tone, in tenths of a semitone below middle C. A note has 50 ms, and a 0 has 300 ms. The tune at 0x7BC0 goes up after a break, and the one at 0x7BD4 goes down after a foul.

Two balls that touch give 5 ms of a tone 1.2 semitones below middle C, and a cushion or a pocket 5 ms of a tone 2.4 below it. The game stops for each.

## Keys

0x73E5 has 7 keys for each of left, right, up and down, then 3 for fire. Q, E, Z and C are in two rows, for a diagonal. The program takes one key at a time. The Kempston joystick is read only when the option is on.

## Faults

The new game has these too:

- The program looks at the first ten reds only. In a game with fifteen, the reds are over when those ten are gone.
- A colour that goes into a pocket after the last red stays away when it comes before the first colour that is still there. That is yellow at first.
- After a foul in the last shot, or a break, the end of the game counts those points again.
- The points of a break have two digits.
- A ball stops at once when the sum of its speeds is 256 to 263 after it slows.
- A ball loses its spin to the ball that touches first, also when that is not the white one.

These stop the original, and not the new game:

- The cross exactly on the white ball: a division by zero, and the program ends with an error.
- A colour that finds all eight homes taken: the program looks for ever.
