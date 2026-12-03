#!/usr/bin/env python3
"""Render the KJL-GPG application icon from code.

Flat design: solid fills only, no gradients, no glow, no bevels. Glyph and ring
are plain shapes on a solid tile, so the mark survives being scaled down to a
16px taskbar icon. Drawn procedurally at 8x and downsampled, so every size is
a true render of the same geometry. Run from the repository root:

    python3 tools/make_icon.py

Outputs resource/lfs/icons/gpgfrontend.png, gpgfrontend_logo.png and
gpgfrontend.ico.
"""

from __future__ import annotations

import os

import numpy as np
from PIL import Image, ImageDraw

BASE = 256          # design canvas
SS = 8              # supersampling factor
S = BASE * SS       # working canvas

# Brand palette: three flat colours, nothing blended.
TILE = (22, 35, 61)         # deep navy
RING = (56, 189, 248)       # sky
GLYPH = (255, 255, 255)     # white, for the crispest edge at 16px


def unit_grid() -> tuple[np.ndarray, np.ndarray]:
    ys, xs = np.mgrid[0:S, 0:S].astype(np.float32)
    return xs / S, ys / S


def squircle_mask(inset: float = 0.006, n: float = 3.4) -> Image.Image:
    """Superellipse: the iOS-like rounded square, not a plain rounded rect."""
    xs, ys = unit_grid()
    half = 0.5 - inset
    u = np.abs((xs - 0.5) / half)
    v = np.abs((ys - 0.5) / half)
    inside = (u ** n + v ** n) <= 1.0
    return Image.fromarray((inside * 255).astype(np.uint8), mode="L")


def ring_layer(ring: tuple) -> Image.Image:
    """One solid accent ring, uniform width all the way round."""
    layer = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    draw = ImageDraw.Draw(layer)
    c = S * 0.5
    r = S * 0.298
    draw.ellipse([c - r, c - r, c + r, c + r],
                 outline=ring + (255,), width=int(S * 0.0195))
    return layer


def keyhole_mask() -> Image.Image:
    """Classic keyhole silhouette: round head, stem flaring towards the bottom."""
    mask = Image.new("L", (S, S), 0)
    draw = ImageDraw.Draw(mask)

    cx = S * 0.5
    head_cy = S * 0.368
    head_r = S * 0.108
    stem_bottom = S * 0.696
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


def render(with_ring: bool = True, glyph: tuple = GLYPH,
           tile: tuple = TILE, ring: tuple = RING) -> Image.Image:
    tile_layer = Image.new("RGBA", (S, S), tile + (255,))
    tile_layer.putalpha(squircle_mask())

    if with_ring:
        tile_layer = Image.alpha_composite(tile_layer, ring_layer(ring))

    glyph_layer = Image.new("RGBA", (S, S), glyph + (255,))
    glyph_layer.putalpha(keyhole_mask())
    tile_layer = Image.alpha_composite(tile_layer, glyph_layer)

    return tile_layer.resize((BASE, BASE), Image.LANCZOS)


def main() -> None:
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    icons = os.path.join(root, "resource", "lfs", "icons")

    large = render(with_ring=True)
    large.save(os.path.join(icons, "gpgfrontend.png"))
    large.save(os.path.join(icons, "gpgfrontend_logo.png"))

    # At 16-40px the ring closes up into a blob; the bare keyhole stays crisp.
    small = render(with_ring=False)
    sizes = [(16, 16), (20, 20), (24, 24), (32, 32), (40, 40), (48, 48),
             (64, 64), (128, 128), (256, 256)]
    frames = [(large if w >= 48 else small).resize((w, h), Image.LANCZOS)
              for w, h in sizes]
    frames[-1].save(os.path.join(root, "gpgfrontend.ico"), format="ICO",
                    sizes=sizes, append_images=frames[:-1])
    print("icon written")


if __name__ == "__main__":
    main()
