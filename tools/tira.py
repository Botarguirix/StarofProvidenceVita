"""Junta capturas en una tira: tira.py salida.png a.bmp b.bmp ... (recorta la franja central, donde va el juego)"""
import sys
from PIL import Image
fs = sys.argv[2:]; o = Image.new('RGB', (len(fs) * 464, 544))
for k, f in enumerate(fs):
    i = Image.open(f).convert('RGB'); o.paste(i.crop((250, 0, 710, 544)), (k * 464, 0))
o.save(sys.argv[1])
