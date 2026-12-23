# Datos del juego

Hace falta tu copia de Steam de Star of Providence, rama `legacyrotp`, versión de Linux (`assets/`: `game.unx`, `*.roo` y los `*.ogg`).

El motor no lee esos archivos tal cual: la herramienta de PC `vsconv` (`motor/tools/vsconv.cpp`) los convierte a la carpeta `vsdata`.
La consola lee `ux0:data/starofprovidence/`.

⬜ Pendiente: un conversor sencillo para usuarios. Nada convertido se sube ni se comparte.
