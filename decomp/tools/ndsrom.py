#!/usr/bin/env python3
"""Reads the ARM9 code of a Nintendo DS ROM: the main program, its autoload blocks
(the code and data the program copies to ITCM and DTCM at startup) and its overlays,
all decompressed, as they are in the console's memory.

As a script: ndsrom.py <rom> prints what the ROM holds (nothing is written).
"""
import hashlib
import struct
import sys

NITROCODE = 0xDEC00621


def blz_decompress(data):
    """Undoes Nintendo's "backwards LZ" compression (the DS SDK's compstatic, ndstool's
    BLZ): the compressed bytes are read from the end towards the start, and the last 8
    bytes say how much of the data is compressed and how much bigger the result is."""
    if len(data) < 8:
        return bytes(data)
    bounds, extra = struct.unpack_from('<II', data, len(data) - 8)
    if extra == 0:
        return bytes(data)
    header_len = bounds >> 24
    packed_len = bounds & 0xFFFFFF
    out = bytearray(data) + bytearray(extra)
    src = len(data) - header_len          # compressed stream, read backwards
    dst = len(data) + extra               # output, written backwards
    stop = len(data) - packed_len         # everything before this is stored as is
    while src > stop:
        src -= 1
        flags = data[src]
        for _ in range(8):
            if src <= stop:
                break
            if flags & 0x80:
                src -= 2
                info = data[src] | (data[src + 1] << 8)
                length = (info >> 12) + 3
                disp = (info & 0xFFF) + 3
                for _ in range(length):
                    dst -= 1
                    out[dst] = out[dst + disp]
            else:
                src -= 1
                dst -= 1
                out[dst] = data[src]
            flags = (flags << 1) & 0xFF
    return bytes(out)


class Overlay:
    def __init__(self, ovy_id, ram, size, bss, sinit_start, sinit_end, file_id, flags, image):
        self.id = ovy_id
        self.ram = ram
        self.size = size
        self.bss = bss
        self.sinit = (sinit_start, sinit_end)
        self.file_id = file_id
        self.flags = flags
        self.image = image


class Autoload:
    def __init__(self, ram, image, bss):
        self.ram = ram
        self.image = image
        self.bss = bss


class Rom:
    """The parts of a DS ROM the recompiler needs."""

    def __init__(self, path):
        rom = open(path, 'rb').read()
        self.sha1 = hashlib.sha1(rom).hexdigest()
        self.title = rom[0:12].rstrip(b'\0').decode('ascii', 'replace')
        self.code = rom[12:16].decode('ascii', 'replace')
        self.version = rom[0x1E]
        (arm9_off, self.arm9_entry, self.arm9_ram, arm9_size,
         arm7_off, self.arm7_entry, self.arm7_ram, arm7_size) = struct.unpack_from('<8I', rom, 0x20)
        fat_off, fat_size = struct.unpack_from('<II', rom, 0x48)
        ovt_off, ovt_size = struct.unpack_from('<II', rom, 0x50)
        self.autoload_hook = struct.unpack_from('<I', rom, 0x70)[0]

        main = bytearray(rom[arm9_off:arm9_off + arm9_size])
        footer = rom[arm9_off + arm9_size:arm9_off + arm9_size + 12]
        params_off = None
        if len(footer) == 12 and struct.unpack_from('<I', footer, 0)[0] == NITROCODE:
            params_off = struct.unpack_from('<I', footer, 4)[0]
        if params_off is None or params_off + 0x24 > len(main):
            raise SystemExit('This ROM has no SDK module parameters after its ARM9 program.')
        # The module parameters: autoload list (start, end), where the autoload data
        # starts, the static BSS, and where the compressed part of the program ends
        # (0 when it is not compressed). The program clears that last one after it
        # decompresses itself, so the image in memory has 0 there.
        (self.autoload_list, self.autoload_list_end, self.autoload_start,
         self.bss_start, self.bss_end, compressed_end) = struct.unpack_from('<6I', main, params_off)
        self.sdk_version = struct.unpack_from('<I', main, params_off + 0x18)[0]
        if compressed_end:
            end = compressed_end - self.arm9_ram
            main = bytearray(blz_decompress(bytes(main[:end])) + bytes(main[end:]))
            struct.pack_into('<I', main, params_off + 0x14, 0)
        self.compressed = bool(compressed_end)
        self.params_off = params_off
        self.main = bytes(main)

        # Autoload blocks: (address, size, bss size) each, their data stored back to back
        # from autoload_start; the main program in memory ends where they start.
        self.autoloads = []
        lst = self.autoload_list - self.arm9_ram
        data = self.autoload_start - self.arm9_ram
        while lst < self.autoload_list_end - self.arm9_ram:
            addr, size, bss = struct.unpack_from('<3I', self.main, lst)
            self.autoloads.append(Autoload(addr, self.main[data:data + size], bss))
            data += size
            lst += 12
        self.static_end = self.autoload_start   # end of the main program's own code and data

        self.overlays = []
        for i in range(ovt_size // 32):
            ovy_id, ram, size, bss, s0, s1, file_id, flags = struct.unpack_from('<8I', rom, ovt_off + i * 32)
            start, end = struct.unpack_from('<II', rom, fat_off + file_id * 8)
            image = rom[start:end]
            if flags & (1 << 24):
                image = blz_decompress(image[:flags & 0xFFFFFF])
            self.overlays.append(Overlay(ovy_id, ram, size, bss, s0, s1, file_id, flags, bytes(image)))


def main():
    rom = Rom(sys.argv[1])
    print(f'{rom.title} ({rom.code}, revision {rom.version}), sha1 {rom.sha1}')
    print(f'ARM9: entry {rom.arm9_entry:08X}, loaded at {rom.arm9_ram:08X}, {len(rom.main):#x} bytes '
          f'({"compressed" if rom.compressed else "not compressed"}), SDK {rom.sdk_version:08X}')
    print(f'  static program {rom.arm9_ram:08X}-{rom.static_end:08X}, bss {rom.bss_start:08X}-{rom.bss_end:08X}, '
          f'autoload hook {rom.autoload_hook:08X}')
    for a in rom.autoloads:
        print(f'  autoload {a.ram:08X}: {len(a.image):#x} bytes, bss {a.bss:#x}')
    print(f'{len(rom.overlays)} overlays')
    for o in rom.overlays:
        print(f'  ov{o.id:03d} {o.ram:08X}-{o.ram + len(o.image):08X} bss {o.bss:#7x} '
              f'sinit {o.sinit[0]:08X}-{o.sinit[1]:08X}')


if __name__ == '__main__':
    main()
