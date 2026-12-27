# Star of Providence PSVITA

**ULTRA IA VIBECODED!**

[Español](#español) · [English](#english)

![Mapa de controles de PS Vita / PS Vita control map](docs/controls.png)

## Español

Port nativo en estudio: un motor propio que lee **tu copia** de Star of Providence. No es un emulador.

**Versión 1.0.1** · Title ID `STPR00001`. [Descargar el VPK y el conversor](https://github.com/Botarguirix/StarofProvidenceVita/releases).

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
Del [release](https://github.com/Botarguirix/StarofProvidenceVita/releases) descarga `vsvita.vpk` y `conversor-windows.zip`.

1. Descomprime el conversor en tu PC (Windows) y arrastra la carpeta del juego sobre `CONVERTIR.bat`.
2. Copia la carpeta `para_la_vita/ux0/data/starofprovidence` a `ux0:data/` de la Vita.
3. Instala `vsvita.vpk` con VitaShell.

Detalles y logros opcionales en [docs/DATA.md](docs/DATA.md).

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

### Créditos
Star of Providence: Team D-13. Port: VitaSDK, vitaGL, vitaShaRK, libvorbis, zlib, stb. Fuentes del menú MODS con licencia SIL OFL 1.1 (`motor/vita/fuentes/`).

### Documentación
[Roadmap](docs/ROADMAP.md) · [Pruebas](docs/TESTING.md) · [Datos](docs/DATA.md) · [Viabilidad](docs/VIABILIDAD.md)

## English

A native port in progress: a custom runner that reads **your own copy** of Star of Providence (not an emulator). Version **1.0.1**.

**Install:** from [releases](https://github.com/Botarguirix/StarofProvidenceVita/releases) get `vsvita.vpk` and `conversor-windows.zip`; drag your game folder onto `CONVERTIR.bat`, copy `para_la_vita/ux0/data/starofprovidence` to `ux0:data/` on the Vita and install the VPK with VitaShell.

Everything here was written by AI (Claude Opus 5.6 and Claude Sonnet 5.6, Anthropic, using Claude Code); a person directs and tests on real hardware.

**Legal:** this project does not support piracy. You need your own legal copy (Steam App ID 603960, `legacyrotp` branch, Linux data; see the hash above). No game code, assets or text are included, and translated game code is never shared. Fan project, not affiliated with the authors, Valve or Sony.
