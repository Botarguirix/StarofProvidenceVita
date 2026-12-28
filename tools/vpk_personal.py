"""Hace TU VPK personal de Star of Providence desde tu copia de Steam: comprueba la version, convierte los datos, compila y los mete dentro.
Con --vpk no compila nada: parte del VPK publico del release (es lo que hace VPK_PERSONAL.bat).

Uso:  python tools/vpk_personal.py "<carpeta del juego>" [opciones]
  --arte LOGO CARGA FONDO ICONO ARRANQUE   LiveArea y pantalla de carga con tus imagenes (necesita Pillow; ver make_livearea_personal.py)
  --logros       baja nombres e iconos de los logros de la pagina publica de Steam (necesita Pillow e internet)
  --sin-datos    no vuelve a convertir: usa los datos de la vez anterior
  --vpk RUTA     VPK publico (vsvita.vpk) del que partir, sin compilar
  --vsconv RUTA  conversor ya compilado (vsconv.exe)
  --salida RUTA  por defecto build/personal/StarOfProvidence-personal.vpk

La carpeta del juego es la rama legacyrotp, version de Linux (assets/game.unx); ver docs/DATA.md.
Necesita VitaSDK (variable VITASDK) con vitaGL, CMake, Ninja y un compilador de C++ con zlib para el conversor (en Windows, MSYS2 ucrt64).
Todo sale en build/personal/, que git ignora. El VPK lleva datos del juego: NO SE COMPARTE.

Atajos de velocidad: si existe motor/src/nativos_personal.inc (reescribe codigo del juego y NO esta en este repositorio) entra en el
VPK. Sin el, el motor es como el publico; el programa lo dice al acabar.
"""
import argparse, hashlib, os, shutil, subprocess, sys, zipfile
from pathlib import Path

R = Path(__file__).resolve().parents[1]
T = Path(__file__).resolve().parent   # las otras herramientas estan al lado, en el repositorio y en el zip del release
SUELTO = not (R / 'motor/CMakeLists.txt').is_file()   # zip del release: sin codigo fuente
S = T / 'personal' if SUELTO else R / 'build/personal'
SHA = '80b6cddc58a653de52727ded3a5e3afbd3cfe49df4ada578c8f8401528582a86'


def corre(*orden, env):
    print('>', *orden, flush=True)
    if subprocess.run([str(x) for x in orden], env=env).returncode:
        sys.exit('Fallo el paso anterior; no se ha generado el VPK.')


def busca(nombre, env):
    return shutil.which(nombre, path=env['PATH']) or sys.exit(f'Falta {nombre} en el PATH.')


def pon_arte(base, arte, destino):
    """Copia el VPK cambiando las imagenes de la LiveArea por las propias."""
    nuevas = {f'sce_sys/{x}': arte / x for x in ('icon0.png', 'pic0.png', 'livearea/contents/bg.png', 'livearea/contents/startup.png')}
    nuevas['carga.png'] = arte / 'carga.png'
    with zipfile.ZipFile(base) as v, zipfile.ZipFile(destino, 'w', zipfile.ZIP_DEFLATED) as z:
        for i in v.infolist():
            if i.filename not in nuevas:
                z.writestr(i, v.read(i))
        for nombre, f in nuevas.items():
            z.write(f, nombre)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('juego', type=Path)
    p.add_argument('--arte', nargs=5, type=Path, metavar=('LOGO', 'CARGA', 'FONDO', 'ICONO', 'ARRANQUE'))
    p.add_argument('--logros', action='store_true')
    p.add_argument('--sin-datos', action='store_true')
    p.add_argument('--vpk', type=Path)
    p.add_argument('--vsconv', type=Path)
    p.add_argument('--salida', type=Path, default=S / 'StarOfProvidence-personal.vpk')
    a = p.parse_args()
    if SUELTO and not (a.vpk and a.vsconv):
        sys.exit('Sin el codigo fuente hacen falta --vpk y --vsconv (usa VPK_PERSONAL.bat).')
    if a.vpk:
        with zipfile.ZipFile(a.vpk) as z:
            if 'eboot.bin' not in z.namelist() or 'vsdata/game.vsd' in z.namelist():
                sys.exit(f'{a.vpk} no es el VPK publico de este port.')

    juego = a.juego.resolve()
    if (juego / 'assets/game.unx').is_file():
        juego /= 'assets'
    unx = juego / 'game.unx'
    if not unx.is_file():
        sys.exit(f'No encuentro game.unx en {juego}')
    if hashlib.sha256(unx.read_bytes()).hexdigest() != SHA:
        sys.exit('Tu game.unx no es la version admitida (Steam, rama legacyrotp, build 12043418, Linux). No sigo.')

    sdk = os.environ.get('VITASDK', '')
    if not a.vpk and not (Path(sdk) / 'share/vita.toolchain.cmake').is_file():
        sys.exit('Define la variable VITASDK con la carpeta de tu VitaSDK.')
    env = dict(os.environ)
    extra = [str(Path(sdk) / 'bin')] * bool(sdk) + [d for d in ('C:/msys64/ucrt64/bin',) if os.path.isdir(d)]
    env['PATH'] = os.pathsep.join(extra + [env.get('PATH', '')])
    if not (a.vpk and a.vsconv):
        cmake = busca('cmake', env)
        busca('ninja', env)

    if a.arte:
        destino = S / 'arte' if a.vpk else R / 'motor/vita/sce_sys_personal'
        corre(sys.executable, T / 'make_livearea_personal.py', *[x.resolve() for x in a.arte], destino, env=env)

    datos = S / 'datos'
    hecho = datos / 'completo'   # solo existe si la conversion acabo bien
    if a.sin_datos:
        if not hecho.is_file():
            sys.exit('No hay datos convertidos de antes: quita --sin-datos.')
    else:
        vsconv = a.vsconv and a.vsconv.resolve()
        if not vsconv:
            corre(cmake, '-S', R / 'motor', '-B', S / 'pc', '-G', 'Ninja', '-DVS_TOOLS_ONLY=ON', env=env)
            corre(cmake, '--build', S / 'pc', '--target', 'vsconv', env=env)
            vsconv = S / 'pc' / ('vsconv.exe' if os.name == 'nt' else 'vsconv')
        shutil.rmtree(datos, ignore_errors=True)
        (datos / 'game').mkdir(parents=True)
        corre(vsconv, 'all', unx, juego, datos, env=env)
        # musica y sonidos sueltos (solo la carpeta principal) y salas, tal cual
        for f in [*juego.glob('*.ogg'), *juego.rglob('*.roo')]:
            d = datos / 'game' / f.relative_to(juego)
            d.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(f, d)
        hecho.touch()
    if a.logros:
        corre(sys.executable, T / 'logros_iconos.py', datos / 'vsdata/logros', env=env)

    a.salida.parent.mkdir(parents=True, exist_ok=True)
    tmp = a.salida.with_suffix('.tmp')
    if a.vpk:
        if a.arte:
            pon_arte(a.vpk, S / 'arte', tmp)
        else:
            shutil.copyfile(a.vpk, tmp)
    else:
        corre(cmake, '-S', R / 'motor', '-B', S / 'vita', '-G', 'Ninja', '-DVS_PUBLICO=OFF', '-DVS_AOT=OFF',
              f'-DCMAKE_TOOLCHAIN_FILE={Path(sdk).as_posix()}/share/vita.toolchain.cmake', env=env)
        # ninja no ve que aparezca nativos_personal.inc (__has_include), y a veces dejo un VPK viejo: rehacer siempre las dos cosas
        for f in [*(S / 'vita').rglob('fn_momo.cpp.obj'), *(S / 'vita').glob('vsvita.vpk*')]:
            f.unlink()
        corre(cmake, '--build', S / 'vita', env=env)
        shutil.copyfile(S / 'vita/vsvita.vpk', tmp)
    n = 0
    with zipfile.ZipFile(tmp, 'a') as z:
        if not a.vpk and z.read('eboot.bin') != (S / 'vita/eboot.bin').read_bytes():
            sys.exit('El VPK no lleva el programa recien compilado. Borra build/personal/vita y repite.')
        ya = set(z.namelist())
        for pre in ('vsdata', 'game'):   # el motor los lee de app0:vsdata y app0:game
            for f in sorted((datos / pre).rglob('*')):
                if f.is_file():
                    nombre = f'{pre}/{f.relative_to(datos / pre).as_posix()}'
                    if nombre in ya:
                        sys.exit(f'{nombre} ya estaba en el VPK.')
                    z.write(f, nombre, zipfile.ZIP_STORED if f.suffix == '.ogg' else zipfile.ZIP_DEFLATED)
                    n += 1
    with zipfile.ZipFile(tmp) as z:
        if z.testzip():
            sys.exit('El VPK ha salido danado.')
    os.replace(tmp, a.salida)

    arte = a.arte if a.vpk else (R / 'motor/vita/sce_sys_personal/icon0.png').is_file()
    atajos = not a.vpk and (R / 'motor/src/nativos_personal.inc').is_file()
    print(f'\nVPK: {a.salida} ({a.salida.stat().st_size / 1e6:.0f} MB, {n} archivos del juego dentro). NO LO COMPARTAS.')
    print('Atajos de velocidad:', 'SI (motor/src/nativos_personal.inc)' if atajos
          else 'NO: el motor va como el publico')
    print('LiveArea:', 'tus imagenes' if arte else 'la del port (usa --arte para poner las tuyas)')
    print('Logros:', 'SI' if any((datos / 'vsdata/logros').glob('*')) else 'NO (usa --logros)')
    print('Instalalo con VitaShell. No hace falta copiar nada mas a la consola.')


if __name__ == '__main__':
    main()
