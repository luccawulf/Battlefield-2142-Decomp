"""OpenBF2142's app icon: an original drawing, no EA artwork.

"2142" in cream over a cold blue-grey dusk, with a thin amber horizon and the
outline of a far ridge. Writes the iPhone/iPad icon PNGs into ios/icons.
Usage: python ios/make_icons.py <font.ttf> [<icons folder>]   (needs Pillow)
"""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

S = 4  # drawn at 4x and reduced, for smooth edges
N = 1024 * S


def p(x, y):
    return (x * S, y * S)


def icon(font_path):
    image = Image.new('RGB', (N, N))
    draw = ImageDraw.Draw(image)
    top, low = (18, 26, 38), (62, 78, 92)
    for y in range(N):
        t = min(1, y / (700 * S)) ** 1.4
        draw.line([(0, y), (N, y)], fill=tuple(round(a + (b - a) * t) for a, b in zip(top, low)))
    # A glow at the horizon and the ridge in front of it.
    glow = Image.new('L', (N, N), 0)
    ImageDraw.Draw(glow).ellipse([p(150, 620), p(874, 820)], fill=170)
    image.paste((214, 132, 58), (0, 0), glow.filter(ImageFilter.GaussianBlur(60 * S)))
    ridge = [p(0, 760), p(140, 715), p(260, 735), p(380, 690), p(470, 705), p(600, 660), p(720, 700), p(840, 680),
             p(1024, 720), p(1024, 1024), p(0, 1024)]
    draw.polygon(ridge, fill=(12, 16, 22))
    draw.line([p(120, 640), p(904, 640)], fill=(232, 150, 64), width=6 * S)
    font = ImageFont.truetype(font_path, 300 * S)
    text = '2142'
    box = draw.textbbox((0, 0), text, font=font)
    x = (N - (box[2] - box[0])) / 2 - box[0]
    y = 300 * S - (box[3] - box[1]) / 2 - box[1]
    draw.text((x, y + 8 * S), text, font=font, fill=(6, 8, 12))
    draw.text((x, y), text, font=font, fill=(238, 228, 204))
    return image.resize((1024, 1024), Image.LANCZOS)


def main():
    font = sys.argv[1]
    out = Path(sys.argv[2] if len(sys.argv) > 2 else Path(__file__).parent / 'icons')
    out.mkdir(parents=True, exist_ok=True)
    big = icon(font)
    for name, size in [('AppIcon60x60@2x.png', 120), ('AppIcon60x60@3x.png', 180), ('AppIcon76x76@2x~ipad.png', 152),
                       ('AppIcon83.5x83.5@2x~ipad.png', 167), ('AppIcon1024.png', 1024)]:
        big.resize((size, size), Image.LANCZOS).save(out / name)


if __name__ == '__main__':
    main()
