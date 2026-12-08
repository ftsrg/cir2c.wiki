#!/usr/bin/env python3
"""Turn a compile_commands.json into one run-cir2c.sh command per TU, keeping its preprocessor flags.

usage: ccdb2cir2c.py compile_commands.json OUTDIR [--std STD] [--drop-ndebug] [-- run-cir2c.sh args...]

Keeps -I -isystem -iquote -idirafter -include -D -U and the TU's -std, expands @response files,
makes paths absolute against each entry's directory, and skips CMake's configure-time probes and
duplicate entries. --std overrides every TU's standard (the operational models need c++17).
Arguments after -- are passed to every run-cir2c.sh call. Prints a shell script on stdout.
"""
import argparse, json, os, re, shlex, sys

PATH_SEP = {'-I', '-isystem', '-iquote', '-idirafter', '-include'}
PATH_JOINED = ('-isystem', '-iquote', '-idirafter', '-I')
MACRO = ('-D', '-U')


def expand(argv, cwd, depth=0):
    out = []
    for a in argv:
        if a.startswith('@') and depth < 8:
            p = os.path.join(cwd, a[1:])
            if os.path.isfile(p):
                out += expand(shlex.split(open(p).read()), cwd, depth + 1)
                continue
        out.append(a)
    return out


def keep(argv, cwd):
    absp = lambda p: os.path.normpath(os.path.join(cwd, p))
    flags, std, i = [], None, 1
    while i < len(argv):
        a = argv[i]
        nxt = argv[i + 1] if i + 1 < len(argv) else None
        if a in PATH_SEP and nxt is not None:
            flags += [a + absp(nxt)] if a == '-I' else [a, absp(nxt)]
            i += 1
        elif a in MACRO and nxt is not None:
            flags.append(a + nxt)
            i += 1
        elif a.startswith('-std='):
            std = a[5:]
        elif a.startswith(MACRO):
            flags.append(a)
        elif a.startswith(PATH_JOINED):
            flag = next(f for f in PATH_JOINED if a.startswith(f))
            flags.append(flag + absp(a[len(flag):]))
        i += 1
    return flags, std


ap = argparse.ArgumentParser()
ap.add_argument('db')
ap.add_argument('outdir')
ap.add_argument('--std', help='standard for every TU (default: each TU\'s own -std, else c++17)')
ap.add_argument('--drop-ndebug', action='store_true', help='drop -DNDEBUG so that asserts stay')
ap.add_argument('--run-cir2c', default='./run-cir2c.sh')
argv = sys.argv[1:]
cut = argv.index('--') if '--' in argv else len(argv)
a = ap.parse_args(argv[:cut])
extra = argv[cut + 1:]
print('#!/bin/sh')
print(f'mkdir -p {shlex.quote(a.outdir)}')
seen = set()
for e in json.load(open(a.db)):
    cwd = e['directory']
    f = os.path.normpath(os.path.join(cwd, e['file']))
    if '/CMakeFiles/' in f or '/CMakeFiles/' in cwd or f in seen:
        continue
    seen.add(f)
    argv = e['arguments'] if 'arguments' in e else shlex.split(e['command'])
    flags, std = keep(expand(argv, cwd), cwd)
    if a.drop_ndebug:
        flags = [x for x in flags if x != '-DNDEBUG']
    out = os.path.join(a.outdir, re.sub(r'[^A-Za-z0-9_.]', '_', f.lstrip('/')) + '.c')
    cmd = [a.run_cir2c, '--std', a.std or std or 'c++17'] + extra
    for x in flags:
        cmd += ['--cflag', x]
    print(shlex.join(cmd + [f, out]))
