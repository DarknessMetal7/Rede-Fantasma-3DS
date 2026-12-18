#!/usr/bin/env python3
"""Banner (256x128), icone (48x48) e som do banner originais."""
import math, struct, wave
from PIL import Image, ImageDraw, ImageFont

BOLD = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
GOTICA = "/home/hatch/workspace/fonts/UnifrakturCook-Bold.ttf"

def fundo(d, w, h):
    for y in range(h):
        t = y / h
        d.line([(0, y), (w, y)], fill=(int(8 + 10 * t), int(14 + 22 * t),
                                       int(52 + 48 * t)))
    for i in range(18):
        x = (i * 53) % w; y = (i * 29) % (h // 2)
        d.line([(x, y), (x + 16, y)], fill=(30, 90, 160), width=2)
        d.ellipse([x + 15, y - 2, x + 19, y + 2], fill=(90, 220, 255))

def paineis(d, x0, y0, pw, ph):
    for c in range(6):
        for l in range(3):
            x, y = x0 + c * pw, y0 + l * ph
            base = (40, 110, 220) if c < 3 else (215, 60, 70)
            claro = (110, 190, 255) if c < 3 else (255, 130, 130)
            d.rectangle([x + 1, y + 1, x + pw - 2, y + ph - 2], fill=base,
                        outline=(16, 14, 40), width=2)
            d.rectangle([x + 2, y + 2, x + pw - 3, y + max(3, ph // 3)],
                        fill=claro)

def fantasma(d, cx, cy, r):
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(240, 246, 255))
    d.rectangle([cx - r, cy, cx + r, cy + r], fill=(240, 246, 255))
    for i in range(-2, 3):
        d.ellipse([cx + i * r // 2 - r // 4, cy + r - r // 3,
                   cx + i * r // 2 + r // 4, cy + r + r // 4],
                  fill=(240, 246, 255))
    d.ellipse([cx - r // 2 - 2, cy - 4, cx - r // 2 + 2, cy + 2], fill=(30, 25, 60))
    d.ellipse([cx + r // 2 - 2, cy - 4, cx + r // 2 + 2, cy + 2], fill=(30, 25, 60))
    d.ellipse([cx - 3, cy + 4, cx + 3, cy + 10], fill=(90, 80, 140))

def ceifador(d, cx, pes, s=1):
    d.rectangle([cx - 8 * s, pes - 13 * s, cx - 2 * s, pes], fill=(70, 60, 120))
    d.rectangle([cx + 3 * s, pes - 13 * s, cx + 9 * s, pes], fill=(70, 60, 120))
    d.rectangle([cx - 10 * s, pes - 30 * s, cx + 10 * s, pes - 12 * s],
                fill=(70, 60, 120))
    d.rectangle([cx - 10 * s, pes - 30 * s, cx + 10 * s, pes - 26 * s],
                fill=(180, 220, 255))
    d.ellipse([cx - 4 * s, pes - 24 * s, cx + 4 * s, pes - 16 * s],
              fill=(180, 220, 255))
    d.ellipse([cx - 10 * s, pes - 49 * s, cx + 10 * s, pes - 29 * s],
              fill=(235, 220, 200))
    d.rectangle([cx - 12 * s, pes - 51 * s, cx + 12 * s, pes - 40 * s],
                fill=(70, 60, 120))
    d.ellipse([cx - 8 * s, pes - 48 * s, cx + 8 * s, pes - 32 * s],
              fill=(235, 220, 200))
    d.line([(cx + 10 * s, pes - 8 * s), (cx + 17 * s, pes - 38 * s)],
           fill=(90, 70, 50), width=2 * s)
    d.polygon([(cx + 17 * s, pes - 38 * s), (cx + 30 * s, pes - 36 * s),
               (cx + 18 * s, pes - 30 * s)], fill=(210, 240, 255))

# banner
img = Image.new("RGB", (256, 128))
d = ImageDraw.Draw(img)
fundo(d, 256, 128)
paineis(d, 14, 60, 38, 15)
ceifador(d, 52, 104, 1)
fantasma(d, 206, 82, 13)
fonte = ImageFont.truetype(BOLD, 25)
d.text((128, 8), "REDE FANTASMA", font=fonte, anchor="ma",
       fill=(160, 240, 255), stroke_width=2, stroke_fill=(8, 10, 40))
fonte2 = ImageFont.truetype(BOLD, 17)
d.text((128, 36), "CACA-VIRUS", font=fonte2, anchor="ma",
       fill=(255, 230, 120), stroke_width=2, stroke_fill=(8, 10, 40))
try:
    autor = ImageFont.truetype(GOTICA, 13)
except OSError:
    autor = ImageFont.truetype(BOLD, 11)
d.text((128, 112), "By DarknessMetal7", font=autor, anchor="ma",
       fill=(10, 10, 14), stroke_width=2, stroke_fill=(150, 60, 220))
img.save("banner.png")

# icone
img = Image.new("RGB", (48, 48))
d = ImageDraw.Draw(img)
fundo(d, 48, 48)
paineis(d, 2, 30, 7, 5)
fantasma(d, 32, 18, 10)
ceifador(d, 14, 44, 1)
img.save("icon.png")

# som do banner: arpejo chiptune original, stereo 44100, 2.4s
taxa, dur = 44100, 2.4
notas = [69, 72, 76, 79, 76, 72, 76, 81]
frames = []
for i in range(int(taxa * dur)):
    t = i / taxa
    nota = notas[int(t * 4) % len(notas)]
    f = 440.0 * 2 ** ((nota - 69) / 12)
    env = max(0.0, 1.0 - (t * 4 % 1) * 0.6) * min(1.0, t * 8)
    onda = 1.0 if math.sin(2 * math.pi * f * t) >= 0 else -1.0
    v = int(32767 * 0.28 * env * onda +
            32767 * 0.16 * env * math.sin(2 * math.pi * f / 2 * t))
    frames.append(struct.pack("<hh", v, v))
with wave.open("banner.wav", "wb") as w:
    w.setnchannels(2); w.setsampwidth(2); w.setframerate(taxa)
    w.writeframes(b"".join(frames))
print("banner.png icon.png banner.wav ok")
