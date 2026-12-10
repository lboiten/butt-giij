# GIIJ: tekent het eigen app-icoon van BUTT (Geloof in IJsselstein).
# Donker vlak (#212121) met een oranje microfoon (#FFA000) waarvan de standaard een
# kruis vormt, en aan beide kanten twee witte golven: "de dienst gaat de lucht in".
# Gebruik: python3 make_icon.py <uitvoermap>   (vereist Pillow)
import sys
from PIL import Image, ImageDraw

S = 1024
SS = 4  # oversampling voor gladde randen
BG = (0x21, 0x21, 0x21, 255)
ORANGE = (0xFF, 0xA0, 0x00, 255)
WHITE = (0xF7, 0xF7, 0xF7, 255)


def draw(size):
    n = S * SS
    img = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    u = n / 1024.0

    def R(*v):
        return [round(x * u) for x in v]

    # Vlak met ronde hoeken (macOS-maat: 824 binnen 1024)
    d.rounded_rectangle(R(100, 100, 924, 924), radius=round(185 * u), fill=BG)

    # Microfoonkop
    d.rounded_rectangle(R(437, 230, 587, 520), radius=round(75 * u), fill=ORANGE)
    # Beugel rond de kop
    d.arc(R(382, 330, 642, 590), start=0, end=180, fill=ORANGE, width=round(30 * u))
    d.line(R(397, 455, 397, 462), fill=ORANGE, width=round(30 * u))
    d.line(R(627, 455, 627, 462), fill=ORANGE, width=round(30 * u))
    # Standaard als kruis
    d.rectangle(R(497, 588, 527, 790), fill=ORANGE)
    d.rectangle(R(437, 650, 587, 680), fill=ORANGE)
    # Voet
    d.rounded_rectangle(R(422, 776, 602, 806), radius=round(15 * u), fill=ORANGE)

    # Golven links en rechts, met ronde uiteinden
    import math
    w = 30
    cy = 360
    for r, span in ((160, 28), (235, 32)):
        box = R(512 - r, cy - r, 512 + r, cy + r)
        for mid in (180, 0):
            a0, a1 = mid - span, mid + span
            d.arc(box, start=a0, end=a1, fill=WHITE, width=round(w * u))
            for a in (a0, a1):
                rc = r - w / 2
                x = 512 + rc * math.cos(math.radians(a))
                y = cy + rc * math.sin(math.radians(a))
                d.ellipse(R(x - w / 2, y - w / 2, x + w / 2, y + w / 2), fill=WHITE)

    return img.resize((size, size), Image.LANCZOS)


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    big = draw(1024)
    big.save(f"{out}/giij_1024.png")
    sizes = [16, 32, 64, 128, 256, 512]
    iconset = f"{out}/giij.iconset"
    import os
    os.makedirs(iconset, exist_ok=True)
    for s in sizes:
        draw(s).save(f"{iconset}/icon_{s}x{s}.png")
        draw(s * 2).save(f"{iconset}/icon_{s}x{s}@2x.png")
    big.save(f"{out}/giij.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])


if __name__ == "__main__":
    main()
