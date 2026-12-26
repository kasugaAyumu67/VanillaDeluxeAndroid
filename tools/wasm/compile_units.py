#!/usr/bin/env python3
"""compile_units.py -- compiles the game's units to wasm32 objects with the PC build's volatile and arithmetic rewrites.

    compile_units.py OUT_DIR [JOBS]

Same units as tools/wasm/build_decomp.sh's list (decomp/src and pc/game, minus tools/wasm/replaced.txt, minus Context.S).
Each unit goes: clang -S -emit-llvm (wasm32) -> IR -> tools/pc/build.py's replace_volatile and replace_arithmetic
(the same rewrites the PC build makes: every volatile access of the game becomes a PC_read/PC_write call, and shifts and
divisions get the ARM's answers) -> clang -c. Hardware.cpp is left alone, as in the PC build.
"""
import concurrent.futures
import importlib.util
import os
import subprocess
import sys

CLANG = os.environ.get('CLANG', 'clang-18')
FLAGS = ['--target=wasm32-unknown-unknown', '-DNSMB_PC', '-O2', '-std=gnu++98', '-ffreestanding', '-fno-builtin',
         '-fno-exceptions', '-fno-rtti', '-fsigned-char', '-fshort-wchar', '-fno-strict-aliasing', '-ffunction-sections',
         '-fdata-sections', '-fwrapv', '-fno-delete-null-pointer-checks', '-fno-threadsafe-statics', '-fno-use-cxa-atexit',
         '-fno-stack-protector', '-fno-asynchronous-unwind-tables', '-fno-vectorize', '-fno-slp-vectorize', '-w',
         '-include', 'tools/wasm/shim.h', '-Idecomp/include', '-Ipc/game']

spec = importlib.util.spec_from_file_location('pcbuild', 'tools/pc/build.py')
pcbuild = importlib.util.module_from_spec(spec)
spec.loader.exec_module(pcbuild)


def units():
    replaced = {line.strip() for line in open('tools/wasm/replaced.txt', encoding='utf-8') if line.strip()}
    found = []
    for root in ('decomp/src', 'pc/game'):
        for dirpath, _, files in os.walk(root):
            for name in files:
                if name.endswith('.cpp'):
                    found.append(os.path.join(dirpath, name).replace(os.sep, '/'))
    return sorted(p for p in found if p not in replaced)


def compile_one(args):
    src, out_dir = args
    name = src.replace('/', '_')[:-4]
    ir = os.path.join(out_dir, 'ir', name + '.ll')
    obj = os.path.join(out_dir, 'obj', name + '.o')
    try:
        subprocess.run([CLANG, *FLAGS, '-S', '-emit-llvm', src, '-o', ir], check=True, capture_output=True, text=True)
        text = open(ir, encoding='utf-8').read()
        if os.path.basename(src) != 'Hardware.cpp':
            text = pcbuild.replace_arithmetic(pcbuild.replace_volatile(text, src))
        open(ir, 'w', encoding='utf-8', newline='\n').write(text)
        subprocess.run([CLANG, *FLAGS, '-c', '-x', 'ir', ir, '-o', obj], check=True, capture_output=True, text=True)
        return src, None
    except subprocess.CalledProcessError as e:
        err = (e.stderr or '').splitlines()
        return src, next((l for l in err if 'error' in l), 'failed')[:160]


def main():
    out_dir = sys.argv[1]
    jobs = int(sys.argv[2]) if len(sys.argv) > 2 else os.cpu_count()
    os.makedirs(os.path.join(out_dir, 'ir'), exist_ok=True)
    os.makedirs(os.path.join(out_dir, 'obj'), exist_ok=True)
    srcs = units()
    ok = 0
    with concurrent.futures.ProcessPoolExecutor(jobs) as pool:
        for src, err in pool.map(compile_one, [(s, out_dir) for s in srcs]):
            if err is None:
                ok += 1
                print('OK', src)
            else:
                print('FAIL', src, '::', err)
    print(f'units: {ok} ok, {len(srcs) - ok} failed')


if __name__ == '__main__':
    main()
