# GIIJ: tekent het eigen app-icoon van BUTT (Geloof in IJsselstein), in 3D.
# Donker vlak (#212121) met een oranje microfoon (#FFA000) waarvan de standaard een
# kruis vormt, en aan beide kanten twee witte golven: "de dienst gaat de lucht in".
# De diepte komt uit een hoogtekaart per vorm (vervaagd masker): daaruit volgen licht
# van linksboven, schaduw rechtsonder en een glans, zoals bij een gegoten knop.
# Gebruik: python3 make_icon.py <uitvoermap>   (vereist Pillow en numpy)
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw

N = 2048            # werkresolutie; aan het eind verkleind
U = N / 1024.0      # ontwerp in eenheden van 1024

ORANGE = np.array([0xFF, 0xA0, 0x00], dtype=np.float32) / 255
WHITE = np.array([0xF4, 0xF4, 0xF4], dtype=np.float32) / 255
BG_TOP = np.array([0x3A, 0x3A, 0x3A], dtype=np.float32) / 255
BG_BOTTOM = np.array([0x14, 0x14, 0x14], dtype=np.float32) / 255

LIGHT = np.array([-0.45, -0.65, 0.62], dtype=np.float32)
LIGHT /= np.linalg.norm(LIGHT)
HALF = LIGHT + np.array([0, 0, 1], dtype=np.float32)
HALF /= np.linalg.norm(HALF)


def R(*v):
    return [round(x * U) for x in v]


def new_mask():
    m = Image.new("L", (N, N), 0)
    return m, ImageDraw.Draw(m)


def to_np(img):
    return np.asarray(img, dtype=np.float32) / 255


def _box(arr, r, axis):
    # gemiddelde over een venster van 2r+1 langs één as (met kommagetallen, geen korrels)
    pad = [(0, 0), (0, 0)]
    pad[axis] = (r + 1, r)
    c = np.cumsum(np.pad(arr, pad, mode="edge"), axis=axis, dtype=np.float64)
    n = arr.shape[axis]
    hi = np.take(c, np.arange(2 * r + 1, 2 * r + 1 + n), axis=axis)
    lo = np.take(c, np.arange(0, n), axis=axis)
    return ((hi - lo) / (2 * r + 1)).astype(np.float32)


def blur(arr, radius):
    """Gaussische vervaging benaderd met drie keer een vakfilter."""
    r = max(1, round(radius * U / 1.7))
    for _ in range(3):
        arr = _box(_box(arr, r, 0), r, 1)
    return arr


def shift(arr, dx, dy):
    out = np.zeros_like(arr)
    dx, dy = round(dx * U), round(dy * U)
    h, w = arr.shape
    out[max(dy, 0):h + min(dy, 0), max(dx, 0):w + min(dx, 0)] = \
        arr[max(-dy, 0):h - max(dy, 0), max(-dx, 0):w - max(dx, 0)]
    return out


def background_mask():
    m, d = new_mask()
    d.rounded_rectangle(R(100, 100, 924, 924), radius=round(185 * U), fill=255)
    return to_np(m)


def head_mask():
    m, d = new_mask()
    d.rounded_rectangle(R(437, 230, 587, 520), radius=round(75 * U), fill=255)
    return to_np(m)


def stand_mask():
    m, d = new_mask()
    d.arc(R(382, 330, 642, 590), start=0, end=180, fill=255, width=round(30 * U))  # beugel
    d.rounded_rectangle(R(382, 440, 412, 470), radius=round(15 * U), fill=255)
    d.rounded_rectangle(R(612, 440, 642, 470), radius=round(15 * U), fill=255)
    d.rectangle(R(497, 588, 527, 790), fill=255)                        # standaard
    d.rounded_rectangle(R(437, 650, 587, 680), radius=round(6 * U), fill=255)  # kruisbalk
    d.rounded_rectangle(R(422, 776, 602, 806), radius=round(15 * U), fill=255)  # voet
    return to_np(m)


def waves_mask():
    m, d = new_mask()
    w = 30
    cy = 360
    for r, span in ((160, 28), (235, 32)):
        box = R(512 - r, cy - r, 512 + r, cy + r)
        for mid in (180, 0):
            a0, a1 = mid - span, mid + span
            d.arc(box, start=a0, end=a1, fill=255, width=round(w * U))
            for a in (a0, a1):
                rc = r - w / 2
                x = 512 + rc * math.cos(math.radians(a))
                y = cy + rc * math.sin(math.radians(a))
                d.ellipse(R(x - w / 2, y - w / 2, x + w / 2, y + w / 2), fill=255)
    return to_np(m)


def shade(mask, base, bevel, depth, gloss, shininess=40):
    """Kleur van een vorm met reliëf: licht, schaduw en glans uit een hoogtekaart."""
    height = blur(mask, bevel) * mask
    gy, gx = np.gradient(height)
    k = depth * N / 1024
    nx, ny, nz = -gx * k, -gy * k, np.ones_like(gx)
    norm = np.sqrt(nx * nx + ny * ny + nz * nz)
    nx, ny, nz = nx / norm, ny / norm, nz / norm
    diffuse = np.clip(nx * LIGHT[0] + ny * LIGHT[1] + nz * LIGHT[2], 0, 1)
    spec = np.clip(nx * HALF[0] + ny * HALF[1] + nz * HALF[2], 0, 1) ** shininess
    # licht verloop van boven naar onder over de hele vorm
    ys = np.linspace(1.08, 0.88, N, dtype=np.float32)[:, None]
    # een vlak stuk krijgt precies de basiskleur; schuine randen worden lichter of donkerder
    light = np.maximum(1.0 + 1.25 * (diffuse - LIGHT[2]), 0.5) * ys
    rgb = base[None, None, :] * light[..., None] + gloss * spec[..., None]
    return np.clip(rgb, 0, 1)


def over(dst_rgb, dst_a, src_rgb, src_a):
    a = src_a[..., None]
    out_a = src_a + dst_a * (1 - src_a)
    safe = np.where(out_a > 0, out_a, 1)[..., None]
    out_rgb = (src_rgb * a + dst_rgb * dst_a[..., None] * (1 - a)) / safe
    return out_rgb, out_a


def draw(size):
    bg = background_mask()
    head = head_mask()
    stand = stand_mask()
    orange = np.clip(head + stand, 0, 1)
    waves = waves_mask()
    fg = np.clip(orange + waves, 0, 1)

    rgb = np.zeros((N, N, 3), dtype=np.float32)
    alpha = np.zeros((N, N), dtype=np.float32)

    # 1. schaduw van het hele icoon op de ondergrond
    drop = blur(shift(bg, 0, 16), 22) * 0.45
    rgb, alpha = over(rgb, alpha, np.zeros_like(rgb), drop)

    # 2. donker vlak: verloop van boven naar onder, met een zachte bolling en rand
    t = np.linspace(0, 1, N, dtype=np.float32)[:, None, None]
    bg_rgb = BG_TOP * (1 - t) + BG_BOTTOM * t
    bg_rgb = np.broadcast_to(bg_rgb, (N, N, 3)).copy()
    bevel = shade(bg, np.ones(3, dtype=np.float32), 26, 55, 0.0)
    bg_rgb = np.clip(bg_rgb * (0.55 + 0.6 * bevel), 0, 1)
    # dunne lichte rand boven
    rim = np.clip(bg - shift(bg, 0, 3), 0, 1) * 0.15
    bg_rgb = bg_rgb * (1 - rim[..., None]) + rim[..., None]
    rgb, alpha = over(rgb, alpha, bg_rgb, bg)

    # 3. schaduw van microfoon en golven op het vlak
    cast = blur(shift(fg, 10, 20), 14) * 0.7 * bg
    rgb, alpha = over(rgb, alpha, np.zeros_like(rgb), cast)

    # 4. golven en microfoon met reliëf
    rgb, alpha = over(rgb, alpha, shade(waves, WHITE, 9, 140, 0.55), waves)
    rgb, alpha = over(rgb, alpha, shade(stand, ORANGE, 9, 140, 0.65), stand)
    # de kop is bol: een veel bredere afronding dan de dunne delen
    rgb, alpha = over(rgb, alpha, shade(head, ORANGE, 48, 190, 0.75, 30), head)

    # 5. glans op de kop van de microfoon (zoals een glanzende bol)
    m, d = new_mask()
    d.rounded_rectangle(R(462, 255, 492, 420), radius=round(15 * U), fill=255)
    streak = blur(to_np(m), 6) * 0.55
    ys = np.linspace(1, 0, N, dtype=np.float32)[:, None]
    streak = streak * np.clip((ys - 0.55) * 4, 0, 1) * head
    rgb, alpha = over(rgb, alpha, np.ones_like(rgb), streak)

    out = np.dstack([rgb, alpha])
    img = Image.fromarray(np.clip(out * 255, 0, 255).astype(np.uint8), "RGBA")
    return img.resize((size, size), Image.LANCZOS)


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else "."
    big = draw(1024)
    big.save(f"{out}/giij_1024.png")
    iconset = f"{out}/giij.iconset"
    os.makedirs(iconset, exist_ok=True)
    for s in (16, 32, 64, 128, 256, 512):
        big.resize((s, s), Image.LANCZOS).save(f"{iconset}/icon_{s}x{s}.png")
        big.resize((s * 2, s * 2), Image.LANCZOS).save(f"{iconset}/icon_{s}x{s}@2x.png")
    big.save(f"{out}/giij.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])


if __name__ == "__main__":
    main()
