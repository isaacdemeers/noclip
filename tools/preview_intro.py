#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Render the LCD and 27 simulated key lights from noclip_intro_test."""
from pathlib import Path
import sys
from PIL import Image, ImageDraw


def frame(folder, ms, phases):
    canvas = Image.new('RGB', (480, 400), '#131519')
    pen = ImageDraw.Draw(canvas)
    pen.rounded_rectangle((111,13,368,270), 11, fill='#050609', outline='#35373e')
    canvas.paste(Image.open(folder / f'boot-{ms:04d}.ppm'), (120,22))
    pen.rounded_rectangle((12,283,467,389), 6, fill='#060709')
    white = 0
    for dark in [False, True]:
        white = 0
        for key, pulse in enumerate(phases):
            black = (53+key)%12 in (1,3,6,8,10)
            if not black:
                white += 1
            if black != dark:
                continue
            x = 16 + 28*white - (0 if dark else 14)
            w, y = (9,349) if dark else (13,385)
            pen.rounded_rectangle((x-w,287,x+w,y), 3, fill='#0b0d12' if dark else '#474b52',outline='#080a0e')
            strength, dim = divmod(pulse,10)
            t = max(strength/8, .25*dim)
            for radius,weight in [(7,.18),(5,.50),(3,1)]:
                c = tuple(round(v+(peak-v)*weight*t) for v,peak in zip((14,16,19) if dark else (68,72,78),(255,241,199)))
                pen.ellipse((x-radius,y-12-radius,x+radius,y-12+radius),fill=c)
    return canvas


if __name__ == '__main__':
    folder = Path(sys.argv[1])
    rows = (map(int,line.split()) for line in (folder/'leds.txt').read_text().splitlines())
    frames = [frame(folder,ms,values) for ms,*values in rows if ms%40==0]
    frames[0].save(sys.argv[2],save_all=True,append_images=frames[1:],
                   duration=[40]*(len(frames)-1)+[1100],loop=0)
