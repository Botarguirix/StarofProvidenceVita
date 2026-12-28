# Pruebas

- **PC**: `build/pc/vsrunner work/out/vsdata work/legacyrotp/assets work/save --det 77 --turbo --frames 3500 --hash 100`. Con `VS_BOT=600` juega solo (opciones en `motor/src/bot_pc.cpp`); `--discard-every -20` dibuja 1 de cada 20 pasos; `VS_VAOT=0` usa el intérprete puro.
- **Una optimización vale** si las líneas `hash` son iguales antes y después, y también con `VS_VAOT=0`.
- **Capturas**: `--shot PASO ruta.bmp`; `tools/tira.py` las junta. Borrar las viejas antes de repetir.
- **GML**: `tools/gml.py usos|re|ver` (solo local).
- **Vita3K**: `build/vita3k/emu/Vita3K.exe --frontend sdl build/vita/vsvita.vpk`; ventana con `tools/captura.ps1 -Id PID -Out x.png`. Cerrar solo el PID propio.
- **Vita**: datos en `ux0:data/starofprovidence/{vsdata,game}`. `save/bot.txt` con `VS_BOT 600` juega solo; quitarlo para jugar. Registro en `save/vsrunner.log`.
- **VPK personal** (datos dentro, NO compartir): `python tools/vpk_personal.py "<carpeta del juego>"` (ver [DATA.md](DATA.md)).
- **Sombreadores sueltos**: `ux0:data/starofprovidence/shaders/N.esf` sustituye al del VPK sin reinstalar.
- **Marcas en `save/`**: `profdibujo` (reparto del dibujo), `nodrawskip` (sin saltar cuadros). Quitarlas al acabar.

## Jugador automático (PC: variables de entorno; Vita: líneas en save/bot.txt)
`VS_BOT` pasos por sala · `VS_BOTSALAS` salas por piso · `VS_BOTPISO` pisos a saltar · `VS_BOTMORTAL=1` puede morir · `VS_BOTSALIDA=1` sale por la puerta de piso real (guarda) · `VS_BOTCREA`/`VS_BOTAVISOS` carga de prueba · `VS_BOTFUNDIDO=1` registra el fundido. Script: `work/juega.sh`. No salta ni se mueve mientras hay un fundido (final del juego).
