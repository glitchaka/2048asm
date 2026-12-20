#!/usr/bin/env python3
"""Rasterize Lato at 3x resolution while preserving the game's text metrics."""
from pathlib import Path
from itertools import groupby
from PIL import Image, ImageDraw, ImageFont
import sys
root=Path(__file__).resolve().parents[1]
font=ImageFont.truetype(sys.argv[1] if len(sys.argv)>1 else '/usr/share/fonts/truetype/lato/Lato-Medium.ttf',90)
adv=[4,4,5,8,8,11,9,3,4,4,6,8,3,5,3,6,8,8,8,8,8,8,8,8,8,8,4,4,8,8,8,6,11,9,8,9,10,8,8,10,10,4,6,9,7,12,10,11,8,11,8,7,8,10,9,14,9,8,8]
srcw=[10,10,13,19,19,26,23,8,10,10,15,19,9,13,9,16,19,19,19,19,19,19,19,19,19,19,10,10,19,19,19,16,27,22,21,22,25,19,19,24,25,11,15,22,17,30,25,26,20,26,21,18,20,24,22,33,22,21,20]
im=Image.new('L',(1080,648));d=ImageDraw.Draw(im)
for i in range(59):
    d.text((i%10*108+3,i//10*108-6),chr(i+32),font=font,fill=255)
with (root/'glyphs.inc').open('w') as f:
    f.write('/* Lato Medium high-resolution glyph masks; see NOTICE-LATO.txt. */\n.section .rodata\n.align 4\n')
    f.write('glyph_adv: .byte '+','.join(map(str,adv))+'\n')
    f.write('glyph_srcw: .byte '+','.join(str(x*3) for x in srcw)+'\nglyph_rle:\n')
    runs=[]
    for v,g in groupby(im.tobytes()):
        n=len(list(g))
        while n:
            k=min(n,255);runs.extend([k,v]);n-=k
    for n in range(0,len(runs),24):f.write('.byte '+','.join(map(str,runs[n:n+24]))+'\n')
    f.write('glyph_rle_end:\n.text\n')
