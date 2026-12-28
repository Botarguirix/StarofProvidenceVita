"""LiveArea, burbuja y pantalla de carga con arte del juego para el VPK PERSONAL (motor/vita/sce_sys_personal, fuera de git).
Uso: python tools/make_livearea_personal.py LOGO.png CARGA.png FONDO.png ICONO.png ARRANQUE.png [CARPETA_DE_SALIDA]
LOGO = logo con transparencia (boton Iniciar), CARGA = pantalla de carga 960x544, FONDO = fondo de la LiveArea,
ICONO = burbuja, ARRANQUE = imagen al lanzar el juego (pic0)."""
import sys
from pathlib import Path
from PIL import Image, ImageOps

if len(sys.argv) not in (6, 7):
    sys.exit(__doc__)
logo, carga, fondo, icono, arranque = (Image.open(p) for p in sys.argv[1:6])
O = Path(sys.argv[6]) if len(sys.argv) == 7 else Path(__file__).resolve().parents[1] / 'motor/vita/sce_sys_personal'
L = Image.Resampling.LANCZOS


def guarda(img, nombre):   # PNG de 8 bits con paleta: si no, la instalacion falla con 0x8010113D
    p = O / nombre
    p.parent.mkdir(parents=True, exist_ok=True)
    q = img.convert('RGB').quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    pal = q.getpalette()[:768]
    q.putpalette(pal + [0] * (768 - len(pal)))
    q.save(p)
    j = Image.open(p)
    print(nombre, j.size, j.mode, len(j.getpalette()))


# el boton es el PNG del logo tal cual, sobre transparente (la paleta guarda la transparencia en el indice 255)
boton = Image.new('RGBA', (280, 158), (0, 0, 0, 0))
l = ImageOps.contain(logo.convert('RGBA').crop(logo.convert('RGBA').getbbox()), (276, 118), L)   # el texto Iniciar tapa desde y=121
boton.alpha_composite(l, ((280 - l.width) // 2, 2 + (118 - l.height) // 2))
q = boton.convert('RGB').quantize(255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
pal = q.getpalette()[:765]
q.putpalette(pal + [0] * (768 - len(pal)))
q.paste(255, mask=boton.getchannel('A').point(lambda v: 255 if v < 128 else 0))
p = O / 'livearea/contents/startup.png'
p.parent.mkdir(parents=True, exist_ok=True)
q.save(p, transparency=255)
j = Image.open(p)
print('startup.png', j.size, j.mode, len(j.getpalette()), 'transparente', j.info.get('transparency'))
guarda(ImageOps.fit(fondo.convert('RGB'), (840, 500), L), 'livearea/contents/bg.png')
guarda(ImageOps.fit(icono.convert('RGB'), (128, 128), L), 'icon0.png')
guarda(ImageOps.fit(arranque.convert('RGB'), (960, 544), L), 'pic0.png')
ImageOps.fit(carga.convert('RGB'), (960, 544), L).save(O / 'carga.png')   # la lee el juego, no el sistema: color completo
print('carga.png', (960, 544))
