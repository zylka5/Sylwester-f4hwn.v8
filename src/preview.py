#!/usr/bin/env python3
"""Render Sylwester 2.0 screens (128x64 each) to ../preview.png.
Approximates the LCD fonts (tiny 4 px/char, bold 7 px/char) and the
exact layout/strings from the leaf sources."""
import math, random
from PIL import Image, ImageDraw, ImageFont

S = 4                      # upscale
BG, FG = (198, 214, 178), (24, 32, 24)
FB = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
FR = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"
bold = ImageFont.truetype(FB, 7 * S - 4)
tiny = ImageFont.truetype(FR, 6 * S - 6)
label = ImageFont.truetype(FR, 11 * S // 2)

def screen():
    im = Image.new("RGB", (128 * S, 64 * S), BG)
    return im, ImageDraw.Draw(im)

def px(d, x, y):
    y += 8
    if 0 <= x < 128 and 0 <= y < 64:
        d.rectangle([x * S, y * S, x * S + S - 1, y * S + S - 1], fill=FG)

def fill(d, x1, y1, x2, y2, black=True):
    y1 += 8; y2 += 8
    d.rectangle([x1 * S, y1 * S, x2 * S + S - 1, y2 * S + S - 1],
                fill=FG if black else BG)

def tiny_t(d, s, x, y):
    y += 8
    d.text((x * S, y * S), s, font=tiny, fill=FG)

def tiny_c(d, s, y):
    tiny_t(d, s, 64 - 2 * len(s), y)

def bold_c(d, s, line):
    s = s[:18]
    w = d.textlength(s, font=bold)
    d.text(((128 * S - w) / 2, (line * 8 + 8) * S), s, font=bold, fill=FG)

def stars(d, n):
    r = 0x5EED1234
    for _ in range(n):
        r = (r * 1664525 + 1013904223) & 0xFFFFFFFF
        px(d, (r >> 16) % 128, (r >> 24) % 48)

def status(d, s):
    d.text((2 * S, 1 * S), s, font=tiny, fill=FG)
    d.rectangle([111 * S, 1 * S, 126 * S, 6 * S], outline=FG, width=S // 2)
    d.rectangle([113 * S, 2 * S, 121 * S, 5 * S], fill=FG)

# --- menu ---
im1, d = screen(); status(d, "SYLWESTER"); stars(d, 36)
for y in range(12, 26):
    for x in range(110, 125):
        if (x - 117) ** 2 + (y - 18) ** 2 <= 36 and (x - 121) ** 2 + (y - 18) ** 2 > 30:
            px(d, x, y)
bold_c(d, "SYLWESTER", 0)
tiny_c(d, "autor: zylka  F:PL/EN", 10)
tiny_t(d, "MENU odliczanie 10..0", 4, 16)
tiny_t(d, "5    do polnocy (RTC)", 4, 22)
tiny_t(d, "*    fajerwerki", 4, 28)
tiny_t(d, "PTT toast  <> toasty", 4, 34)
tiny_t(d, "1/2/3 melodia  EXIT koniec", 4, 40)
H = [2, 3, 1, 3, 2, 1, 2, 3, 2, 3, 1, 2, 3, 2, 2, 1]
for i, h in enumerate(H):
    fill(d, i * 8, 49 - h, i * 8 + 6, 48)
fill(d, 0, 49, 127, 55, black=False)
tiny_c(d, "do polnocy 5d 11:59:59", 50)

# --- countdown 10 ---
im2, d = screen(); status(d, "SYLWESTER")
SEG = [0x7E, 0x30, 0x6D, 0x79, 0x33, 0x5B, 0x5F, 0x70, 0x7F, 0x7B]
def big_digit(d, dig, x, y=6, w=28, h=44, t=6):
    hm = h // 2
    R = [(0, 0, w, t), (w - t, 0, w, hm), (w - t, hm, w, h),
         (0, h - t, w, h), (0, hm, t, h), (0, 0, t, hm),
         (0, hm - t // 2, w, hm + t // 2)]
    for i in range(7):
        if SEG[dig] & (0x40 >> i):
            fill(d, x + R[i][0], y + R[i][1], x + R[i][2], y + R[i][3])
big_digit(d, 1, 30); big_digit(d, 0, 66)

# --- fireworks ---
im3, d = screen(); status(d, "SYLWESTER"); stars(d, 30)
bold_c(d, "NOWEGO ROKU 2027", 0)
random.seed(7)
for cx, cy, rad, n in [(34, 26, 16, 28), (88, 20, 13, 24), (64, 36, 10, 20)]:
    for j in range(n):
        a = j * 2 * math.pi / n
        rr = rad * random.uniform(0.55, 1.0)
        x, y = int(cx + rr * math.cos(a)), int(cy + rr * math.sin(a) * 0.8)
        fill(d, x, y, x + 1, y + 1)
    px(d, cx, cy)
fill(d, 0, 49, 127, 55, black=False)
tiny_c(d, "melodia 1  PTT salwa 1/2/3", 50)

# --- toast ---
im4, d = screen(); status(d, "SYLWESTER"); stars(d, 26)
for i in range(10):
    px(d, 108 + i // 2, 12 + i); px(d, 122 - i // 2, 12 + i)
fill(d, 113, 22, 117, 22); fill(d, 115, 23, 115, 34); fill(d, 108, 35, 122, 35)
px(d, 112, 16); px(d, 116, 13); px(d, 119, 18)
bold_c(d, "SZCZESLIWEGO", 0); bold_c(d, "NOWEGO ROKU!", 1)
bold_c(d, "59+20 w Nowym Roku", 3)
tiny_c(d, "toast 1/24  PTT losowy <>", 50)

screens = [(im1, "menu (PL)"), (im2, "odliczanie 10"),
           (im3, "fajerwerki"), (im4, "toast PTT")]
W = 4 * 128 * S + 5 * 16
Hh = 64 * S + 70
out = Image.new("RGB", (W, Hh), (40, 44, 40))
od = ImageDraw.Draw(out)
od.text((16, 10), "Sylwester 2.0 - F4HWN v8 (zylka) - podglad ekranow 128x64",
        font=label, fill=(235, 240, 225))
for i, (im, lab) in enumerate(screens):
    x = 16 + i * (128 * S + 16)
    out.paste(im, (x, 44))
    od.text((x, 44 + 64 * S + 4), lab, font=label, fill=(235, 240, 225))
out.save("../preview.png")
print("preview.png", out.size)
