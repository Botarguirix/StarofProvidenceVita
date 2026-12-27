Mejoras sobre la 1.0.0 del port nativo de **Star of Providence** a PS Vita: un motor propio que lee **tu copia** del juego. No es un emulador.

> **Versión preliminar: todavía no se ha probado en una PS Vita real.** Solo en PC y en el emulador Vita3K. Si prefieres lo ya probado en consola, usa la [v1.0.0](https://github.com/Botarguirix/StarofProvidenceVita/releases/tag/v1.0.0).

**Proyecto 100 % "vibecoded"**: escrito por IA (Claude Opus 5.6 y Claude Sonnet 5.6, Anthropic, con Claude Code); una persona dirige y prueba en consola.

**Aviso legal:** hace falta tu copia legal (Steam, App ID 603960, rama `legacyrotp`, build 12043418, datos de Linux). El release no incluye nada del juego. No compartas los archivos convertidos. Proyecto de fans, sin relación con los autores, Valve ni Sony.

## Novedades
- Pantalla de carga con el paso, una barra de avance y la versión del juego detectada.
- El enemigo Microcore ya tiene su contorno verde.
- El VPK ya no lee `save/bot.txt`, un archivo de pruebas que hacía jugar solo al juego.
- Corregido el mapa de controles (hablaba de una opción de panel trasero que ya no existe).

## Estado comprobado
- PC: el contorno de Microcore se ve en pantalla.
- Vita3K, con este mismo VPK: arranca con los datos convertidos, pasa la carga y llega a la intro.
- PS Vita real: **sin probar**. Tampoco una partida completa con este VPK.

## Problemas conocidos
- Generar un piso nuevo puede dejar la pantalla parada unos segundos (2,6-4,6 s medidos en una versión anterior).
- Algunos efectos, como los láseres, pueden ralentizar el juego.

## Instalación
**Si ya tienes la 1.0.0:** instala `vsvita.vpk` encima. Los datos y el conversor no cambian.

**Desde cero:**
1. Descomprime `conversor-windows.zip` y arrastra la carpeta del juego sobre `CONVERTIR.bat`.
2. Copia `para_la_vita/ux0/data/starofprovidence` a `ux0:data/` de la Vita.
3. Instala `vsvita.vpk` con VitaShell (hace falta `libshacccg.suprx`).
