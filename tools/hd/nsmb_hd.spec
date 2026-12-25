# PyInstaller's recipe for the HD maker (nsmb_hd.py) as a program that needs no Python: tools/hd/build.sh.
import json
import os
import sys

HERE = os.path.normpath(SPECPATH)
ROOT = os.path.join(HERE, '..', '..')
PATHS = [os.path.join(HERE, '..', p) for p in ('elements', 'models', 'textures', 'characters')] + [os.path.join(ROOT, 'decomp', 'tools')]
sys.path[:0] = PATHS
import title  # noqa: E402

sprites = os.path.join(workpath, 'title_sprites.json')
os.makedirs(workpath, exist_ok=True)
json.dump(title.lists(), open(sprites, 'w'))

a = Analysis(
    [os.path.join(HERE, 'nsmb_hd.py')],
    pathex=PATHS,
    datas=[(sprites, '.'), (os.path.join(ROOT, 'decomp', 'config', 'assets.txt'), 'decomp/config')],
    hiddenimports=['make', 'make_character', 'make_pack', 'make_scenes'],
    excludes=['tkinter', '_tkinter', 'pydoc', 'doctest', 'pdb', 'IPython', 'setuptools', 'pkg_resources', 'ssl', '_ssl', 'PIL.ImageTk', 'PIL._avif',
              'PIL.ImageQt', 'PIL._webp', 'PIL._imagingcms', 'PIL._imagingft', 'PIL._imagingtk', 'numpy.f2py', 'numpy.testing', 'numpy.distutils',
              'numpy.random', '_decimal', '_multibytecodec', '_codecs_cn', '_codecs_hk', '_codecs_iso2022', '_codecs_jp', '_codecs_kr', '_codecs_tw'],
)
exe = EXE(PYZ(a.pure), a.scripts, [('X utf8_mode=1', None, 'OPTION')], exclude_binaries=True, name='nsmb-hd', console=True, upx=False)
COLLECT(exe, a.binaries, a.datas, upx=False, name='hd')
