**El conversor ya va dentro del VPK.** Copias la carpeta `assets` de tu juego a la Vita y el primer arranque prepara los datos: no hace falta convertir nada en el PC.

> **Versión estable, probada en una PS Vita real** (PCH-1101). En combate puede bajar de 60 fps: mira «Problemas conocidos».

Port nativo de **Star of Providence** a PS Vita: un motor propio que lee **tu copia** del juego. No es un emulador.

**Proyecto 100 % "vibecoded"**: escrito por IA (Claude Opus 5.6 y Claude Sonnet 5.6, Anthropic, con Claude Code); una persona dirige y prueba en consola.

**Aviso legal:** hace falta tu copia legal (Steam, App ID 603960, rama `legacyrotp`, build 12043418, datos de Linux). El release no incluye nada del juego. No compartas los archivos convertidos. Proyecto de fans, sin relación con los autores, Valve ni Sony.

## Instalación
1. Instala `vsvita.vpk` con VitaShell (hace falta `libshacccg.suprx`).
2. Copia la carpeta `assets` **completa** del juego a `ux0:data/starofprovidence/`. Debe quedar `ux0:data/starofprovidence/assets/game.unx`.
3. Abre el juego y espera a que termine de preparar los datos (solo la primera vez).

Hacen falta unos 50 MB para `assets` y 40 MB libres más. No borres `assets` después: de ahí salen la música y las salas.

**Si ya tienes una versión anterior:** instala el VPK encima. Tus datos y partidas siguen valiendo.

`conversor-windows.zip` es **opcional**: hace la conversión en el PC y añade la lista de logros.

`vpk-personal-windows.zip` es **opcional**: hace tu **VPK personal**, con los datos de tu copia ya dentro, para no copiar nada más a la consola. Descomprímelo y arrastra la carpeta del juego sobre `VPK_PERSONAL.bat` (Windows y Python 3; no hay que compilar). Admite tus imágenes para la LiveArea y al acabar dice qué lleva. **Ese VPK contiene el juego: no lo compartas.** Probado en una PS Vita real: arranca sin copiar nada más, menú, logros y dos salas del piso 1, unos seis minutos sin cierres.

## Novedades de la 1.1.1
- **Las balas que salían de la pantalla no se borraban** y se iban acumulando: una pausa larga acababa a 30 fps. Ahora se borran, como en el juego original. Estaba en todas las versiones anteriores.
- **Las fuentes alternativas ya se leen**: se escalan al tamaño de la original.
- MODS muestra la posición de la fuente («Original 1/20»), para encontrar la original.
- El botón de logros de Opciones queda centrado con cualquier fuente.
- Las salas con muchos bloques móviles cuestan alrededor de un 12 % menos de cálculo. Siguen sin ir a 60 fps fijos.

## Estado comprobado
- PS Vita real (PCH-1101, este mismo VPK): intro, menú, MODS, Opciones, dos minutos y medio en pausa (60 fps, sin acumular balas) y dos salas del piso 1, una con enemigos, unos seis minutos en total, sin cierres.
- PC: partidas automáticas empezando en cinco pisos distintos, sin errores.
- La conversión de datos no cambia desde la 1.1.0, donde se probó en consola desde cero. No se ha repetido con esta versión.
- **Sin probar en consola con esta versión:** una partida completa, los jefes, los pisos siguientes, algunas de las fuentes alternativas, los diálogos con ellas y el modo vertical.

## Problemas conocidos
- Generar un piso nuevo puede dejar la pantalla parada unos segundos (2,6-4,6 s medidos en una versión anterior).
- **En salas con combate puede ir a unos 45-50 fps** en vez de 60, y el juego se nota algo más lento (medido en el piso 1). La intro y las salas tranquilas van a 60.
- Algunos efectos, como los láseres, pueden ralentizar el juego.
