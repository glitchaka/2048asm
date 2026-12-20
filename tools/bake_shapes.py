#!/usr/bin/env python3
"""Generate original vector artwork masks; optional build-time tool, not a game dependency."""
from pathlib import Path
from io import BytesIO
from PIL import Image
import cairosvg
from itertools import groupby

root=Path(__file__).resolve().parents[1]
# Contours deliberately asymmetrical, with smooth cubic joins. No ellipses
# for the jelly previews. Coordinates in a normalized 192 x 96 viewbox.
paths=[
'M 6 48 C 6 26 24 16 47 14 C 66 12 81 18 100 12 C 124 5 148 11 168 24 C 185 35 190 51 180 65 C 169 81 146 85 125 81 C 104 77 91 88 65 83 C 41 79 20 83 10 66 C 7 60 5 55 6 48 Z',
'M 8 49 C 6 32 21 19 44 18 C 61 17 77 8 99 10 C 120 11 133 22 154 21 C 174 20 188 35 185 52 C 183 70 163 83 140 84 C 121 85 107 76 86 82 C 64 89 44 80 27 76 C 14 72 9 61 8 49 Z',
'M 6 51 C 5 35 20 27 38 22 C 57 16 68 7 92 12 C 114 17 125 11 146 16 C 168 21 186 31 187 48 C 189 66 173 77 151 79 C 126 82 114 89 91 83 C 69 78 58 85 36 79 C 17 74 7 65 6 51 Z',
'M 96 8 A 40 40 0 1 1 95.99 8 Z', # circular trajectory dot only
]
def raster(svg,w,h):
    b=cairosvg.svg2png(bytestring=svg.encode(),output_width=w*2,output_height=h*2)
    return Image.open(BytesIO(b)).convert('RGBA').getchannel('A').resize((w,h),Image.Resampling.LANCZOS)
# Each cell has a 4-pixel gutter preventing texture filter bleed. 2x native
# asset density above the existing 2x scene buffer.
atlas=Image.new('L',(384*4,192),0)
for i,p in enumerate(paths):
    svg=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 192 96"><path d="{p}" fill="white"/></svg>'
    atlas.paste(raster(svg,384,192),(i*384,0))
# Vessel: preserve the old physics-aligned coordinates, but use one continuous
# Bézier path and a genuine antialiased stroke, not stepped scanline spans.
jar=raster('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 480 760"><path d="M 76 146 H 404 V 156 L 435 188 V 665 C 435 675.5 427 683 416 683 H 64 C 53 683 45 675.5 45 665 V 188 L 76 156 Z" fill="none" stroke="white" stroke-width="2.15" stroke-linejoin="round"/></svg>',960,1520)
inside=raster('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 480 760"><path d="M 77.2 147.2 H 402.8 V 156.5 L 433.8 188.5 V 665 C 433.8 674.8 426.3 681.8 416 681.8 H 64 C 53.7 681.8 46.2 674.8 46.2 665 V 188.5 L 77.2 156.5 Z" fill="white"/></svg>',960,1520)
# 24-bit run length + 8-bit coverage; large empty runs encode efficiently.
with (root/'art_masks.inc').open('w') as f:
    f.write('/* Generated vector alpha masks. Source: tools/bake_shapes.py. */\n.section .rodata\n.align 4\n')
    for name,img in [('shape_mask',atlas),('jar_mask',jar),('jar_interior_mask',inside)]:
        vals=[(len(list(g))<<8)|v for v,g in groupby(img.tobytes())]
        f.write(name+':\n')
        for n in range(0,len(vals),12):f.write('.long '+','.join(map(str,vals[n:n+12]))+'\n')
        f.write(name+'_end:\n')
