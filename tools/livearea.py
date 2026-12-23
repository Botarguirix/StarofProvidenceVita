"""Icono y LiveArea propios (sin nada del juego): los dibuja en motor/vita/sce_sys. PNG de paleta de 8 bits, como pide la guia."""
import random
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
R = Path(__file__).resolve().parents[1] / 'motor/vita'; O = R / 'sce_sys'; F = str(R / 'fuentes/Press_Start_2P.ttf')
FONDO, AZUL, VERDE, NAR, BL = (0, 0, 30), (18, 40, 74), (0, 170, 60), (255, 150, 50), (235, 240, 255)
def nave(d, x, y, e):   # nave en cuadros de e pixeles, simetrica
    for k, f in enumerate(['0001', '0011', '0011', '0111', '1101', '1111', '1011', '1010', '1000']):
        for j, c in enumerate(f):
            if c == '1':
                for s in (x - (4 - j) * e, x + (3 - j) * e): d.rectangle([s, y + k * e, s + e - 1, y + k * e + e - 1], fill=BL if k % 3 else (150, 170, 215))
    for k in range(3): d.rectangle([x - e + k * e // 3, y + (9 + k) * e, x + e - 1 - k * e // 3, y + (10 + k) * e - 1], fill=[NAR, (255, 90, 40), (180, 30, 40)][k])
def base(w, h, n):
    r = random.Random(7); i = Image.new('RGB', (w, h), FONDO); d = ImageDraw.Draw(i); q = max(8, h // 17)
    for k in range(0, w, q):
        for y in (0, h - q): d.rectangle([k + 1, y + 1, k + q - 2, y + q - 2], fill=tuple(c + r.randint(-6, 14) for c in AZUL))
    for _ in range(n):
        x, y = r.randrange(w), r.randrange(q, h - q); d.rectangle([x, y, x + 1, y + 1], fill=r.choice([(60, 80, 130), (120, 140, 190), (170, 60, 60)]))
    return i, d
def texto(d, x, y, t, s, c): d.text((x, y), t, font=ImageFont.truetype(F, s), fill=c, anchor='mm')
def guarda(i, p):
    p = O / p; p.parent.mkdir(parents=True, exist_ok=True); q = i.quantize(255); pal = q.getpalette(); q.putpalette((pal + [0] * 768)[:768]); q.save(p, optimize=False); j = Image.open(p); print(p.name, j.size, j.mode, len(j.getpalette()))
i, d = base(128, 128, 30); nave(d, 64, 26, 7); guarda(i, 'icon0.png')
i, d = base(960, 544, 260); nave(d, 480, 120, 14); texto(d, 480, 370, 'STAR OF PROVIDENCE', 36, BL); texto(d, 480, 430, 'PS VITA', 18, VERDE); guarda(i, 'pic0.png')
i, d = base(840, 500, 200); texto(d, 420, 80, 'STAR OF PROVIDENCE', 32, BL); texto(d, 420, 125, 'PS VITA', 16, VERDE); nave(d, 130, 230, 9); guarda(i, 'livearea/contents/bg.png')
i, d = base(280, 158, 40); nave(d, 60, 36, 7); texto(d, 185, 80, 'JUGAR', 24, NAR); guarda(i, 'livearea/contents/startup.png')
