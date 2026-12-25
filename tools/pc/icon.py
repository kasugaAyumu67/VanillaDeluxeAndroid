"""pc/icon/icon.png and icon.ico from icon.svg (needs rsvg-convert and Pillow): cut to the picture, without its margin."""
import io
import pathlib
import subprocess

from PIL import Image

HERE = pathlib.Path(__file__).resolve().parents[2] / 'pc' / 'icon'


def draw(size):
    """The rounded square is 824 of the picture's 1024 across."""
    whole = round(size * 1024 / 824 / 2) * 2
    png = subprocess.run(['rsvg-convert', '-w', str(whole), str(HERE / 'icon.svg')], capture_output=True, check=True).stdout
    at = (whole - size) // 2
    return Image.open(io.BytesIO(png)).convert('RGBA').crop((at, at, at + size, at + size))


draw(512).save(HERE / 'icon.png', optimize=True)
sizes = [256, 64, 48, 32, 24, 16]
draw(256).save(HERE / 'icon.ico', sizes=[(s, s) for s in sizes], append_images=[draw(s) for s in sizes[1:]])
