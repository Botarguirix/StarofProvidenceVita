# Datos del juego

Hace falta tu copia de Steam de Star of Providence, rama `legacyrotp`, versión de Linux (`assets/game.unx`, 11 078 912 bytes,
SHA-256 `80b6cddc58a653de52727ded3a5e3afbd3cfe49df4ada578c8f8401528582a86`).

## Conversor dentro del VPK (recomendado)

Copia la carpeta `assets` completa del juego a `ux0:data/starofprovidence/` (vale también con el nombre `game`). En el primer arranque
la consola comprueba la versión (tamaño y CRC-32 de `game.unx`) y el espacio, y crea `vsdata/`. La música y las salas se leen de la
carpeta copiada. Si se corta, el siguiente arranque repite la conversión (marca `vsdata/convirtiendo`). `save/` no se toca. Los datos
salen iguales byte a byte que los del conversor de PC.

## Conversor de PC (opcional, Windows 64 bits)

`conversor-windows.zip` del release: arrastra la carpeta del juego sobre `CONVERTIR.bat`. Comprueba la versión y deja en
`para_la_vita/ux0/data/starofprovidence/`:

| Carpeta | Contenido |
|---|---|
| `vsdata/` | datos convertidos (`game.vsd`, texturas, sonidos, sombreadores) |
| `game/` | música, sonidos y salas (`*.ogg`, `*.roo`) copiados tal cual |

Copia esa carpeta a `ux0:data/` de la Vita. No descarga el juego ni envía nada. Nada convertido se sube ni se comparte.

**Logros (opcional):** con Python 3 y Pillow (`python -m pip install pillow`) baja los nombres e iconos de la página pública de
logros de Steam a `vsdata/logros/`. Sin eso el juego funciona, pero sin lista de logros.

## VPK personal (opcional): los datos dentro del VPK

**Sin compilar (Windows y Python 3):** `vpk-personal-windows.zip` del release. Arrastra la carpeta del juego sobre `VPK_PERSONAL.bat`: comprueba
la versión, convierte los datos y los mete en el VPK público. Con Pillow añade los logros y, si hay una carpeta `imagenes`, tus imágenes.

**Desde el código:** con VitaSDK (y vitaGL), CMake, Ninja y un compilador de C++ con zlib en el PC:

```bash
python tools/vpk_personal.py "<carpeta del juego>"
```

Comprueba el SHA-256 de `game.unx`, convierte los datos, compila y deja `build/personal/StarOfProvidence-personal.vpk`, que no necesita
copiar nada más a la consola. `--arte` pone tus imágenes en la LiveArea y `--logros` añade la lista de logros. Al acabar dice qué lleva.
**Ese VPK contiene el juego: no se comparte.** Los atajos de velocidad del autor reescriben código del juego y no están en el
repositorio; sin ellos el motor va como el público.

El código está en `motor/src/convert*.cpp` y `motor/tools/vsconv.cpp`; el `.bat` en `tools/convertir/`.
