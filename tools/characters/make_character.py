#!/usr/bin/env python3
"""Makes a character for the PC build out of the player's own files:
make_character.py NSMB.nds SOURCE OUT
SOURCE: a .glb model with bones (gltf.py): beside NAME.glb, NAME_fire.glb is how it looks with the Fire Flower, NAME_star.glb while invincible,
NAME_shell.glb with the blue shell; NAME_jump.wav and so on are its sounds (voice.py: SLOTS). Or the first track of a Sonic R disc (Sega
Saturn; .bin, .iso or .cue): Sonic, and Super Sonic with the
Fire Flower, with that game's sounds. OUT: a .nsmbcharacter file, or the folder it goes into by the character's name."""
import os
import struct
import sys

sys.path[:0] = [os.path.dirname(os.path.abspath(__file__))]
import figure  # noqa: E402
import flag  # noqa: E402
import gltf  # noqa: E402
import sonicr  # noqa: E402
import voice  # noqa: E402
import make_pack  # noqa: E402 (figure.py says where it is)
import nsbmd  # noqa: E402

LOOKS = {figure.FIRE: '_fire', figure.SHELL: '_shell', figure.STAR: '_star'}
KIND = '.nsmbcharacter'


def append(path, parts):
    """What the program needs beside the models, after them: at the file's end a table, u32 kind, u32 size and u64 offset of each, their
    number (u32) and NSMBCHAR (pc/frontend/character.cpp)."""
    with open(path, 'ab') as f:
        table = b''
        for kind, d in parts:
            if d:
                table += struct.pack('<4sIQ', kind, len(d), f.tell())
                f.write(d)
        f.write(table + struct.pack('<I', len(table) // 16) + b'NSMBCHAR')


def make(rom, source, out, ending=''):
    """The character's name. ending: after the file's name."""
    name, kind = os.path.splitext(source)
    if kind.lower() in ('.glb', '.vrm'):
        looks = {figure.NORMAL: gltf.read(source)}
        looks.update({v: gltf.read(name + after + kind) for v, after in LOOKS.items() if os.path.exists(name + after + kind)})
        sounds, name = voice.beside(source), os.path.basename(name)
    else:
        game, name = sonicr.Game(source), 'Sonic'
        looks = {figure.NORMAL: sonicr.make(game, 'Sonic'), figure.FIRE: sonicr.make(game, 'Super Sonic')}
        sounds = game.sounds()
    path = (out if out.endswith(KIND) else os.path.join(out, name + KIND)) + ending
    files, pack, color = dict(nsbmd.files(rom)), make_pack.Pack(), flag.color(looks[figure.NORMAL])
    flag.add(pack, files, figure.add(pack, files, looks), color)
    pack.finish(path)
    append(path, [(b'COLR', struct.pack('<3f', *color)), (b'SNDS', voice.pack(rom, sounds))])
    return name


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    make(*sys.argv[1:])
