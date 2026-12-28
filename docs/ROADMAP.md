# Star of Providence PS Vita: ROADMAP

Actualizado: 27-12-2026. Reglas comunes: `D:\Proyectos\_VitaComun`. Viabilidad: [VIABILIDAD.md](VIABILIDAD.md).

**Leyenda:** ✅ visto en la Vita · 🖥️ hecho solo en PC · 🟡 hecho sin verificar · ⬜ sin empezar

## Decisiones tomadas
- 22-12-2026 (usuario): se porta la rama **`legacyrotp`** (GMS 2, bytecode 17, «Monolith: Relics of the Past»).

## Fase 0 · Viabilidad
- 🖥️ Motor, tamaño del código, recursos y huellas SHA-256. Ramas `legacy` y `legacyrotp` con bytecode, copiadas en `work/`.

## Fase 1 · Prueba decisiva en PC
- 🖥️ Conversor de datos (`vsconv`): sprites, objetos, sonidos, 19 shaders y las 2 líneas de tiempo.
- 🖥️ Motor propio, copia del de Sea Salt: 750 funciones, ninguna sin implementar (`fn_sop.cpp`).
- 🖥️ Introducción, título, menú, tutorial, base, partida, pisos 1 a 8, muerte, puntuación y vuelta a empezar.
- 🖥️ Música y efectos (medido el sonido de salida; nadie lo ha escuchado todavía).
- 🖥️ Mismas huellas con el ejecutor rápido y con el intérprete (23-12: 1.500 pasos desde el piso 4, tras los últimos cambios; antes, hasta 5.000 en los pisos 3 y 5).
- ⬜ Comparar con el juego original de Steam: generación por semilla (el motor usa otro generador de números al azar), colores y ritmo.

### Fallos del motor encontrados aquí
| Fallo | Efecto en el juego | Estado |
|---|---|---|
| Un `with` sin destinatarios dentro de otro `with` cerraba el de fuera (3 copias: `vm.cpp`, `vaot.cpp`, `vsaot.cpp`) | Los golpes no quitaban vida | 🖥️ arreglado |
| Lo creado a mitad de un paso no recibía las fases siguientes de ese paso | Pantalla roja para siempre al morir | 🖥️ arreglado (solo Studio 2) |
| Faltaban las líneas de tiempo (`timeline_*`) | Las salas no se construían | 🖥️ arreglado |
| La GPU de la Vita da 0,9999 en vez de 1,0 y el sombreador compara colores exactos | Suelo blanco en combate | ✅ arreglado (`fn_momo.cpp`, solo Vita) |
| El filtro CRT se calculaba por píxel aunque estuviera apagado | 30-34 fps en todo el juego | ✅ arreglado: solo se calcula si se enciende |
| Faltaban `gravity`, `gravity_direction`, `delta_time` y la fecha | Restos sin caer y reloj de partida parado | 🖥️ arreglado |

El motor de Sea Salt tiene el primero (código comprobado; sin mirar si allí se nota). No se ha tocado ese proyecto.

## Fase 2 · Consola
- 🖥️ Vita3K con estado propio en `build/vita3k` (OpenGL, continuous 4713): arranca, título, base y paso a la partida. Los fps de ahí no valen (PC al 100 %).
- ✅ VPK de 2,4 MB sin datos del juego: icono y LiveArea propios, mapeo de botones, 960×544. Instala y arranca en la Vita; los botones con las manos, sin probar.
- ✅ Primera medida (23-12-2026, PCH-1101, FW 3.65, CPU 444 / GPU 222 MHz, jugador automático, piso 2):
  - Antes: 30-34 fps dibujados. Después: 60 fps (290-300 cuadros cada 5 s), 4-9 ms de trabajo por cuadro.
  - Memoria: heap ~29 MB, texturas 16,9 MB, VRAM libre 67 MB.
  - VPK definitivo del día (`sop-p4`), 110 s hasta el piso 7 con hasta 482 instancias: 57-60 pasos por segundo, 10-14 ms de trabajo; en los tramos más cargados se dibujan 42-50 cuadros por segundo. Sin cierres.
  - Tirones con `sop-p4`: generar un piso 2,6-4,6 s (pantalla parada) y entrar en una sala nueva 140-175 ms. Arreglados en `sop-p5`:
  - ✅ Visto en la Vita (`sop-p5`, 23-12, jugador automático, pisos 2-7, sin cierres): generar un piso 185-263 ms; entrar en una sala nueva 26-42 ms. Primer arranque sin partida guardada: bien. Queda: 25-27 ms por paso unos 25 pasos seguidos en el piso 6 con `obj_destroyer` y sus avisos (`obj_warningflash`), y el resto de la entrada a un piso.
  - ✅ Visto en la Vita (`sop-p6`, 23-12, jugador automático, pisos 6-8, ~100 s, sin cierres): ningún paso de 20 ms o más fuera de las entradas a piso (con `sop-p5`, 24); el dibujo se mantiene casi siempre en 55-60 cuadros. Entrar en un piso 182-276 ms.
  - 🖥️ Cómo: la línea de aviso de disparo (`obj_warningshot`) va en nativo (`fn_momo.cpp`, `avisoNativo`; `VS_SINAVISOS=1` o `save/sinavisos` = GML original). El GML quitaba y ponía la máscara de todos los suelos 6 veces por paso y aviso. PC, lógica media con 12 avisos añadidos: 0,89 → 0,46 ms (sin avisos 0,21-0,26); 800 huellas iguales. 
  - 🖥️ Cómo: por cada habitación el juego releía entero un fichero de cientos de salas (~165.000 lecturas de línea por piso). Los `.roo` se quedan leídos y con índice, y `pregenerate_layout` va en nativo (`fn_momo.cpp`, `pregenNativo`; `VS_SINPREGEN=1` o `save/sinpregen` = GML original). PC: 130 → 4-8 ms por piso; 750 huellas iguales (semillas 1, 2 y 3; pisos y salas). Vita3K: arranca y pasa 5 pisos, 6.832 → 40-116 ms (el emulador no vale para medir la consola; OpenGL no arrancaba en el PC y se usó Vulkan).

### Botones (los de serie del juego, sin cambiar)
Palanca izquierda mover · palanca derecha apuntar y disparar · L esquivar · R bomba · △ mapa · □ disparo · ✕ confirmar · START pausa · SELECT menú MODS.

## Fase 3 · Juego completo
- ⬜ Filtro CRT encendido (sin medir), jefes uno a uno, guardado y continuar, menú MODS con fuentes, táctil, partida completa del usuario.
- ⬜ Quitar lo que queda propio de Sea Salt en MODS (criaturas, oro, barreras).
- 🖥️ `gpu_set_fog` (25-12; contorno verde de `obj_microcore`): dibuja la silueta en el color pedido y respeta la transparencia. Visto en PC con el enemigo en pantalla (27-12). En Vita3K, 50 s con él y sin él: sin cierres ni diferencia de ritmo. ⬜ Sin probar en la Vita (usa el combinador de vitaGL).

## Fase 4 · Publicación
- ⬜ Convertidor en PC; ningún dato ni código del juego en el repositorio.

## Recorrido con el jugador automático (23-12-2026) · 🖥️ solo PC
- 🖥️ Cuatro partidas largas sin cierres (139 salas, hasta el piso 10). Morir → puntuación → partida nueva: bien.
- 🖥️ Final del juego completo: jefe final → pantalla final → puntuación → desbloquea la nave PULSAR → partida nueva.
- 🖥️ Guardar y continuar: tras salir por la puerta de piso, cerrar y abrir retoma en el mismo piso.
- 🟡 Jefes de los pisos intermedios: el piloto no los registró; sin verificar. Menú de pausa (guardar y salir, reiniciar), MODS, otras naves: sin probar.
- 🟡 Una captura salió en blanco y negro puro al rato de cambiar de piso (¿efecto del juego o falta de shaders en el PC?): sin revisar.
- Avisos vistos: `key` (init_saves), `xpos`/`ypos` (map_gen en el hub), división por cero en `obj_item_Other_23`; ninguno rompe la partida.
- ✅ Repetido en la Vita con `sop-p7` (ver abajo).

## Recorrido en la Vita (23-12-2026, `sop-p7`, PCH-1101)
- ✅ Vita (por el registro; las pantallas finales no se capturaron): partida completa → rm_end → puntuación → desbloqueo → partida nueva, y siguió jugando.
- ✅ Vita: tres salidas de piso reales crean `gamesave.d13`; cerrar, abrir y continuar retoma en el piso 4.
- ✅ Vita: en la partida larga, 96,5 % de los frames ≤17,5 ms y 1,3 % >25 ms; memoria estable (VRAM libre 67 MB).
- 🟡 Entrada de piso/carga de partida: tirones de 299-417 ms (sop-p6 midió 182-276 ms en pisos 6-8): por revisar.
- 🟡 El reloj de la consola no se anotó en este turno.

## Parones al salir de piso y al cargar (23-12-2026)
- Causa 1 (registro de la Vita): la salida de piso real gasta 0,11-0,13 s en guardar la partida (escribir, releer y reescribir la tarjeta esperando) y la carga de partida otro tanto.
- 🖥️ Cambio: las escrituras van en segundo plano y la lectura ve lo pendiente; logros.ini se lee al arrancar. PC: 19-325 ms → ~1 ms, mismas huellas (75+60) y partida guardada idéntica.
- ✅ Vita `sop-p8` (444/222 MHz): la parte del guardado baja de 117-141 ms a 17-23 ms; fotograma de salida de piso 332-407 → 251-350 ms; continuar 417 → 345 ms; retoma en el piso 4. Mapas no sembrados: la comparación tiene ruido.
- ⬜ Causa 2: entrada de piso 160-275 ms (generación). Desglose (`perfverbose`): funciones del motor ~90-115 ms repartidas (`instance_create_depth` ~30, `instance_exists` 16-33); el resto es código del juego. Siguiente: perfil `-DVS_PERFIL=ON`.
- 🟡 En `sop-p8`, «crear instancias» subió de ~20 a 50-70 ms al salir de piso: sin explicar (¿escritura en segundo plano o mapa distinto?).

## Scripts en nativo y menú MODS (23-12-2026)
- 🖥️ AOT (`vsaot`, solo VPK personal): 6218 de 6220 scripts. Huellas iguales que interpretando: guardar/continuar 75+60 completas; tres recorridos de pisos 72/90/93 (cortados por tiempo).
- 🎮 Vita (PCH-1001, 444/222 MHz), `sop-p8` contra `sop-p10` (nativo): la salida de piso NO mejora. Sin nativo 287–589 ms (12 salidas, dos pasadas del mismo binario);
  nativo 250–426 ms (6 salidas). Continuar: 349/330 → 272 ms (una muestra). Lógica media jugando 5,0 → 4,4 ms. RAM libre 117 → 87 MB. Sin cuelgues en ~2 min de juego.
  Los pisos del piloto no son idénticos entre pasadas. **Decidido: desactivado por defecto** (`VS_AOT=OFF`; se activa con `-DVS_AOT=ON`). `sop-p9` no valía como nativo: llevaba el eboot viejo (ahora `vpk_personal.py` lo comprueba).
- 🖥️ MODS (SELECT): Fuente (original, 4 del sistema, 15 TTF), tamaño del texto, panel trasero. Quitadas opciones de otro juego. ⬜ Vita.
- Los atajos escritos a mano pasan a `motor/src/nativos_personal.inc` (fuera del repositorio).

## Prueba a mano y pedidos del usuario (23-12-2026)
- 🎮 Vita (PCH-1001, `sop-p11`, jugado por el usuario): sigue habiendo tramos lentos que atribuye a láseres y efectos. En el registro son de **dibujo**, no de lógica: lógica 2-4 ms, dibujo 13-68 ms de media (picos ~100 ms), 6-9 llamadas de dibujo, GPU casi sin espera; audio sin cortes.
- 🖥️ Un `obj_laser` solo cuesta ~0,2 ms en PC: no explica esas cifras. ⬜ Medir en la Vita con `save/prof` mientras se juega con láseres.
- 🖥️ Controles adaptados: R dispara, □ bomba, L dash, △ mapa, stick derecho apunta y dispara solo; panel trasero apagado de serie.
- 🖥️ Logros: 52 con nombre, texto e icono de Steam (`tools/logros_iconos.py`, solo VPK personal). Botón «logros/achievements» en las opciones del juego (menú principal y pausa) y lista también en MODS.
- 🖥️ Resolución fija: ventana 960×544 y quitadas «mode» y «resolution» del menú de vídeo.
- 🖥️ Modo vertical (MODS > Pantalla): cruceta abajo o arriba; gira imagen, menús, cruceta y sticks. El juego pasa de 450×544 a 544×657.
- 🖥️ La fuente original no tiene mayúsculas: el texto de los menús del port se pasa a minúsculas con ella.
- 🎮 Vita (PCH-1000, FW 3.74, 444/222 MHz), `sop-p13` manejado desde el PC: botón de logros y lista (52, con iconos), menú de vídeo sin «mode»/«resolution» y modo vertical (menú, título y partida) funcionan.
- 🎮 `save/prof` frena mucho: menú de vídeo 23 en vez de 60, primera sala 18 en vez de 60. No medir FPS con él puesto.
- 🎮 `sop-p14`: al elegir vertical el cursor ya no salta una fila. Partida en horizontal y vertical a 60 en la primera sala.
- 🎮 142 `obj_laser` creados por la prueba (uno cada 5 frames) en la primera sala: sigue a 60 (peor frame 17 ms). **No reproduce** la lentitud del usuario; ⬜ falta medir con el arma láser de verdad en una sala con enemigos.
- ⚠️ Un `obj_laser` sin velocidad cuelga el juego (su Draw no termina); el comando de prueba `crear` ya le pone velocidad. El arma real se la pone siempre, según el juego original.
- 🖥️ Menús del port (MODS, logros y aviso de logro) dibujados como los del juego, en su marco y con su fuente. Quitados TRUCOS, el panel trasero y la lista de logros de MODS.
- 🖥️ MODS > particles «few» (de serie): tope a las instancias de 19 objetos de adorno (rayo, sangre, estelas, chispas).
- 🎮 (PCH-1000, 444/222 MHz, `sop-p15`) 8118 partículas de adorno creadas por la prueba en la primera sala: 60 con «few» y también con «all». La prueba **no muestra mejora**; la lentitud del usuario sigue sin reproducirse. Menús nuevos sin ver en la Vita (la captura no funcionaba).

## Versión 1.0.0 (24-12-2026, pedida por el usuario)
- 🖥️ Menú MODS solo con fuente, tamaño del texto, pantalla y partículas. Quitados el menú de trucos, el modo dios y los saltos de sala; el build público ignora los archivos de prueba de `save/`.
- 🖥️ Vertical: además de la cruceta y los sticks, △ ○ ✕ □ y sus iconos se giran según hacia dónde se gire la consola. START, SELECT, L y R no cambian.
- 🖥️ Conversor para usuarios (`tools/convertir/CONVERTIR.bat` + `vsconv.exe`): sus datos salen iguales byte a byte que los usados hasta ahora; ahora también saca los sombreadores.
- ⬜ Conocido: el VPK público no lleva los atajos personales, así que generar un piso puede tardar segundos (2,6-4,6 s medidos antes de esos atajos, `sop-p4`).
- ⬜ Conocido: la lentitud con láseres que vio el usuario sigue sin reproducirse.
- ✅ VPK público 1.0.0 visto en la Vita (PCH-1001, 444/222 MHz, por registro y ajustes guardados, sin capturas): arranca con los datos del conversor, intro y primera sala a 60, menú MODS, y vertical en los dos sentidos con los botones girados. Sin probar en este VPK: partida completa y generación de pisos.

## LiveArea y pantalla de carga (25-12-2026, imágenes del usuario)
- 🖥️ VPK personal (`sop-p18`): burbuja, fondo, botón Iniciar (el PNG del logo con fondo transparente), imagen de arranque y pantalla de carga con barra y versión (`Steam legacyrotp (build 12043418)`, por el tamaño de `game.vsd`). Norma: VitaComun 26.
- 🖥️ Arte en `motor/vita/sce_sys_personal/` (`tools/make_livearea_personal.py`), fuera de git y del VPK público; este lleva arte propio y la carga sobre un degradado.
- ⬜ Sin ver en la Vita. Los tramos de la barra no están repartidos según tiempos medidos.
- ⬜ Falta de la norma 26: pantalla inicial con volumen e idioma.

## Versión 1.0.1 (27-12-2026, pedida por el usuario)
- 🖥️ Lleva lo hecho desde la 1.0.0: niebla de `obj_microcore` y pantalla de carga (en el VPK público, sobre un degradado y con la versión del juego).
- 🖥️ `save/bot.txt` se leía también en el VPK público, aunque la 1.0.0 decía ignorar los archivos de prueba. Ahora no se lee.
- 🖥️ El mapa de controles decía que el panel trasero se activa en MODS; esa opción ya no existe.
- 🖥️ VPK público en Vita3K: arranca con los datos del conversor, pasa la carga y llega a la intro. Sin capturas (la ventana sale en blanco).
- Se publicó como preliminar; la sustituye la 1.1.0.

## Versión 1.1.0 (27-12-2026, pedida por el usuario): el conversor va dentro del VPK
- 🖥️ Como Shotgun King: se copia la carpeta `assets` original a `ux0:data/starofprovidence/` y el primer arranque la convierte (`runConversion`, `main_vita.cpp`), con versión, espacio y avance en la pantalla de carga.
- 🖥️ Las texturas se decodifican por franjas (`PngFilas`, `convert.cpp`): con stb, la de 4096×4096 pedía ~128 MB y fallaba con el heap de 130 MB.
- 🖥️ Vita3K, mismo VPK: conversión desde cero, reanudada tras un corte real y con una textura corrupta: datos idénticos byte a byte a los del PC, y llega a la intro. Con otra versión de `game.unx` o sin datos, se para sin convertir. Con datos de la 1.0.x, no reconvierte.
- 🎮 Vita (PCH-1101, 444/222 MHz, 27-12): conversión desde cero en unos 18 s y 90 archivos idénticos a los del PC. Pantallas de conversión y de carga vistas. Parte del tutorial y del piso 1, unos 20 min, sin cierres. **Marcada como estable.**
- 🎮 Rendimiento: intro, base y tutorial a 60. Primera sala con combate del piso 1 (unas 250 instancias): 45-50 fps, lógica 13-15 ms y dibujo 6,5 ms por cuadro. Igual en el VPK público y en el personal (`sop-p19`, sin AOT). La 1.0.0 solo se midió en la primera sala: no se sabe si es anterior.
- ⬜ Bajar el coste de la lógica en combate. ⬜ Partida completa, jefes y Microcore en la Vita.
- ⬜ La lista de logros sigue necesitando el conversor de PC (sale de la página de Steam).

## Versión 1.1.1 (27-12-2026, pedida por el usuario)
- 🖥️ Evento «fuera de la vista 0» (Other 40), que faltaba: lo usan 16 objetos, y sin él las balas de la pausa no se borraban (Vita: 891 instancias y 29 fps en unos 2 min). En el PC, pausa de 2000 frames: de 236 a 533 instancias antes, ~190 estables ahora. `VS_SINFUERAVISTA=1`: como antes.
- 🎮 Fuentes 2-5 y las Jersey, legibles en menús; Jersey 15 también en partida. «Original 1/20» en MODS y botón de logros centrado.
- 🎮 Sala forzada de 20 bloques móviles: lógica de 10,76 a 9,45 ms de mediana (unas 320 instancias). Sigue sin 60 fijos.
- 🖥️ Quitando el arreglo de las balas, estados idénticos al motor de la 1.1.0 (5 partidas de 5000 frames).
- 🎮 Vita (PCH-1101, este VPK, 28-12): 2,5 min en pausa con unas 79 instancias y a 60 fps; menú, MODS, Opciones y dos salas del piso 1, unos 6 min, sin cierres. En combate, a 60 salvo tirones sueltos (hasta 37 ms).
- ⬜ Partida completa, jefes, diálogos con fuentes alternativas y vertical en la Vita.

## Herramienta del VPK personal (28-12-2026, norma común de los ports)
- 🖥️ `python tools/vpk_personal.py "<carpeta del juego>"`: comprueba el SHA-256, convierte, compila y mete los datos en `build/personal/` (fuera de git). Antes solo servía en el PC del autor. Al acabar dice si entraron los atajos, las imágenes propias y los logros.
- 🖥️ Ejecutada entera en un clon limpio (sin atajos ni imágenes) y en la carpeta del autor (con ellos y con `--logros`). Los datos comunes con el VPK personal anterior (`sop-p19`) son idénticos. Con otra versión del juego o sin `game.unx`, se para.
- 🖥️ `vpk-personal-windows.zip` para el release (`VPK_PERSONAL.bat`): parte del VPK público, sin compilar. Probado descomprimido en una carpeta con espacios y sin VitaSDK: el VPK es el público más los datos (`eboot.bin` idéntico); con una carpeta `imagenes`, cambian solo las de la LiveArea y la de carga.
- 🎮 Vita (PCH-1101, 28-12), VPK hecho con ese zip, con imágenes y logros: se instala y arranca solo con sus datos (con `vsdata` y `assets` de `ux0:` apartados). Pantalla de carga con la imagen propia, menú, 52 logros con iconos, base, dos salas del piso 1, muerte y puntuación. Unos 6 min, sin cierres; a 60 salvo tirones sueltos (hasta 49 ms; 95 al entrar) y uno de 0,96 s en la partida, que puede ser al generar el piso.
- ⬜ La LiveArea no se vio en pantalla. El VPK compilado con los atajos no se ha probado en la Vita. Sin probar: Linux y un PC sin Python o sin Pillow.
