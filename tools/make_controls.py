"""Mapa de controles: el dibujo de la consola sale de docs/controls_base.png (imagen del autor del port) y los rotulos y las lineas
se dibujan aqui, limpios, sobre el. Acciones segun motor/src/main_vita.cpp. Uso: python tools/make_controls.py"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageFilter
R = Path(__file__).resolve().parents[1]
base = Image.open(R / 'docs/controls_base.png').convert('RGB'); W, H = base.size
# 1) las lineas nuevas van encima de las del dibujo; solo sobra la de disparar (apuntaba a otro boton): se rellena en vertical,
#    la direccion del borde de la consola que cruza
limpio = base.copy(); p, q = base.load(), limpio.load()
for x in range(1420, 1530):
    c = 436.5 + (x - 1423) * (420.5 - 436.5) / (1527 - 1423)
    a, b = round(c) - 6, round(c) + 6
    xa, xb = x - (2 if 1440 < x < 1470 else 0), x + (2 if 1440 < x < 1470 else 0)
    for y in range(a + 1, b):
        t = (y - a) / (b - a); q[x, y] = tuple(round(p[xa, a][k] * (1 - t) + p[xb, b][k] * t) for k in range(3))
for x in range(1442, 1474):   # en el borde queda una muesca: se clona el propio borde de un poco mas arriba, siguiendo su inclinacion
    c = 436.5 + (x - 1423) * (420.5 - 436.5) / (1527 - 1423)
    for y in range(round(c) - 7, round(c) + 8): q[x, y] = p[x - 4, y - 16]
# 2) borrar los rotulos viejos (fuera de la consola): cada fila se rellena entre los pixeles limpios de sus dos lados
cajas = [(50,30,720,104), (1660,52,1872,96), (340,166,436,236), (1486,166,1604,236), (1530,314,1640,380), (1530,404,1720,468),
         (1530,500,1820,566), (1530,588,1745,652), (1530,704,1745,770), (955,820,1264,886), (250,390,392,458), (160,576,392,644),
         (56,904,1864,1058)]
q = limpio.load()
for x0, y0, x1, y1 in cajas:
    for y in range(y0, y1):
        a, b = q[x0 - 1, y], q[x1 + 1, y]
        for x in range(x0, x1 + 1):
            t = (x - x0 + 1) / (x1 - x0 + 2); q[x, y] = tuple(round(a[c] * (1 - t) + b[c] * t) for c in range(3))
im = limpio
# 3) rotulos y lineas, a doble tamano para que salgan suaves
s = 2; im = im.resize((W * s, H * s), Image.LANCZOS); d = ImageDraw.Draw(im)
def f(t, b=False): return ImageFont.truetype('C:/Windows/Fonts/' + ('segoeuib.ttf' if b else 'segoeui.ttf'), t * s)
def sim(t): return ImageFont.truetype('C:/Windows/Fonts/seguisym.ttf', t * s)
TIT, GRIS, LIN = (20, 35, 68), (84, 100, 134), (112, 137, 180)
d.text((64 * s, 36 * s), 'Star of Providence · PS Vita', font=f(46, True), fill=TIT)
d.text((1856 * s, 52 * s), 'v0.1.0-alpha', font=f(30), fill=TIT, anchor='ra')
def linea(*pts):
    d.line([(x * s, y * s) for x, y in pts], fill=LIN, width=4 * s, joint='curve'); x, y = pts[-1]
    d.ellipse(((x - 6) * s, (y - 6) * s, (x + 6) * s, (y + 6) * s), fill=(235, 242, 255), outline=LIN, width=3 * s)
def rotulo(x, y, es, en, derecha=False, simbolo=''):
    for texto, fuente, color, yy in ((es, f(30, True), TIT, y), (en, f(25), GRIS, y + 40)):
        extra = (d.textlength(' ' + simbolo, font=sim(fuente.size // s)) if simbolo else 0)
        xx = x * s - (d.textlength(texto, font=fuente) + extra if derecha else 0)
        d.text((xx, yy * s), texto, font=fuente, fill=color)
        if simbolo: d.text((xx + d.textlength(texto + ' ', font=fuente), (yy + 1) * s), simbolo, font=sim(fuente.size // s), fill=color)
rotulo(430, 160, 'Dash', 'Dash', True);                        linea((441, 189), (503, 276))
rotulo(1490, 160, 'Disparar', 'Fire');                         linea((1481, 188), (1413, 282))
rotulo(384, 390, 'Moverse', 'Move', True);                     linea((398, 412), (513, 434))
rotulo(384, 576, 'Moverse (stick)', 'Move (stick)', True);     linea((398, 597), (540, 587))
rotulo(1540, 312, 'Mapa', 'Map', simbolo='△');                 linea((1524, 333), (1368, 387))
rotulo(1540, 398, 'Bomba', 'Bomb', simbolo='□');            linea((1526, 421), (1440, 404), (1374, 415), (1345, 441), (1320, 441))
rotulo(1540, 500, 'Atrás en menús', 'Back in menus', simbolo='○'); linea((1524, 521), (1431, 447))
rotulo(1540, 588, 'Confirmar', 'Confirm', simbolo='✕');        linea((1523, 605), (1372, 503))
rotulo(1540, 704, 'START: pausa', 'START: pause');             linea((1523, 723), (1404, 696))
rotulo(1262, 822, 'SELECT: menú MODS', 'SELECT: MODS menu', True); linea((1272, 842), (1297, 693))
d.rounded_rectangle((64 * s, 916 * s, 1856 * s, 1046 * s), 22 * s, fill=(255, 255, 255), outline=(200, 212, 235), width=2 * s)
d.text((96 * s, 938 * s), 'Stick derecho: apunta y dispara solo. Panel trasero apagado; se activa en MODS (dash y disparo).', font=f(28), fill=TIT)
d.text((96 * s, 988 * s), 'Right stick: aim and auto-fire. Rear pad off; enable it in MODS (dash and fire).', font=f(28), fill=GRIS)
im.resize((W, H), Image.LANCZOS).save(R / 'docs/controls.png', optimize=True)
