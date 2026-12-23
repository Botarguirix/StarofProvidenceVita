"""VPK personal: el VPK limpio + los datos del juego dentro (app0:vsdata, app0:game). NO COMPARTIR.
Uso: python tools/vpk_personal.py salida.vpk"""
import shutil, sys, zipfile
from pathlib import Path
R = Path(__file__).resolve().parents[1]; out = Path(sys.argv[1]); shutil.copyfile(R / 'build/vita/vsvita.vpk', out)
with zipfile.ZipFile(out) as z:   # CMake dejó una vez un VPK viejo: comprobar que lleva el eboot recién compilado
    assert z.read('eboot.bin') == (R / 'build/vita/eboot.bin').read_bytes(), 'vsvita.vpk está viejo: borra build/vita/vsvita.vpk.out y vuelve a compilar'
n = 0
with zipfile.ZipFile(out, 'a') as z:
    ya = set(z.namelist())
    for base, pre in ((R / 'work/out/vsdata', 'vsdata'), (R / 'build/vita3k/fs/ux0/data/starofprovidence/game', 'game')):
        for f in sorted(base.rglob('*')):
            if not f.is_file(): continue
            a = f'{pre}/{f.relative_to(base).as_posix()}'; assert a not in ya, a
            z.write(f, a, zipfile.ZIP_STORED if f.suffix == '.ogg' else zipfile.ZIP_DEFLATED); n += 1
with zipfile.ZipFile(out) as z: assert z.testzip() is None
print(n, 'archivos', out.stat().st_size, 'bytes')
