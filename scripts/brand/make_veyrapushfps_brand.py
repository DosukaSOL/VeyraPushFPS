"""VeyraPushFPS: every logo file the program, the README and the website use, made from the four brand
files in assets/brand/ (icon, mark, stacked logo, horizontal logo; near-black #0D0D0F, white, lime #A3F03A).
Change the art there and run this again; never edit the generated files by hand.

    python3 scripts/brand/make_veyrapushfps_brand.py
"""
import pathlib
from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parents[2]
B = ROOT / 'assets/brand'
INK = (13, 13, 15)
LIME = (163, 240, 58)


def load(name):
    return Image.open(B / name).convert('RGBA')


def transparent_background(im, tol=6):
    """The horizontal and stacked logos sit on #0D0D0F: make that background see-through (the gamepad's
    buttons are the same colour and become holes, which reads the same on a dark surface)."""
    px = im.load()
    out = im.copy()
    po = out.load()
    for y in range(im.height):
        for x in range(im.width):
            r, g, b, a = px[x, y]
            d = max(abs(r - INK[0]), abs(g - INK[1]), abs(b - INK[2]))
            if d <= tol:
                po[x, y] = (r, g, b, 0)
            elif d < 40:   # anti-aliased edge into the background
                po[x, y] = (r, g, b, int(a * (d - tol) / (40 - tol)))
    return out


def crop_to_content(im, pad=0):
    box = im.getbbox()
    box = (max(0, box[0] - pad), max(0, box[1] - pad), min(im.width, box[2] + pad), min(im.height, box[3] + pad))
    return im.crop(box)


def rounded(im, radius, fill=INK, pad=0):
    w, h = im.width + 2 * pad, im.height + 2 * pad
    base = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    mask = Image.new('L', (w, h), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, w - 1, h - 1), radius=radius, fill=255)
    base.paste(Image.new('RGBA', (w, h), fill + (255,)), (0, 0), mask)
    base.alpha_composite(im, (pad, pad))
    return base


icon = load('veyrapushfps-icon.png')
mark = load('veyrapushfps-mark.png')
logo = load('veyrapushfps-logo.png')

# The program: the window and taskbar icon (assets/veyra.ico, the upstream file name) and the in-app logo.
icon.save(ROOT / 'assets/veyra.ico', sizes=[(16, 16), (20, 20), (24, 24), (32, 32), (40, 40), (48, 48), (64, 64), (128, 128), (256, 256)])
icon.resize((256, 256), Image.LANCZOS).save(ROOT / 'qml/Veyra/logo.png', optimize=True)
icon.save(ROOT / 'assets/veyrapushfps-icon.png', optimize=True)
# The comparison clip's badge: the horizontal logo without its background, 216 px high.
word = crop_to_content(transparent_background(logo))
word.resize((round(word.width * 216 / word.height), 216), Image.LANCZOS).save(ROOT / 'qml/Veyra/pushfps-badge-logo.png', optimize=True)
# The README and the store: the horizontal logo on its own dark card with round corners (reads on light and dark).
banner = rounded(crop_to_content(transparent_background(logo)).resize((1400, round(1400 * word.height / word.width)), Image.LANCZOS), 36, pad=70)
banner.save(ROOT / 'assets/veyrapushfps-banner.png', optimize=True)
# The website: favicons and the touch icon.
site = ROOT / 'website/assets'
site.mkdir(parents=True, exist_ok=True)
for size, name in ((32, 'favicon-32.png'), (180, 'apple-touch-icon.png'), (512, 'icon-512.png')):
    icon.resize((size, size), Image.LANCZOS).save(site / name, optimize=True)
icon.save(site / 'favicon.ico', sizes=[(16, 16), (32, 32), (48, 48)])
mark.save(site / 'mark.png', optimize=True)
crop_to_content(transparent_background(logo)).save(site / 'logo-wordmark.png', optimize=True)
# The link preview (og:image, 1200 x 630): the finished logo of the logo animation and one line.
import sys as _sys
_sys.path.insert(0, str(ROOT / 'scripts/brand'))
import veyrapushfps_motion as motion
from PIL import ImageDraw, ImageFont
og = motion.render(motion.TIMES['hold'], (1200, 630), 'dark', background=True, away=False,
                   scale=820 / 1968, centre=(600, 270))
f = ImageFont.truetype(str(ROOT / 'website/fonts/InterTight-var.woff'), 34)
f.set_variation_by_name('Medium')
ImageDraw.Draw(og).text((600, 420), 'Frame generation, AI picture enhancement and streaming', font=f,
                        fill=(178, 178, 186, 255), anchor='ma')
og.convert('RGB').save(site / 'og-image.png', optimize=True)
print('brand files written')
