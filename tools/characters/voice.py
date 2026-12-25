"""A character's own sounds in place of Mario's voice.

The program puts them in as they are played (pc/melonDS/src/SPU.h: SoundSwaps), by what the game's samples are: a hash of their first
bytes, and how long they are. So this knows which sample of the game's sound archive is which sound; the samples stay in the game."""
import os
import struct
import wave

import numpy as np

RATE = 32728                                            # of what comes out of the DS
# (the sample archive, the sample): when Mario says it.
JUMP = 67, 24                                           # (not his voice: Mini Mario's jump, which the program has the game play for a character with a jump)
SLOTS = {
    'jump': (JUMP,),
    'triple_jump': ((68, 4),),
    'spin_jump': ((68, 3),),
    'throw': ((42, 0), (42, 1), (68, 2)),               # (and jumps off a wall: with a jump of its own that is heard then as well)
    'cannon': ((41, 0),),
    'climb': ((41, 1), (41, 2), (41, 4)),
    'balance': ((41, 3),),
    'skid': ((67, 15),),                                # (not his voice either)
    'mega': ((68, 0),),
    'win': ((68, 1),),
    'burn': ((54, 4),),
    'eaten': ((55, 8), (59, 6)),
    'kiss': ((79, 7),),
    'opening': ((74, 17), (74, 18), (74, 19), (74, 25), (74, 26), (74, 28)),
}
SOUNDS_OF_HIS_OWN = 'jump', 'skid'                      # with nothing for them the game's stay
# How long it is until the same one is heard again (ms), where the game starts it over and over.
HOLD = {'cannon': 2600, 'skid': 560, 'jump': 60}
# The game plays Mini Mario's jump a little louder than the others.
LOUDER = {'jump': .8}
SILENCE = -1
# Of the chip's ADPCM.
STEPS = [7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209,
         230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024,
         3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086,
         29794, 32767]


class Archive:
    """The game's sounds: the SDAT that has the most sample archives."""
    def __init__(self, rom):
        self.d, at, found = open(rom, 'rb').read() if isinstance(rom, str) else rom, 0, []
        while (at := self.d.find(b'SDAT\xff\xfe\0\x01', at)) >= 0:
            info, = struct.unpack_from('<I', self.d, at + 24)
            if at + info + 64 < len(self.d) and self.d[at + info:at + info + 4] == b'INFO':
                waves, = struct.unpack_from('<I', self.d, at + info + 8 + 12)
                found.append((struct.unpack_from('<I', self.d, at + info + waves)[0], at))
            at += 8
        if not found:
            raise ValueError('the game has no sounds')
        self.at = max(found)[1]

    def sample(self, archive, number):
        """Its kind (0: 8 bits, 1: 16 bits, 2: ADPCM), its rate, and its data as the sound chip gets it."""
        d, at = self.d, self.at
        u32 = lambda o: struct.unpack_from('<I', d, o)[0]
        info, fat = at + u32(at + 24), at + u32(at + 32)
        entry = info + u32(info + u32(info + 8 + 12) + 4 + 4 * archive)
        file = at + u32(fat + 12 + 16 * struct.unpack_from('<H', d, entry)[0])
        if d[file:file + 4] != b'SWAR':
            raise ValueError('the game has other sounds than expected')
        p = file + u32(file + 0x3C + 4 * number)
        kind, _, rate, _, start, length = struct.unpack_from('<BBHHHI', d, p)
        return kind, rate, d[p + 12:p + 12 + (start + length) * 4]


def key(data):
    """(pc/melonDS/src/SPU.cpp has the same)"""
    h = 0xCBF29CE484222325
    for b in data[:min(len(data), 256)] + struct.pack('<I', len(data)):
        h = (h ^ b) * 0x100000001B3 & 0xFFFFFFFFFFFFFFFF
    return h


def decode(kind, data):
    """As numbers from -1 to 1."""
    if kind == 0:
        return np.frombuffer(data, 'i1') / 128
    if kind == 1:
        return np.frombuffer(data, '<i2') / 32768
    value, index = struct.unpack_from('<hH', data)
    index = min(index & 127, 88)
    out = np.zeros((len(data) - 4) * 2)
    for i, b in enumerate(data[4:]):
        for k, n in enumerate((b & 15, b >> 4)):
            s = STEPS[index]
            d = (s >> 3) + (s >> 2 if n & 1 else 0) + (s >> 1 if n & 2 else 0) + (s if n & 4 else 0)
            value = max(value - d, -32767) if n & 8 else min(value + d, 32767)
            index = min(max(index + (-1, -1, -1, -1, 2, 4, 6, 8)[n & 7], 0), 88)
            out[2 * i + k] = value
    return out / 32768


def loudness(a, rate):
    """Of its loudest tenth of a second."""
    n = max(int(rate / 10), 1)
    a = np.concatenate([np.asarray(a, float), np.zeros(n)])
    s = np.concatenate([[0], np.cumsum(a * a)])
    return float(np.sqrt((s[n:] - s[:-n]).max() / n))


def resample(a, rate, to=RATE):
    """All that it has below the lower one's limit, and nothing new above."""
    n = len(a) + 2048
    f = np.fft.rfft(np.concatenate([a, np.zeros(2048)]))
    m = int(round(n * to / rate))
    f = f[:m // 2 + 1] if m < n else np.concatenate([f, np.zeros(m // 2 + 1 - len(f))])
    return np.fft.irfft(f, m)[:int(len(a) * to / rate)] * m / n


def read(path):
    """A .wav file: its sound, one channel, -1 to 1, and its rate."""
    try:
        with wave.open(path, 'rb') as w:
            channels, wide, rate, n, _, _ = w.getparams()
            d = w.readframes(n)
    except (wave.Error, EOFError) as e:
        raise ValueError('%s is not a .wav file with whole numbers (PCM)' % os.path.basename(path)) from e
    if wide == 1:
        a = np.frombuffer(d, 'u1') / 128 - 1
    elif wide == 3:
        b = np.frombuffer(d, 'u1').reshape(-1, 3).astype(int)
        a = ((b[:, 0] | b[:, 1] << 8 | b[:, 2] << 16) ^ 0x800000) / 0x800000 - 1
    else:
        a = np.frombuffer(d, '<i%d' % wide) / (1 << wide * 8 - 1)
    return a[:len(a) // channels * channels].reshape(-1, channels).mean(1), rate


def beside(path):
    """Those that are beside a model NAME.glb: NAME_jump.wav and so on."""
    name = os.path.splitext(path)[0]
    return {slot: read('%s_%s.wav' % (name, slot)) for slot in SLOTS if os.path.exists('%s_%s.wav' % (name, slot))}


def pack(rom, sounds):
    """For the character's file: sounds: {a slot's name: (sound, rate)}; of what is not there nothing is heard. Each is as loud as what it takes
    the place of. b'' with none at all: Mario's voice stays."""
    if not sounds:
        return b''
    archive, whole, swaps = Archive(rom), [], []
    for slot, samples in SLOTS.items():
        if slot not in sounds and slot in SOUNDS_OF_HIS_OWN:
            continue
        for sample in samples:
            kind, rate, data = archive.sample(*sample)
            number = SILENCE
            if slot in sounds:
                a, own = sounds[slot]
                a = resample(np.asarray(a, float), own)
                a = a * loudness(decode(kind, data), rate) * LOUDER.get(slot, 1) / max(loudness(a, RATE), 1e-6)
                a = a * min(1, .98 / max(np.abs(a).max(), 1e-6))
                fade = min(len(a) // 4, RATE // 100)
                a[len(a) - fade:] *= np.linspace(1, 0, fade)
                a = np.round(a * 32767).astype('<i2').tobytes()
                if a not in whole:
                    whole.append(a)
                number = whole.index(a)
            swaps.append(struct.pack('<QiI', key(data), number, HOLD.get(slot, 0)))
    out = struct.pack('<III', len(whole), len(swaps), 'jump' in sounds) + b''.join(swaps)
    return out + b''.join(struct.pack('<II', RATE, len(a) // 2) + a for a in whole)
