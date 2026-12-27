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

## Novedades
- Conversor incluido en el VPK, con comprobación de la versión y del espacio libre, barra de avance y recuperación si se corta.
- Incluye lo de la 1.0.1: pantalla de carga, contorno verde de Microcore y el VPK ya no lee `save/bot.txt`.

## Estado comprobado
- Vita3K, con este mismo VPK: conversión desde cero y tras un corte, con datos idénticos a los del conversor de PC, hasta la intro.
- PS Vita real (PCH-1101, este mismo VPK): conversión desde cero en unos 18 segundos, con datos idénticos a los del conversor de PC. Intro, menú, parte del tutorial y combate en el piso 1, unos 20 minutos en total, sin cierres.
- **Sin probar en consola con esta versión:** una partida completa, los jefes, los pisos siguientes y el contorno de Microcore.

## Problemas conocidos
- Generar un piso nuevo puede dejar la pantalla parada unos segundos (2,6-4,6 s medidos en una versión anterior).
- **En salas con combate puede ir a unos 45-50 fps** en vez de 60, y el juego se nota algo más lento (medido en el piso 1). La intro y las salas tranquilas van a 60.
- Algunos efectos, como los láseres, pueden ralentizar el juego.
