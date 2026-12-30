"""The samples, made from sums of tones that die away. 8 bits, 128 is silence.

Alone, it writes each one to build/preview/ as a WAV file."""
import math
import os
import random
import wave

RATE = 15625                    # one for each line of the video: src/sound.c


def tones(seconds, parts, noise=0, noise_dies=.002, dull=0.0, seed=1):
    """parts: (frequency, size, time to die to a third)."""
    rnd, out, low = random.Random(seed), [], 0.0
    for n in range(int(seconds * RATE)):
        t = n / RATE
        v = sum(a * math.sin(2 * math.pi * f * t) * math.exp(-t / d) for f, a, d in parts)
        low = low * dull + (1 - dull) * rnd.uniform(-1, 1)
        v += noise * low * math.exp(-t / noise_dies)
        out.append(v)
    return out


def level(d, size):
    """The largest swing becomes `size`, and the end fades to silence."""
    most = max(map(abs, d))
    n = len(d)
    return bytes(128 + round(v / most * size * min(1, (n - k) / (n * .3))) for k, v in enumerate(d))


def join(a, b, at):
    out = a + [0.0] * max(0, at + len(b) - len(a))
    for k, v in enumerate(b):
        out[at + k] += v
    return out


def samples():
    clack = tones(.055, [(2350, 1.0, .0045), (3710, .8, .003), (5230, .5, .0018), (980, .35, .006)], .5, .0008)
    thud = tones(.090, [(118, 1.0, .022), (205, .5, .012), (410, .2, .006)], .9, .006, .75, 2)
    strike = tones(.070, [(620, 1.0, .006), (1480, .6, .003), (240, .7, .012)], .8, .0015, .3, 3)
    drop = tones(.42, [(92, 1.0, .040), (170, .5, .020)], .8, .012, .8, 4)
    for at, size in ((.075, .75), (.135, .5), (.182, .34), (.222, .22), (.256, .14)):    # it knocks on the balls that are there
        drop = join(drop, [v * size for v in clack], int(at * RATE))
    out = [(f'CLACK_{n}', level(clack, s)) for n, s in enumerate((26, 60, 110))]
    out += [(f'THUD_{n}', level(thud, s)) for n, s in enumerate((30, 60, 100))]
    return out + [('STRIKE', level(strike, 100)), ('DROP', level(drop, 110))]


if __name__ == '__main__':
    folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'build', 'preview')
    os.makedirs(folder, exist_ok=True)
    for name, d in samples():
        with wave.open(os.path.join(folder, name.lower() + '.wav'), 'wb') as w:
            w.setparams((1, 1, RATE, 0, 'NONE', ''))
            w.writeframes(b'\x80' * 2000 + d + b'\x80' * 6000)
