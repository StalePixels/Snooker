#!/usr/bin/env python3
"""Runs the NEX on NextZXOS in MAME, with pinesy-harness.

usage: test/next/run.py [--debug] STEPS SECONDS
       test/next/run.py missing
       test/next/run.py splash

STEPS is a file of lines for drive.lua. SN_ORIGINAL is the player's file, PINESY_HARNESS
the folder of pinesy-harness, and SN_IMAGES a folder for the SD card images. The output
goes to build/test/next/NAME, where NAME is that of the file. SN_MAME can have more options
for MAME. The status is 0 when all
steps were done.
"""
import os
import subprocess
import sys

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def setting(name):
    return os.environ.get(name) or sys.exit(f'{name} is not set: see test/README.md')


def missing(build):
    """The start with no original on the card. It uses the network, so it runs at real
    speed. With WiFi the program gets the file and goes on, and the pictures show it."""
    out = os.path.join(TOP, 'build', 'test', 'next', 'missing')
    os.makedirs(out, exist_ok=True)
    scenario = os.path.join(out, 'missing.scn')
    with open(scenario, 'w') as f:
        f.write('put $SN_NEX /sn/Snooker.nex\nautostart CD "/sn"\nautostart .nexload Snooker.nex\n'
                'seconds 60\nsnap 9 10 12 14 18 24 32 40 50 59\ntimeout 100\n')
    env = dict(os.environ, SN_NEX=f'{TOP}/build/{build}/Snooker.nex', PINESY_HARNESS_RUNS=os.path.join(out, 'runs'),
               PINESY_HARNESS_IMAGES=os.path.join(setting('SN_IMAGES'), 'missing'))
    return subprocess.run([sys.executable, os.path.join(setting('PINESY_HARNESS'), 'run.py'), scenario], env=env, capture_output=True, text=True).returncode


def splash(build):
    """The splash runs to its end by itself, and then the loading screen comes."""
    out = os.path.join(TOP, 'build', 'test', 'next', 'splash')
    os.makedirs(out, exist_ok=True)
    env = dict(os.environ, SN_NEX=f'{TOP}/build/{build}/Snooker.nex', SN_TAPE=setting('SN_ORIGINAL'), SN_MAP=f'{TOP}/build/{build}/tmp/Snooker.map',
               PINESY_HARNESS_RUNS=os.path.join(out, 'runs'), PINESY_HARNESS_IMAGES=os.path.join(setting('SN_IMAGES'), 'splash'))
    return subprocess.run([sys.executable, os.path.join(setting('PINESY_HARNESS'), 'run.py'), os.path.join(TOP, 'test', 'next', 'splash.scn')], env=env).returncode


def run(steps, seconds, build='release'):
    steps = os.path.abspath(steps)
    name = os.path.splitext(os.path.basename(steps))[0]
    out = os.path.join(TOP, 'build', 'test', 'next', name)
    os.makedirs(out, exist_ok=True)
    scenario = os.path.join(out, name + '.scn')
    with open(scenario, 'w') as f:
        f.write('put $SN_NEX /sn/Snooker.nex\nput $SN_TAPE /sn/TAPE.TZX\nautostart CD "/sn"\n'
                'autostart MOVE "TAPE.TZX" TO "Snooker (Currys).tzx"\nautostart .nexload Snooker.nex\n'
                f'no-network\nmame -nothrottle {os.environ.get("SN_MAME", "")}\nseconds {seconds}\ntimeout 110\n')
    log = os.path.join(out, 'out.txt')
    open(log, 'w').close()
    env = dict(os.environ, SN_NEX=f'{TOP}/build/{build}/Snooker.nex', SN_TAPE=setting('SN_ORIGINAL'),
               SN_MAP=os.path.join(TOP, 'build', build, 'tmp', 'Snooker.map'), SN_OUT=log, SN_STEPS=steps,
               PINESY_HARNESS_PROBE=os.path.join(TOP, 'test', 'next', 'drive.lua'), PINESY_HARNESS_RUNS=os.path.join(out, 'runs'),
               PINESY_HARNESS_IMAGES=os.path.join(setting('SN_IMAGES'), name))
    r = subprocess.run([sys.executable, os.path.join(setting('PINESY_HARNESS'), 'run.py'), scenario], env=env, capture_output=True, text=True)
    with open(os.path.join(out, 'harness.txt'), 'w') as f:
        f.write(r.stdout + r.stderr)
    with open(log) as f:
        return f.read()


if __name__ == '__main__':
    args = sys.argv[1:]
    build = 'debug' if '--debug' in args else 'release'
    args = [a for a in args if a != '--debug']
    if args[0] == 'missing':
        sys.exit(missing(build))
    if args[0] == 'splash':
        sys.exit(splash(build))
    text = run(args[0], args[1], build)
    print(text, end='')
    done = 'PASS' in text.split()
    print('passed' if done else 'FAILED')
    sys.exit(not done)
