# Star of Providence PSVITA

**ULTRA IA VIBECODED!**

[Español](#español) · [English](#english)

![Mapa de controles de PS Vita / PS Vita control map](docs/controls.png)

## Español

Port nativo en estudio: un motor propio que lee **tu copia** de Star of Providence. No es un emulador.

**Versión 1.1.1** · Title ID `STPR00001`. [Descargar el VPK](https://github.com/Botarguirix/StarofProvidenceVita/releases).

### 🤖 Proyecto 100 % "vibecoded"
Todo (código, herramientas, pruebas y documentación) lo ha escrito una IA; la persona dirige, decide y presta su consola. Puede haber errores sin revisar a mano.

| Modelo de IA | Uso |
|---|---|
| **Claude Opus 5.6** (Anthropic) | diseño, código y depuración |
| **Claude Sonnet 5.6** (Anthropic) | código, pruebas en PC y Vita, documentación |

Herramienta: Claude Code.

### ⚠️ Aviso legal
- Este proyecto **no apoya, promueve ni facilita la piratería**. Hace falta tu propia copia legal del juego. No pidas ni compartas sus archivos.
- El repositorio **no incluye el juego** (ni código, gráficos, música, textos ni ejecutable). El motor solo no funciona.
- El código traducido del juego (atajos personales y AOT) **no está aquí** y no se comparte.
- Star of Providence es de sus autores. Proyecto de fans sin ánimo de lucro, sin relación con el estudio, Valve ni Sony. Tener una copia no da permiso para redistribuirla.

### Versión de Steam necesaria
Star of Providence (App ID 603960), rama `legacyrotp` (**build 12043418**), datos de la versión de Linux. Archivo `assets/game.unx`:
11 078 912 bytes, SHA-256 `80b6cddc58a653de52727ded3a5e3afbd3cfe49df4ada578c8f8401528582a86`.

```powershell
Get-FileHash "<ruta>\assets\game.unx" -Algorithm SHA256
```

### Requisitos
PS Vita con HENkaku/Enso, VitaShell y `libshacccg.suprx`. Relojes: medido a 444/222 MHz; subirlos es decisión tuya (más calor y desgaste).

### Instalación
El conversor va dentro del VPK: no hace falta convertir nada en el PC.

1. Instala `vsvita.vpk` (del [release](https://github.com/Botarguirix/StarofProvidenceVita/releases)) con VitaShell.
2. Copia la carpeta `assets` **completa** de tu juego a `ux0:data/starofprovidence/` (debe quedar `ux0:data/starofprovidence/assets/game.unx`).
3. Abre el juego. La primera vez prepara los datos y muestra el avance; no lo cierres. Si se corta, vuelve a abrirlo y empieza de nuevo.

Hacen falta unos 50 MB para `assets` y 40 MB libres más. No borres `assets` después: de ahí salen la música y las salas.

Si ya tienes los datos de una versión anterior, instala el VPK encima y listo. Conversor de PC (opcional, con logros) en [docs/DATA.md](docs/DATA.md).

### Dos formas de tenerlo
| | VPK público | VPK personal |
|---|---|---|
| De dónde sale | `vsvita.vpk` del release | Lo haces tú con `vpk-personal-windows.zip` del release |
| Lleva | Motor, fuentes libres y arte propio; nada del juego | Lo mismo, más los datos de tu copia y, si quieres, logros y tus imágenes |
| En la consola | Copias `assets` y el primer arranque la prepara | Solo se instala |
| Compartir | Sí | **No: contiene el juego** |

**Hacer el tuyo:** descomprime el zip y arrastra la carpeta del juego sobre `VPK_PERSONAL.bat` (Windows y Python 3; sin compilar). Detalles en [docs/DATA.md](docs/DATA.md).

### Comprobado en la Vita (1.1.1, PCH-1101, VPK público)
Intro, menú, MODS, Opciones y dos salas del piso 1, unos seis minutos sin cierres. Sin probar: partida completa, jefes, otros pisos y modo vertical con esta versión. El VPK personal hecho con el zip también se probó ahí: arranca sin copiar nada más, carga, menú, logros y dos salas del piso 1, unos seis minutos sin cierres.

### Controles
| Botón | Acción |
|---|---|
| Cruceta / stick izquierdo | Moverse |
| X | Confirmar |
| ○ | Atrás en menús |
| Stick derecho | Apuntar y disparar solo |
| R | Disparar |
| △ | Mapa |
| L | Dash |
| □ | Bomba |
| START | Pausa |
| SELECT | Menú MODS (fuente, tamaño del texto, pantalla horizontal o vertical, partículas pocas o todas) |

En vertical la cruceta y los botones △ ○ ✕ □ se giran con la imagen (START, SELECT, L y R no cambian).

Los logros también están en las opciones del juego (menú principal y pausa). En vertical se giran la imagen, la cruceta y los sticks.


### Compilar
El mapa de controles se genera con `python tools/make_controls.py`.

Con VitaSDK:

```bash
cmake -S motor -B build/vita -G Ninja -DCMAKE_TOOLCHAIN_FILE=$VITASDK/share/vita.toolchain.cmake -DVS_PUBLICO=ON
cmake --build build/vita
```

VPK personal desde el código (no se comparte): `python tools/vpk_personal.py "<carpeta del juego>"`. Detalles en [docs/DATA.md](docs/DATA.md).

### Créditos
Star of Providence: Team D-13. Port: VitaSDK, vitaGL, vitaShaRK, libvorbis, zlib, stb. Fuentes del menú MODS con licencia SIL OFL 1.1 (`motor/vita/fuentes/`).

### Documentación
[Roadmap](docs/ROADMAP.md) · [Pruebas](docs/TESTING.md) · [Datos](docs/DATA.md) · [Viabilidad](docs/VIABILIDAD.md)

## English

A native port in progress: a custom runner that reads **your own copy** of Star of Providence (not an emulator). Version **1.1.1**.

**Install:** from [releases](https://github.com/Botarguirix/StarofProvidenceVita/releases) get `vsvita.vpk` and install it with VitaShell, then copy the **whole** `assets` folder of your game to `ux0:data/starofprovidence/` (so that `ux0:data/starofprovidence/assets/game.unx` exists) and start the game. The converter is built into the VPK: the first boot prepares the data on the console, no PC conversion needed. Keep `assets` afterwards (music and rooms are read from it). Upgrading: just install the VPK over the old one. The Windows converter is optional (it also adds the achievements list).

**Personal VPK (optional):** `vpk-personal-windows.zip` puts the data from your own copy inside the public VPK, so nothing else has to be copied to the console. Unzip it and drop the game folder onto `VPK_PERSONAL.bat` (Windows and Python 3, no compiling). The result contains the game: **do not share it**. Tested briefly on a real PS Vita (menus, achievements and two first-floor rooms, about six minutes, no crashes).

Everything here was written by AI (Claude Opus 5.6 and Claude Sonnet 5.6, Anthropic, using Claude Code); a person directs and tests on real hardware.

**Legal:** this project does not support piracy. You need your own legal copy (Steam App ID 603960, `legacyrotp` branch, Linux data; see the hash above). No game code, assets or text are included, and translated game code is never shared. Fan project, not affiliated with the authors, Valve or Sony.
