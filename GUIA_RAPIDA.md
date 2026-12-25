# Guía rápida (leer esto en vez del código)

Reglas del usuario: solo recursos de la ROM / MMIM / Wii / MvL que él dio (nada dibujado a mano);
MMIM manda en animaciones; mantener los power-ups actuales; vídeo solo si lo pide.

## Añadir un sprite (lo normal: sin código)
1. `python3 tools/mundo.py N` → qué falta en el mundo N, con nombre, nivel, ejemplo y nybbles que varían.
2. `python3 tools/rom.py ls <texto>` y `python3 tools/rom.py names <archivo>` → modelo, clips, texturas.
3. Escribir la entrada en un JSON de prueba y probarla sin tocar `data/`:
   `CLASE=PortGenericEnemy tools/probar.sh <tipo> /tmp/x.json` (salida de texto; `SHOT=1` = una captura).
4. Pasarla a `data/actor_registry.json` con `"status": "jugable"` y un `note` con lo aproximado.
5. `tools/niveles.sh N` (una línea por nivel) y `tools/regresion.sh` (debe dar 14/14). `tools/finales.sh`: cada nivel del mundo 1 termina (meta o jefe; debe dar 9/9).

Plantillas por datos (kind):
- `generic_enemy` (scripts/port/actors/generic_enemy.gd): model/anim/play, motion
  walk|patrol|vpatrol|float|chase|hop|static, speed, range, ledge, stompable, immune, hitbox, sound…
- `generic_platform` (PortLift mode "generic"): tex + pieces [L,M,R] o tile, width/width_nybble,
  axis x|y, dist/dist_nybble, dir_nybble, speed, wait, solid.
- `model_decor`: modelo del ROM quieto/animado.
Solo si un sprite tiene reglas propias (jefes, fases, eventos) se escribe una clase que herede de
PortEnemy (enemigos) o AnimatableBody2D (plataformas).

## Leer y comprobar gastando poco
- `python3 tools/indice.py <texto>` → archivo:línea de cada función que coincide (INDICE.md = todo).
  Leer solo ese tramo, no el archivo entero (mario.gd y mario_model_view.gd pasan de 1700 líneas).
- `MAPA=60,200 tools/probar.sh <tipo>` → mapa de texto alrededor de Mario (# sólido, - plataforma,
  M Mario, letras = actores). Usarlo antes que una captura.
- `python3 tools/validar_registro.py` (también va en regresion.sh) → kinds sin atender, rutas del ROM
  o clips que no existen. Encontró el alga (96) con un clip inexistente: no se animaba.
- Rendimiento medido (bench.tscn, 6 zonas): 0,5–1,1 ms de CPU por fotograma, carga 0,2–0,7 s,
  ~155 MB. Arrancar una prueba cuesta ~1,4 s: el motor no es el cuello de botella.

## Datos de sprite
Nybbles con la numeración de la Sprite DB de NSMBHD: bytes 1,0,5,4,3,2 → `PortActors.nybble(data, i)`
(Godot) y `nyb()` en tools/mundo.py. Nombres de los 326 sprites: `data/spritedb_cache.json`
(guardar ahí la descripción de los nybbles cuando se consulte un sprite, para no volver a buscarla).

## Referencias sin emulador
- `python3 tools/refconst.py <actor> [ROM] [ref]`: constantes del actor leídas del ROM (ARM9 u overlay) con las
  direcciones de NSMB-Code-Reference (`git clone --depth 1 https://github.com/MammaMiaTeam/NSMB-Code-Reference /home/claude/ncr`).
  54 cabeceras traen tablas (velocidades, aceleraciones, desplazamientos). Ej.: bulletbill, boo, trampoline.
- Tipos de casilla del mapa: `include/nsmb/game/worldmap/common.hpp` (WorldmapNodeType).
- Comportamiento parecido en el Wii: decompilación NSMBW (github.com/NSMBW-Community/NSMBW-Decomp).

## Pruebas
- `tools/regresion.sh` animaciones y mecánicas de Mario (14 casos, ~15 s). No lanzarla mientras
  otro Godot regenera la caché: da falsos 0/14.
- Tras añadir un `class_name` nuevo: `godot --headless --editor --quit --path .` (caché de clases).
- Pruebas antiguas de una sola vez: `port_tests/archivo/` (Godot las ignora).

## Ahorro
- Un solo hilo de trabajo; nada de agentes en paralelo (cada uno relee el proyecto entero).
- Salida de herramientas corta (una línea por cosa); capturas solo si algo falla.
- Primero los sprites que bloquean más niveles (orden de tools/mundo.py).

## Comparar con el original (melonDS)
- Arnés: `tools/emu/harness/harness.cpp` (comando `objs` = todos los objetos del juego). Compilar con el
  núcleo de melonDS (ver README del arnés); estado del mapa en /home/claude/tools_dl/harness/map.state.
- Cargar un nivel de verdad (con sus recursos y escenas, p. ej. Bowser): desde el mapa,
  `reghook 0201f53c 1 <nivel> 2 <zona-1>` antes de `press A` (fuerza Stage::getAreaID; castillo 1 = 7 2)
  y `poke 2085a14 <nivel>` tras cargar. Con la ROM parcheada (zona en lugar de A01_1) la escena de
  Bowser se queda parada. `objs` da la dirección del objeto al final de la línea; `sehook` anota sonidos.
- Pruebas del port contra estas medidas: `port_tests/sushi_test.tscn` (MY, FRAMES) y
  `port_tests/bowser_test.tscn` (MX, FRAMES).
- `python3 tools/emu/trazar.py ZONA` recorre la zona con Mario forzado en el aire en el original y en
  el port (~20-60 s). `python3 tools/emu/comparar.py ZONA` da una línea por sprite que no coincide
  (recorrido, velocidad, periodo). Un actor del port puede definir `trace_pos()` si su posición no
  equivale a la del original.
- Mundo 1 (2026-12-07): coinciden caminantes (velocidad), piraña de tubería, Paratroopa, setas,
  báscula, muros (quietos hasta su evento), monedas, bloques. Pendiente: Bowser (el original espera),
  Dry Bones de A07_1, caídas de Goomba/Koopa en A02_1 (146-151,22-27), A08_1 cuelga el recorrido del port.
- Constantes del original: `python3 tools/emu/constantes.py RAM.bin [filtro]` (RAM de un nivel con
  el comando dump del arnés; las de overlays se leen del ROM). Usa NSMB-Code-Reference
  (github.com/MammaMiaTeam/NSMB-Code-Reference, clonado en /home/claude/ref). La salida va a /tmp:
  son datos del juego y no se suben al repositorio; al port solo se copian los números usados.
- Pendiente mundo 1 (comparación 2026-12-07): Goombas/Koopas en cuestas de A04_1 (14,27)/(16,28):
  el original da un saltito (vy −1,625) en la unión de tramos de cuesta (objeto ts1 74 sobre
  escalones ts1 0); el port gira ahí. Probar el arreglo con tools/emu/mundo.sh A04_1.
  También: Paratroopa vertical, balancín con peso de enemigos, Bowser/Bowser Jr. esperan a Mario.

- Mundo 1 (2026-12-08, tools/emu/mundo.sh 1): A01_2, A04_3, A05_2, A07_1, A08_2 coinciden; Podoboo
  ya salta hasta su casilla; A08_1 ya no se cuelga; tubería cañón (189) jugable. Siguen distintos:
  Dry Bones de A08_1 (en el original suben/bajan: ¿plataformas?), Bowser (A08_3) y Bowser Jr. (A07_2)
  esperan/saltan en el original, caídas de Goombas en A02_3, Cheep Cheep de A06_2, esperas (T) de giro.
- Personajes: `tools/ver_personaje.sh "mario luigi" "big fire leaf" "idle walk jump mega star dead goal"`
  (VP_SHOT=1 recortes en /tmp/vp) → una línea por caso con la altura del esqueleto y ok/ROTO.
- Mundo 1 encadenado en el orden del mapa (VDGame.WORLD1): 1-1, 1-2, 1-3, Torre A07, 1-4, 1-5, 1-A A06,
  Castillo A08. Las diferencias de Bowser (A08_3) y Bowser Jr. (A07_2) en mundo.sh son de la traza: la
  del original acaba antes de que Mario llegue (líneas C: 570 f frente a 1112 f). Los muros de piedra (298)
  sí se mueven solos: comparar.py los da quietos en el original porque la traza guarda su posición de
  aparición (los Dry Bones de encima coinciden: 64 px a 0,5 px/f).
- Intro (scripts/port/menu/intro.gd): todo de data/intro_track.json, medido en el original con
  `python3 tools/emu/intro_track.py` (animación, fotograma, escala y posición de Mario/Peach/Jr, nube,
  desplazamiento del escenario, flores). Capas: matas y suelo ×1, castillo ×0,4, cielo ×0,2; el suelo
  tapa a los modelos (Mario se mete detrás). Rayos 527/576/624 (pantalla al 73 %). Comparar:
  AT=200,420 … port_tests/intro_shot.tscn contra capturas del arnés (diferencia media ~16-22).
  Pendiente (2D): dibujo del rayo, forma de la nube, humo de la torre, pájaros, toads y polvo.
- Mapa del mundo 1 (scripts/port/menu/world_map.gd + map_scene.gd): terreno map/w1.nsbmd, caminos
  map/w1_move.nsbca (move00-22), casillas y conexiones de la tabla de mundos en RAM 0x20E79C4.
  Prueba: CLEARED=A01,A02 … port_tests/map_shot.tscn. NOMAP=1 entra directo en los niveles.
  Cámara MEDIDA (actor 322): mira a (x acotada, 9, z) desde (0; 254,46; 219,43), 36°. Mario: modelo
  grande inclinado hacia la cámara. Caminos: nodos moveNN de w1.nsbmd ocultos hasta abrirse
  (`~hide_bones`); puntos con map_point.nsbtp (salida, terminado, rojo alcanzable, negro); árboles
  w1_tree animados; alfa de polígonos y texturas A3I5/A5I3 con `@alpha`.
  Marcadores (scripts/port/menu/map_hud.gd): copiados de la OAM del original (arriba tiles de 128
  bytes, abajo de 32); con el HUD del Wii, texto y monedas del Wii. Prueba: NODE=1 [WII=1] …
  port_tests/map_hud_shot.tscn -> /tmp/map_hud.png (256×384).
  Mario del mapa: modelo pequeño a escala 1 con animaciones de pl_map (small_wait/walk); parado
  mira a la cámara, girado a medias hacia donde venía (silueta igual: port_tests/map_mario.tscn).
  Modo DS: todo del original; vista ancha: textos, monedas y recuadro de reserva del Wii. Puntos en y 0 (las casillas en y 6).
  Vista ancha (WIDE=1 en map_hud_shot): 384×216, misma escala de píxeles, HUD pegado a los bordes.
  Pendiente: colores de las casas Toad, máscara del mapa pequeño al avanzar, hueco de moneda lleno.
