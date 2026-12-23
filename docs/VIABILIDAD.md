# Star of Providence en PS Vita: viabilidad

Fecha: 22-12-2026. Solo análisis en PC: **nada se ha ejecutado, ni en Vita3K ni en la Vita.**
Leyenda: 🖥️ medido en PC · ⚠️ estimación.

## Veredicto: las dos versiones antiguas son viables; la actual, posible con riesgo alto

Las ramas `legacy` y `legacyrotp` de Linux **traen bytecode** y encajan con el motor propio ya usado en otros ports. La versión actual es YYC x64 y exige un traductor nuevo.

## Rama `legacy` (build 11995386, Linux) 🖥️

| Dato | Valor |
|---|---|
| Archivo | `game.unx`, 5 373 398 bytes, SHA-256 `96c51220cc38695bef7dba23874b490c3152afa32404e0f536f0f6b6023975df` |
| Motor | GameMaker Studio 1.4.1804, **bytecode 16** (nombre interno: Monolith) |
| Código | 1,6 MiB, 2582 bloques, 304 scripts, 566 objetos |
| Salas | 11, a 60 pasos/s; la de juego mide 4800×4800; ventana 240×290 |
| Texturas | 4096×4096 y 1024×2048: ⚠️ 18 MiB en DXT5, sin partir nada |
| Shaders | 14 (la actual, 69) |
| Funciones integradas | 250. Su nombre no aparece en el motor de Sea Salt en 57 casos y en el de Aquatic en 74. Es una búsqueda por nombre: que aparezca no prueba que esté completa |

La actual tiene 1586 objetos con código: la antigua lleva bastante menos contenido.
Riesgos: velocidad con muchas balas en pantalla y el dibujo en vertical en 960×544. Sin medir.

## Rama `legacyrotp` (build 12043418, Linux) 🖥️

| Dato | Valor |
|---|---|
| Archivo | `game.unx`, 11 078 912 bytes, SHA-256 `80b6cddc58a653de52727ded3a5e3afbd3cfe49df4ada578c8f8401528582a86` |
| Motor | GameMaker Studio 2, **bytecode 17** (el mismo número que Sea Salt) |
| Código | 3,8 MiB, 6220 bloques, 814 scripts, 1014 objetos |
| Texturas | 4096×4096 y 512×1024: ⚠️ 16,5 MiB en DXT5, sin partir nada |
| Shaders | 19 |
| Funciones integradas | 349; 120 sin nombre en el motor de Sea Salt |
| Contenido | 997 de sus 1014 objetos siguen en la actual, que tiene 1586 |

`work/legacyrotp` lleva algún resto de `legacy` (p. ej. `runner`), porque Steam mezcló las dos descargas en una carpeta. El juego no los usa: `run.sh` lanza `Monolith` y el código cita `rooms/`.

## Copia analizada

| Dato | Valor |
|---|---|
| Steam | App 603960, build 26855150, depot 603961, manifiesto 6352451917267617835 |
| `data.win` | 13 598 648 bytes, SHA-256 `00249821f16e982699bd5cc9cb33ba193f8adfea0a0da941d643c9f15f259c4e` |
| `.exe` | 126 324 224 bytes, SHA-256 `b23b454ab06c1a4fa3399a0564b26b90b2381e3a21d1ac445c846fda51765690` |

## Qué es 🖥️

| Dato | Valor | Consecuencia |
|---|---|---|
| Motor | GameMaker moderno (bytecode 17 en la cabecera), **YYC de 64 bits**, sin chunk `CODE` | No se puede interpretar |
| Nombres | 10 827 `gml_*` con dirección en el `.exe` | Se sabe qué función es cada una |
| Código del juego | **40,6 MiB** x64: objetos 30,0 · scripts 10,3 | 4 veces Luna Nights, la mitad que Rivals |
| Función mayor | `obj_pure_Step_0`, 861 KiB | Hay que trocearla |
| Objetos / sprites / salas / shaders | 1615 / 2630 / 15 / 69 | Los shaders son mucho trabajo |
| Ventana declarada | 240×290 | Vertical: decidir escala en 960×544 |
| Texturas | 98 páginas, una de 8192×8192; 260 MiB RGBA, ⚠️ 65 MiB en DXT5 | Partir la página grande (máximo 4096) |
| Otros | Salas en `rooms/*.roo`, textos en CSV, fuentes TTF sueltas | Se leen tal cual |

## Tamaño del código en la Vita 🖥️

Muestras de 4 a 24 KiB, gcc `-Os -mthumb`. Son pocas: la cifra total es ⚠️.

| Traductor | ARM / x64 | Total ⚠️ |
|---|---|---|
| `x64c.py` de Carrion tal cual | ×5,4 a ×5,9 | ~230 MiB: **no cabe** |
| Cota optimista: sin guardar registros para el GC de .NET y con 4 parámetros | ×1,45 a ×1,53 | ~60 MiB |

La cota solo mide tamaño: ese código **no es correcto**. Rivals ocupa 62,9 MiB y corre en consola.

## Caminos

| | Camino | Valoración |
|---|---|---|
| A1 | Rama `legacyrotp` con runner propio (partiendo del motor de Sea Salt) | **Recomendado.** Casi el doble de objetos que `legacy` con el mismo método |
| A2 | Rama `legacy` con runner propio | El más barato y con menos contenido |
| B | Traducir las `gml_*` x64 con un traductor propio para YYC y un motor nuestro | Conserva la versión actual. Riesgo alto: tamaño, CPU y 69 shaders |
| C | Traducir el `.exe` entero (85 MiB en `.pdata`) | Descartado: el motor de YoYo duplica el código |

## Ramas en la ficha local de Steam

| Build | Nota de la rama | Windows (instalado) | Linux (instalado) |
|---|---|---|---|
| 26855150 | actual y beta pública | 241,5 MB | 188,5 MB |
| 11995386 (`legacy`) | «Formerly After The End» | 104,0 MB | 31,7 MB (descarga 23,1 MB) |
| 12043418 (`legacyrotp`) | «If you want to play ROTP again.» | 75,6 MB | 56,4 MB (descarga 41,9 MB) |

Las dos ramas antiguas de Linux traen bytecode (comprobado).

## Prueba decisiva del camino B

1. Traducir un objeto sencillo y sus scripts de apoyo, y ejecutarlos en PC contra el motor.
2. Título y primera sala en PC.
3. La misma sala en la Vita, midiendo lógica y memoria. **Parar** si el combate no llega a 30 fps con recortes.

### Cómo bajar las builds antiguas de Linux (consola de Steam, sin tocar la instalación actual)
| Rama | Orden |
|---|---|
| `legacy` (11995386) | `download_depot 603960 603962 4284443728100432548` |
| `legacyrotp` (12043418) | `download_depot 603960 603962 8714862893871944277` |

Quedan en `Steam\steamapps\content\app_603960\depot_603962`.
