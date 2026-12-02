#!/usr/bin/env python3
"""Render the KJL-GPG application icon from code.

The mark is drawn procedurally, so it can be re-rendered at any size and every
asset (window icon, wizard logo, Windows .ico) stays consistent. Run from the
repository root:

    python3 tools/make_icon.py

Outputs resource/lfs/icons/gpgfrontend.png, gpgfrontend_logo.png and
gpgfrontend.ico.
"""

from __future__ import annotations

import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

BASE = 256          # design canvas
SS = 8              # supersampling factor
S = BASE * SS       # working canvas

# Brand palette
NAVY_TOP = (26, 40, 70)
NAVY_BOTTOM = (9, 14, 28)
RING_CYAN = (34, 211, 238)
RING_INDIGO = (99, 102, 241)
GLYPH_TOP = (255, 255, 255)
GLYPH_BOTTOM = (183, 203, 232)
GOLD_TOP = (255, 240, 205)
GOLD_BOTTOM = (214, 154, 52)


def unit_grid() -> tuple[np.ndarray, np.ndarray]:
    ys, xs = np.mgrid[0:S, 0:S].astype(np.float32)
    return xs / S, ys / S


def background() -> Image.Image:
    xs, ys = unit_grid()
    t = np.clip(xs * 0.35 + ys * 0.65, 0, 1)[..., None]
    rgb = (np.array(NAVY_TOP, np.float32) * (1 - t)
           + np.array(NAVY_BOTTOM, np.float32) * t)

    # Soft pool of light behind the ring, so the flat fill has a light source
    # instead of a dead rectangle.
    dist = np.sqrt((xs - 0.5) ** 2 + ((ys - 0.28) * 0.9) ** 2) / 0.62
    glow = np.clip(1 - dist, 0, 1)[..., None] ** 2.2
    rgb = rgb + glow * np.array((34, 66, 104), np.float32) * 0.55
    rgb = np.clip(rgb, 0, 255)
    return Image.fromarray(rgb.astype(np.uint8), mode="RGB").convert("RGBA")


def squircle_mask(inset: float = 0.006, n: float = 3.4) -> Image.Image:
    """Superellipse: the iOS-like rounded square, not a plain rounded rect."""
    xs, ys = unit_grid()
    c = 0.5
    half = 0.5 - inset
    u = np.abs((xs - c) / half)
    v = np.abs((ys - c) / half)
    inside = (u ** n + v ** n) <= 1.0
    return Image.fromarray((inside * 255).astype(np.uint8), mode="L")


def ring_layer() -> Image.Image:
    """Accent ring with a cyan→indigo sweep."""
    layer = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    draw = ImageDraw.Draw(layer)
    cx = cy = S * 0.5
    r = S * 0.300
    width = int(S * 0.0210)
    steps = 720
    for i in range(steps):
        t = i / steps
        # A full circle cannot fade between two colours without a seam, so the
        # sweep is symmetric: cyan at the seam, indigo opposite it.
        mix = 0.5 - 0.5 * math.cos(2 * math.pi * t)
        colour = tuple(
            int(RING_CYAN[k] * (1 - mix) + RING_INDIGO[k] * mix) for k in range(3)
        )
        a0 = math.degrees(2 * math.pi * i / steps) - 90
        a1 = math.degrees(2 * math.pi * (i + 2) / steps) - 90
        draw.arc([cx - r, cy - r, cx + r, cy + r], a0, a1,
                 fill=colour + (255,), width=width)
    return layer.filter(ImageFilter.GaussianBlur(S * 0.0008))


def keyhole_mask() -> Image.Image:
    """Classic keyhole silhouette: round head, gently flared stem."""
    mask = Image.new("L", (S, S), 0)
    draw = ImageDraw.Draw(mask)

    cx = S * 0.5
    head_cy = S * 0.368
    head_r = S * 0.108
    stem_bottom = S * 0.696
    # Flaring towards the bottom is what separates a keyhole from a lollipop.
    half_top = head_r * 0.58
    half_bottom = head_r * 0.98
    stem_top = head_cy + head_r * 0.55
    corner = S * 0.016

    draw.ellipse([cx - head_r, head_cy - head_r,
                  cx + head_r, head_cy + head_r], fill=255)
    draw.polygon([(cx - half_top, stem_top), (cx + half_top, stem_top),
                  (cx + half_bottom, stem_bottom - corner),
                  (cx - half_bottom, stem_bottom - corner)], fill=255)
    draw.rounded_rectangle([cx - half_bottom, stem_bottom - 2 * corner,
                            cx + half_bottom, stem_bottom],
                           radius=corner, fill=255)
    return mask


def glyph_layer(top: tuple, bottom: tuple) -> Image.Image:
    mask = keyhole_mask()
    ys = None
    ys = np.linspace(0, 1, S, dtype=np.float32)[:, None]
    col = ((np.array(top, np.float32) * (1 - ys)
            + np.array(bottom, np.float32) * ys)[:, None, :])
    grad = np.repeat(col, S, axis=1).astype(np.uint8)
    layer = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    layer.paste(Image.fromarray(grad, "RGB"), (0, 0), mask)

    # Inner shading along the top edge: enough to read as a raised surface,
    # not enough to become a bevel.
    rim = np.array(mask, np.float32) / 255.0
    shifted = np.roll(rim, int(S * 0.010), axis=0)
    crescent = np.clip(rim - shifted, 0, 1) * 34
    shade = Image.fromarray(crescent.astype(np.uint8), "L").filter(
        ImageFilter.GaussianBlur(S * 0.007)
    )
    shade_layer = Image.new("RGBA", (S, S), (6, 12, 26, 255))
    shade_layer.putalpha(shade)
    layer = Image.alpha_composite(layer, shade_layer)
    return layer


def edge_light() -> Image.Image:
    """One-pixel inner highlight that fades towards the bottom of the tile."""
    outer = np.array(squircle_mask(), np.float32)
    kernel = max(3, int(S * 0.007) * 2 + 1)
    inner = np.array(
        squircle_mask().filter(ImageFilter.MinFilter(kernel)), np.float32
    )
    edge = np.clip((outer - inner) / 255.0, 0, 1)
    _, ys = unit_grid()
    fade = np.clip(1.15 - ys * 1.9, 0, 1) ** 1.4
    alpha = (edge * fade * 110).astype(np.uint8)
    rgb = np.full((S, S, 3), 255, np.uint8)
    return Image.fromarray(np.dstack([rgb, alpha]), mode="RGBA")


def render(glyph: str = "white", with_ring: bool = True) -> Image.Image:
    tile = background()
    mask = squircle_mask()
    tile.putalpha(mask)

    if with_ring:
        glow = ring_layer().filter(ImageFilter.GaussianBlur(S * 0.012))
        glow_alpha = np.array(glow.split()[3], np.float32) * 0.32
        glow_alpha *= np.array(mask, np.float32) / 255.0
        glow.putalpha(Image.fromarray(glow_alpha.astype(np.uint8), "L"))
        tile = Image.alpha_composite(tile, glow)
        tile = Image.alpha_composite(tile, ring_layer())

    palette = {"white": (GLYPH_TOP, GLYPH_BOTTOM), "gold": (GOLD_TOP, GOLD_BOTTOM)}
    top, bottom = palette[glyph]

    shadow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    shadow.paste((0, 0, 0, 105), (0, 0), keyhole_mask())
    shadow = shadow.filter(ImageFilter.GaussianBlur(S * 0.013))
    shadow = shadow.transform(shadow.size, Image.AFFINE,
                              (1, 0, 0, 0, 1, -S * 0.007))
    shadow.putalpha(Image.composite(shadow.split()[3],
                                    Image.new("L", (S, S), 0), mask))
    tile = Image.alpha_composite(tile, shadow)

    tile = Image.alpha_composite(tile, glyph_layer(top, bottom))
    tile = Image.alpha_composite(tile, edge_light())
    return tile.resize((BASE, BASE), Image.LANCZOS)


def main() -> None:
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    icons = os.path.join(root, "resource", "lfs", "icons")

    large = render("white")
    large.save(os.path.join(icons, "gpgfrontend.png"))
    large.save(os.path.join(icons, "gpgfrontend_logo.png"))

    # Below 48px the ring turns into mush; the glyph alone carries the mark.
    small = render("white", with_ring=False)
    sizes = [(16, 16), (20, 20), (24, 24), (32, 32), (40, 40), (48, 48),
             (64, 64), (128, 128), (256, 256)]
    frames = [ (large if w >= 48 else small).resize((w, h), Image.LANCZOS)
               for w, h in sizes ]
    frames[-1].save(os.path.join(root, "gpgfrontend.ico"), format="ICO",
                    sizes=sizes, append_images=frames[:-1])
    print("icon written")


if __name__ == "__main__":
    main()
