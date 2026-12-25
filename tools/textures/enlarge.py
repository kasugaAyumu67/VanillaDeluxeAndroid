"""Step 2: the sheets of step 1 enlarged by an AI upscaler, 16 times the colors (two passes of 4) and 4 times the alpha.

    python tools/textures/enlarge.py WORK

Upscayl (https://upscayl.org) has to be installed; UPSCAYL can say where its "resources" folder is. The first pass is two
models' mixed: one with clean edges, one that keeps soft patterns. A sheet already done is not done again.
"""
import os
import shutil
import subprocess
import sys
import time

U = os.environ.get('UPSCAYL', 'C:/Program Files/Upscayl/resources')


def run(src, dst, model):
    os.makedirs(dst, exist_ok=True)
    todo = src + '_todo'
    shutil.rmtree(todo, ignore_errors=True)
    os.makedirs(todo)
    names = [n for n in sorted(os.listdir(src)) if n.endswith('.png') and not os.path.exists(dst + '/' + n)]
    for n in names:
        os.link(src + '/' + n, todo + '/' + n)
    t = time.time()
    if names:
        subprocess.run([U + '/bin/upscayl-bin.exe', '-i', todo, '-o', dst, '-m', U + '/models', '-n', model, '-s', '4', '-f', 'png',
                        '-j', '4:2:8'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    shutil.rmtree(todo)
    missing = [n for n in names if not os.path.exists(dst + '/' + n)]
    print('%s: %d sheets in %.0f s%s' % (dst, len(names), time.time() - t, ', %d FAILED' % len(missing) if missing else ''), flush=True)


def mix(one, two, dst):
    from PIL import Image
    os.makedirs(dst, exist_ok=True)
    for n in os.listdir(one):
        if not os.path.exists(dst + '/' + n):
            Image.blend(Image.open(one + '/' + n).convert('RGB'), Image.open(two + '/' + n).convert('RGB'), 0.5).save(dst + '/' + n, compress_level=1)


if __name__ == '__main__':
    work = sys.argv[1]
    run(work + '/alpha', work + '/alpha4', 'upscayl-lite-4x')
    run(work + '/rgb', work + '/rgb4a', 'upscayl-lite-4x')
    run(work + '/rgb', work + '/rgb4b', 'high-fidelity-4x')
    mix(work + '/rgb4a', work + '/rgb4b', work + '/rgb4')
    run(work + '/rgb4', work + '/rgb16', 'upscayl-lite-4x')
