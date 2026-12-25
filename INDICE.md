# Índice del código (generado: python3 tools/indice.py)

## scripts/port/actors/actor_registry.gd  `PortActors`  (393 líneas)
Registro universal de actores por número de sprite original (data/actor_registry.json).
- 11 `registry` 
- 26 `entry` 
- 31 `is_implemented` 
- 36 `spawn` Crea el actor del sprite `s` ({type, cell, data}) dentro de `world`. Devuelve true si lo c
- 161 `_red` Anillo rojo y monedas rojas: se emparejan por el byte 0 (grupo), en cualquier orden.
- 188 `below_level` Nybble `i` (0-11) de los datos del sprite tal y como los numera la Sprite DB de NSMBHD (y
- 196 `nybble` 
- 205 `_hidden_respawn` Bloque oculto reaparecible (sprite 45): invisible hasta golpearlo desde abajo; entonces qu
- 216 `_model_decor` Decorado con modelo 3D del ROM (alga 96 `obj_wakame`, cartel con flecha 93 `yajirusi_l/r`)
- 235 `_platform` Plataformas y objetos (sprites 33, 66, 68, 75, 76, 88, 117, 128, 142, 162, 174, 189, 228, 
- 333 `_enemy` Enemigos y jefes del agente ENEMIGOS (scripts/port/actors/: enemy_base.gd y siguientes).

## scripts/port/actors/bill_blaster.gd  `PortBillBlaster`  (57 líneas)
Lanzador de Bill (sprite 27). MEDIDO (melonDS, B09_2): el cañón son casillas del escenario y el
- 24 `setup` 
- 28 `_ready` 
- 32 `_physics_process` 

## scripts/port/actors/boo.gd  `PortBoo`  (98 líneas)
Boo (sprite 38 → objectID 41, ov71/boo.hpp de NSMB-Code-Reference), tipo Boo normal.
- 33 `_setup` 
- 45 `_on_activate` 
- 50 `_show` 
- 56 `_step` 

## scripts/port/actors/bounce_bubble.gd  `PortBounceBubble`  (50 líneas)
Burbuja rebotadora bajo el agua (sprite 268): Mario rebota al tocarla. Modelo original
- 16 `setup` 
- 24 `_ready` 
- 35 `_physics_process` 

## scripts/port/actors/bowser.gd  `PortBowser`  (364 líneas)
Bowser, jefe del castillo del mundo 1 (sprite 58), con el controlador del jefe del castillo
- 32 `_setup` 
- 51 `current_hit_box` 
- 55 `_face_mario` 
- 65 `_step` 
- 147 `fall` El puente se ha roto bajo sus pies: cae.
- 161 `_spit` 
- 172 `_star_kill` Estrella o Mega Mario: Bowser no se inmuta (APROXIMADO) y tampoco hace daño.
- 176 `debug_state` 
- 181 `class Fire` 
- 216 `class Controller` 
- 222 `class BridgeSwitch` 

## scripts/port/actors/bowser_jr.gd  `PortBowserJr`  (230 líneas)
Bowser Jr., jefe de la torre (sprite 220). Modelo `enemy/koopa_jr.nsbmd` con las animaciones de
- 45 `setup` 
- 50 `_setup` 
- 67 `_jumps` 
- 71 `_speed` 
- 75 `current_hit_box` 
- 83 `_face_mario` 
- 93 `_step` 
- 178 `_run` 
- 189 `_stomped` 
- 206 `_pound` 
- 212 `_star_kill` Estrella o Mega Mario: cuenta como un golpe (APROXIMADO).
- 218 `_beaten` 
- 228 `debug_state` 

## scripts/port/actors/bubble_coin.gd  `PortBubbleCoin`  (141 líneas)
Moneda en burbuja (sprite 57 con byte 2 = 1 o 2; clase Coin del original, tipos Bubble y
- 40 `setup` 
- 45 `_ready` 
- 59 `_mario` 
- 65 `_physics_process` 
- 84 `_cam_left` 
- 91 `_cam_top` Borde superior de la pantalla de la DS, sin pasar del techo de la vista del nivel (en el o
- 101 `_activate` 
- 118 `_draw_frame` 
- 131 `touch_test` Como las demás monedas: se coge al tocarla (caja de la burbuja, 32×32 alrededor del centro

## scripts/port/actors/bubble_current.gd  `PortBubbleCurrent`  (81 líneas)
Corriente de burbujas bajo el agua (sprite 48 hacia arriba, 49 hacia abajo): una columna que
- 15 `setup` 
- 35 `texture` 
- 43 `btx_from_bmd` Textura `name` de la sección TEX0 de un NSBMD.
- 57 `_physics_process` 
- 75 `_draw` 

## scripts/port/actors/bullet_bill.gd  `PortBulletBill`  (43 líneas)
Bala de Bill (objectID 27), disparada por PortBillBlaster. Modelo /enemy/killer.nsbmd.
- 16 `_setup` 
- 27 `launch` 
- 38 `_step` 

## scripts/port/actors/cam_zones.gd  `PortCamZones`  (140 líneas)
Controladores de cámara del nivel (sprites invisibles). Los sprites se apuntan aquí al crearse y,
- 17 `of` 
- 27 `_physics_process` 
- 38 `_install` 
- 78 `_n` Autoscroll: el sprite elige camino (nybbles 10-11), nodo inicial (4-5) y si vale al empeza
- 82 `_setup_scroll` 
- 114 `_step_scroll` 

## scripts/port/actors/checkpoint_v.gd  `PortCheckpointV`  (17 líneas)
Punto intermedio vertical (sprite 131, torres que se suben): invisible, como el horizontal del DS.
- 10 `_physics_process` 

## scripts/port/actors/cheep_cheep.gd  `PortCheepCheep`  (66 líneas)
Cheep Cheep (sprite 31). Modelo `enemy/pukupuku.nsbmd`, animación `swim` (pukupuku.nsbca).
- 18 `setup` 
- 23 `_setup` 
- 32 `_on_activate` 
- 37 `_step` 
- 64 `debug_state` 

## scripts/port/actors/dry_bones.gd  `PortDryBones`  (164 líneas)
Dry Bones (sprite 53) y Super Dry Bones (sprite 193, el grande).
- 27 `_setup` 
- 47 `_on_activate` 
- 52 `current_hit_box` 
- 58 `_step` 
- 106 `_ground_ahead_db` 
- 112 `_shell_hits` Un caparazón pateado (PortWalker) lo derriba.
- 123 `_collapse` 
- 132 `_stomped` 
- 145 `_pound` 
- 157 `_on_defeat` 
- 162 `debug_state` 

## scripts/port/actors/enemy_base.gd  `PortEnemy`  (289 líneas)
Base de los enemigos y jefes añadidos por número de sprite (Planta Piraña de tubería, Cheep Cheep,
- 31 `_ready` 
- 43 `_setup` Cada subclase crea aquí sus gráficos.
- 48 `_step` Lógica de un fotograma (solo si está activo y vivo).
- 52 `world` 
- 56 `mario` 
- 62 `cam_left` 
- 67 `on_screen` 
- 72 `_refresh_mode` 
- 77 `_vulnerable` Las subclases dicen si ahora se le puede dar con proyectiles (p. ej. la Piraña fuera del t
- 81 `_physics_process` 
- 105 `_on_activate` 
- 110 `touch_test` Choque con Mario (lo llama PortMario cada fotograma tras moverse).
- 131 `current_hit_box` 
- 135 `_mario_touch` 
- 151 `_is_stomp` Estrella o Mega Mario: +200 y fuera (como PortWalker). Devuelve false si no le afecta.
- 156 `_star_kill` 
- 164 `_pound` 
- 169 `_stomped` 
- 175 `_hurt_mario` 
- 180 `knock_out` Lo llaman los proyectiles de Mario, el caparazón, el coletazo y el golpe desde un bloque.
- 187 `defeat` Derribado: sale despedido girando y cae fuera de la pantalla (como PortWalker.knock_out).
- 200 `_on_defeat` 
- 204 `_dead_step` 
- 215 `add_model` Modelo 3D del ROM como sprite (escala 1:1 salvo `scale_k`). Devuelve null si no carga.
- 237 `grow_view` Agranda el encuadre del modelo `px` píxeles hacia arriba (para piezas unidas que sobresale
- 244 `attach_model` Une otro modelo del ROM al hueso `bone` del modelo de la vista (antes de añadirla al árbol
- 257 `ground_below` Fondo de la casilla bajo un punto (rayo contra el terreno), o INF si no hay.
- 266 `finish_boss_level` Fin de un combate de jefe: fanfarria de jefe vencido (BGM_BOSS_CLEAR del ROM), Mario deja 
- 287 `debug_state` 

## scripts/port/actors/fg_effect.gd  `PortFgEffect`  (73 líneas)
Efectos de primer plano: 316/317 "Water FG effect" (reflejos del agua, `evf_sea1_a/b`) y
- 22 `setup` 
- 36 `_ready` 
- 44 `_process` 
- 48 `_draw` 

## scripts/port/actors/flying_block.gd  `PortFlyingBlock`  (68 líneas)
Sprite 117 «Map Flying ? Block» (en el nivel, bloque ? con alas): modelo del ROM
- 21 `_ready` 
- 42 `_physics_process` 
- 61 `_give` 

## scripts/port/actors/generic_enemy.gd  `PortGenericEnemy`  (150 líneas)
Enemigo configurable solo con datos (kind "generic_enemy" en data/actor_registry.json).
- 36 `configure` 
- 41 `_setup` 
- 55 `_face` 
- 60 `_on_activate` 
- 64 `_turn` 
- 69 `_wall_ahead` 
- 75 `_gravity_step` 
- 86 `_step` 
- 137 `_stomped` 
- 143 `_on_defeat` 
- 148 `debug_state` 

## scripts/port/actors/jump_spring.gd  `PortJumpSpring`  (76 líneas)
Muelle de salto (sprite 95). Medido en A03_1 (tools/emu):
- 19 `_ready` 
- 36 `_top` 
- 40 `_depth` 
- 47 `_physics_process` 
- 72 `_sync` 

## scripts/port/actors/lakitu.gd  `PortLakitu`  (91 líneas)
Lakitu (objectID 39), creado por PortLakituSpawner (sprite 183). Modelos /enemy/jugem_body
- 33 `_setup` 
- 45 `_step` 
- 86 `_on_defeat` 

## scripts/port/actors/lakitu_spawner.gd  `PortLakituSpawner`  (57 líneas)
Generador de Lakitu (sprite 183 → objectID 59, ov66/lakituspawner.hpp).
- 18 `setup` 
- 22 `_ready` 
- 31 `lakitu_defeated` 
- 36 `_physics_process` 

## scripts/port/actors/lift.gd  `PortLift`  (259 líneas)
Plataformas que se mueven por un camino fijo (gráficos del ROM, formato de nsmbhd.net/spritedb):
- 28 `_ready` 
- 85 `_generic` Plataforma configurable solo con datos (kind "generic_platform" en actor_registry.json):
- 130 `_build_lift` 
- 147 `_build_wall` 
- 198 `_physics_process` 
- 225 `_ease_step` 
- 242 `_spike_hits` 
- 257 `debug_state` 

## scripts/port/actors/liquid.gd  `PortLiquid`  (98 líneas)
Agua (sprite 231) y lava (sprite 234). La superficie está en la Y del sprite y el líquido llena hacia
- 18 `setup` 
- 33 `_frames` 
- 49 `_body_tex` 
- 65 `_physics_process` 
- 77 `_draw` 

## scripts/port/actors/mushroom_lift.gd  `PortMushroomLift`  (174 líneas)
Plataformas champiñón (gráficos `enemy/I_kinoko_ashiba*` y tallos `enemy/I_kinoko_kuki*` del ROM).
- 31 `_ready` 
- 123 `_fit_stem` El tallo baja hasta el primer suelo sólido (si no hay, se queda con el alto de los datos).
- 135 `_physics_process` 
- 158 `_bouncy` 

## scripts/port/actors/p_switch.gd  `PortPSwitch`  (146 líneas)
Sprite 66 «P Switch» (y el que sale del ladrillo del sprite 88). Gráfico OBJ del ROM
- 20 `_ready` 
- 44 `hit_from_below` 
- 49 `_physics_process` 
- 63 `press` 
- 76 `activate` Cambia ladrillos vacíos <-> monedas en todo el nivel y lo deshace al acabar el tiempo.

## scripts/port/actors/p_switch_brick.gd  `PortPSwitchBrick`  (15 líneas)
Sprite 88 «Brick Block containing P Switch»: ladrillo del tileset del nivel que al golpearlo
- 7 `_give` 

## scripts/port/actors/paratroopa.gd  `PortParatroopa`  (192 líneas)
Koopa Paratroopa (sprite 150). Al pisarlo pierde las alas y sigue como Koopa normal (PortWalker).
- 44 `setup` 
- 53 `_ready` 
- 69 `_physics_process` 
- 130 `_on_body` 
- 147 `_lose_wings` 
- 156 `_update_views` 
- 180 `_respawn_reset` 

## scripts/port/actors/pipe_cannon.gd  `PortPipeCannon`  (53 líneas)
Sprite 189 «Pipe Cannon»: tubería del nivel que dispara a Mario al entrar por arriba.
- 17 `_physics_process` 
- 32 `_shoot` 

## scripts/port/actors/pipe_generator.gd  `PortPipeGenerator`  (100 líneas)
Generador de enemigos en tubería (sprite 287). Datos (spritedb de NSMBHD): nibble 10 (byte 2 alto)
- 22 `setup` 
- 46 `_physics_process` 

## scripts/port/actors/pipe_piranha.gd  `PortPipePiranha`  (117 líneas)
Planta Piraña de tubería hacia arriba (sprite 23). Modelo `enemy/pakkun.nsbmd` con su animación
- 28 `_setup` 
- 42 `_vulnerable` 
- 46 `current_hit_box` 
- 58 `_apply` 
- 73 `_step` 
- 99 `_on_defeat` 
- 104 `_hurt_mario` 
- 111 `trace_pos` Punto comparable con el original (tools/emu/comparar.py): la base de la planta, que va de 
- 115 `debug_state` 

## scripts/port/actors/plat_util.gd  `PortPlatUtil`  (85 líneas)
Utilidades comunes de las plataformas y objetos de sprites (todo el gráfico sale del ROM).
- 11 `nyb` Nybble `i` (0-11) de los datos del sprite con la numeración de NSMBe / nsmbhd.net/spritedb
- 15 `signed4` 
- 20 `btx` Texturas de un NSBTX (o de la sección TEX0 de un NSBMD) del ROM: nombre -> ImageTexture.
- 39 `first_tex` 
- 44 `sub` 
- 51 `mario_of` 
- 60 `stands_on` ¿Mario está de pie sobre este cuerpo (último move_and_slide)?
- 78 `block_textures` Texturas de bloque del nivel (las del tileset que ya usan los bloques ? y ladrillos).

## scripts/port/actors/podoboo.gd  `PortPodoboo`  (115 líneas)
Podoboo (sprite 54). Gráfico 2D del ROM `obj/I_bubble256_ncg.bin` (paleta 0 de
- 30 `_setup` 
- 53 `current_hit_box` 
- 59 `_step` 
- 102 `_star_kill` 
- 108 `_on_defeat` 
- 113 `debug_state` 

## scripts/port/actors/pokey.gd  `PortPokey`  (27 líneas)
Pokey (sprite 136): pila de cuerpos `enemy/sanbo_body.nsbmd` con la cabeza `sanbo_head.nsbmd`
- 11 `_setup` 
- 25 `debug_state` 

## scripts/port/actors/red_ring.gd  `PortRedRing`  (93 líneas)
Anillo rojo (sprite 34) y sus monedas rojas (sprite 106), unidos por el byte 0 de los datos.
- 24 `_ready` 
- 34 `_physics_process` 
- 57 `class RedCoin` 

## scripts/port/actors/roulette_block.gd  `PortRouletteBlock`  (56 líneas)
Sprite 228 «Roulette Block»: bloque que va mostrando objetos (champiñón, flor de fuego, estrella
- 18 `_ready` 
- 37 `_show` 
- 41 `_physics_process` 
- 50 `_give` 

## scripts/port/actors/scale_lift.gd  `PortScaleLift`  (116 líneas)
Sprite 76 «Scale lift» (balanza): dos plataformas colgadas de una polea; la que pisa Mario baja y
- 21 `_ready` 
- 72 `_strip` 
- 89 `_place` 
- 97 `_physics_process` 

## scripts/port/actors/seesaw.gd  `PortSeesaw`  (54 líneas)
Sprite 75 «Seesaw lift»: tabla de 256 px (medida del modelo `enemy/seesaw.nsbmd`, que es un
- 14 `_ready` 
- 43 `_physics_process` 

## scripts/port/actors/spike_bass.gd  `PortSpikeBass`  (96 líneas)
Spike Bass (objectID 150), creado por PortSpikeBassSpawner (sprite 283). Modelo /enemy/togepuku
- 36 `_setup` 
- 46 `_cam_dx` 
- 55 `_step` 

## scripts/port/actors/spike_bass_spawner.gd  `PortSpikeBassSpawner`  (60 líneas)
Generador de Spike Bass (sprite 283 → objectID 157, ov58/spikebassspawner.hpp).
- 18 `setup` 
- 22 `_ready` 
- 35 `_physics_process` 

## scripts/port/actors/spiny_egg.gd  `PortSpinyEgg`  (72 líneas)
Huevo de Spiny que lanza Lakitu (objectID 40 en su fase de huevo). Modelo /enemy/togezo_shell.
- 21 `_setup` 
- 28 `throw_at` 
- 34 `_step` 
- 61 `_hatch` 

## scripts/port/actors/sushi.gd  `PortSushi`  (110 líneas)
Sushi, el tiburón (sprite 67), y su generador (sprite 247, clase interna Spawner).
- 19 `setup` 
- 24 `_setup` 
- 31 `_face` 
- 36 `_on_activate` 
- 40 `_speed` 
- 45 `_step` 
- 69 `_on_defeat` 
- 73 `debug_state` 
- 81 `class Spawner` 

## scripts/port/actors/tightrope.gd  `PortTightrope`  (71 líneas)
Sprite 142 «Tightrope»: cuerda floja de N4 casillas de largo y N5 (con signo) de desnivel.
- 18 `_ready` 
- 35 `_physics_process` 
- 49 `_draw` 
- 67 `_notification` 

## scripts/port/actors/toad_house.gd  `PortToadHouse`  (562 líneas)
Casas Toad (cursos I01-I04): sprite 301 = Toad y el juego de la casa (tipo en el byte 2 de sus
- 46 `obj8` 
- 63 `_pal` 
- 68 `_ready` 
- 87 `_setup_green` 
- 133 `_card_slot` 
- 137 `_physics_process` 
- 159 `_check_door` 
- 172 `_door_out` 
- 178 `_green_step` 
- 235 `block_hit` 
- 265 `_finish` 
- 272 `_award` 
- 313 `kin_tex` 
- 317 `_setup_item_block` 
- 330 `_panel_item` Objeto que se ve ahora en el panel (ruleta) o el Mega.
- 341 `_item_step` 
- 392 `_item_hit` 
- 412 `_give_reserve` 
- 425 `_setup_blue` 
- 441 `blue_hit` 
- 477 `_dialog_input` 
- 492 `_exit` 
- 509 `class HouseBlock` 

## scripts/port/actors/trampoline.gd  `PortTrampoline`  (67 líneas)
Sprite 33 «Trampoline (portable springboard)», modelo `enemy/jump_step.nsbmd` (16×16).
- 18 `_ready` 
- 36 `_physics_process` 
- 63 `_set_depth` 

## scripts/port/actors/vine.gd  `PortVine`  (47 líneas)
Planta trepadora (sprite 315). Mario la agarra pulsando arriba y sube/baja por ella (Animator del
- 12 `_ready` 
- 19 `grab_rect` Zona agarrable en coordenadas globales (la base de la planta es `position`, crece hacia ar
- 26 `_rom_tex` 
- 36 `_draw` 

## scripts/port/actors/warp_cannon.gd  `PortWarpCannon`  (59 líneas)
Sprite 128 «Warp Cannon»: cañón (modelo del ROM `enemy/w_cannon.nsbmd`) que dispara a Mario a
- 16 `_ready` 
- 34 `_physics_process` 
- 45 `_fire` 

## scripts/port/actors/warp_zone.gd  `PortWarpZone`  (36 líneas)
Salida especial (sprite 155, "Special exit controller (warp entrance)"): zona invisible que lleva a
- 17 `setup` 
- 26 `_physics_process` 

## scripts/port/actors/whomp.gd  `PortWhomp`  (156 líneas)
Whomp (sprite 64 → objectID 73, ov34/whomp.hpp). Modelo /enemy/battan (clips walk, attack01…).
- 38 `setup` 
- 42 `_setup` 
- 61 `_vulnerable` 
- 65 `_step` 
- 117 `_go` 
- 122 `_angle` 
- 126 `_pose` 
- 143 `_mario_touch` 

## scripts/port/background.gd  `PortBackground`  (71 líneas)
Fondo de la DS medido en melonDS (scroll por línea del motor A):
- 26 `_ready` 
- 44 `_physics_process` 
- 48 `_chunk_src` 
- 55 `_process` 

## scripts/port/block.gd  `PortBlock`  (176 líneas)
Bloque "?", ladrillo o bloque oculto. Las texturas vienen del ROM del jugador.
- 20 `setup` 
- 26 `_ready` 
- 47 `_process` 
- 58 `hit_from_below` 
- 76 `hit_from_above` 
- 83 `_give` 
- 105 `smash` Golpe de Mega Mario: los ladrillos se rompen y los bloques con contenido lo sueltan.
- 113 `_coin_pop` 
- 124 `_break` 
- 154 `_bump_coin_on_top` Medido (partida 5, sala secundaria): una moneda justo encima del bloque golpeado salta y s
- 171 `_hit_enemies_on_top` 

## scripts/port/bottom_screen.gd  `PortBottomScreen`  (214 líneas)
Pantalla inferior de la DS durante el nivel, con los gráficos originales:
- 32 `_ready` 
- 86 `wall_strip` Pared de ladrillos de la pantalla inferior repetida a lo ancho de la ventana (relleno late
- 103 `_draw_bg` 
- 127 `_obj` 
- 132 `_put` 
- 146 `set_level_label` Rótulo "W<mundo>-<nivel>" del original: los dígitos amarillos 1-8 están en la hoja de obje
- 171 `_head` 
- 191 `show_midway` Banderín del punto intermedio en el mapa (OBJ 16×32, tile 488, paleta 1; medido: x 133 par
- 200 `set_values` Medido: el icono va de x = 19 (Mario en 231,9) a x = 166 (Mario en 2975,6).

## scripts/port/catalog.gd  `PortCatalog`  (57 líneas)
Catálogo unificado de recursos (res://data/catalogo.json, generado por tools/catalogo/catalogo.py):
- 10 `data` 
- 22 `sfx` Reproduce el sonido de un evento: el wav del MMIM si está en los recursos (si no, su alter
- 38 `textura` Textura del cuerpo de una forma ("grande", "fuego", "hielo"…), o `fallback` si no está.
- 44 `sustituir_clips` Aplica las sustituciones de clips del catálogo a un diccionario de clips del MMIM (devuelv

## scripts/port/clear_text.gd  `PortClearText`  (91 líneas)
Letrero "Mario Clear" de la meta: `obj/A_text_marioclear_ncg.bin` (4 bpp, tres OBJ de 64×32 y
- 24 `_ready` 
- 43 `_build` 
- 66 `step` `t`: fotogramas de la cámara de la meta en la fase en el suelo; `leave_t` > 0 mientras Mar
- 89 `hide_text` 

## scripts/port/coin.gd  `PortCoin`  (61 líneas)
Moneda colocada en el nivel (gráfico del ROM del jugador).
- 11 `setup` 
- 19 `_process` 
- 24 `_ready` 
- 38 `touch_test` Medido: el original recoge la moneda en el mismo fotograma en que Mario la toca (se

## scripts/port/death_wipe.gd  `PortDeathWipe`  (78 líneas)
Cortina al morir con la silueta original de Bowser: textura A3I5 de 64×128 del modelo
- 39 `_mask` 
- 59 `_ready` 
- 71 `_process` 

## scripts/port/dev_overlay.gd  `PortDevOverlay`  (77 líneas)
Modo desarrollador (F3). Con F3 apagado no dibuja ni procesa nada.
- 13 `is_implemented` 
- 17 `_ready` 
- 40 `_apply` 
- 46 `_process` 
- 63 `_unhandled_key_input` 

## scripts/port/door.gd  `PortDoor`  (74 líneas)
Puerta que se abre y se cierra cuando Mario entra (modelos /enemy/W_tobira*.nsbmd con sus
- 25 `_ready` 
- 39 `_anim_name` 
- 49 `open_for` Mario ya está en la puerta: empieza la secuencia.
- 58 `_physics_process` 

## scripts/port/effect.gd  `PortEffect`  (47 líneas)
Efectos con los gráficos originales: humo `obj/I_kemuri_l_ncg.bin` (4 fotogramas de 32×32,
- 14 `smoke` 
- 22 `sparkle` 
- 32 `_ready` 
- 39 `_physics_process` 

## scripts/port/fireball.gd  `PortFireball`  (114 líneas)
Bola de fuego de Mario. Medido en melonDS (1-1, bloque 172):
- 26 `_ready` 
- 45 `_physics_process` 
- 70 `_enemy_hit` 
- 87 `_die` 
- 94 `_spark` 
- 100 `class Spark` 

## scripts/port/follow_camera.gd  `PortCamera`  (251 líneas)
Cámara con el comportamiento medido en el original (melonDS, posición real de la cámara en RAM):
- 48 `ds_left` Borde izquierdo que tendría la cámara de la DS (pantalla de 256 px) en este momento.
- 53 `ds_top` Borde superior de la pantalla de la DS (192 px, alineada abajo con la vista del juego).
- 57 `_ready` 
- 69 `snap_to_target` Coloca la cámara de golpe sobre Mario (inicio de zona y herramientas de prueba).
- 93 `_goal_camera` 
- 122 `_physics_process` 

## scripts/port/game.gd  `VDGame`  (400 líneas)
Autoload "PortGame": ajustes de Options y partidas guardadas, compartidos por el menú y el juego.
- 48 `_ready` 
- 65 `_read` 
- 69 `save_all` 
- 78 `opt` 
- 82 `value` 
- 90 `on` 
- 94 `volume` 
- 101 `apply` Pantalla, audio, controles y HUD según los ajustes. Sin efecto en pruebas sin ventana.
- 129 `window_size` Tamaño de la ventana (modo ventana): la resolución elegida, sin pasar del escritorio.
- 139 `_apply_hud` 
- 152 `_notification` Silencio con la ventana en segundo plano.
- 163 `_input` 
- 177 `on_toggle` 
- 182 `rumble` Vibración del mando (si está activada).
- 191 `_apply_input` Asignaciones guardadas: {acción: {"key": código físico, "pad": botón}}.
- 222 `_first` 
- 231 `binding_text` Texto de la asignación actual de una acción ("Space / A").
- 249 `_pad_name` Nombre del botón del mando con el estilo elegido (Godot numera por posición: A = abajo, B 
- 265 `_apply_sound_mode` Audio → Sound Mode: anchura estéreo en el bus principal (Surround más abierto, Headphones 
- 276 `set_binding` 
- 289 `reset_bindings` 
- 297 `current` 
- 302 `star_total` Estrellas de todas las partidas (para el contador del menú).
- 314 `import_ds_save` Nivel terminado: Monedas Estrella de ese nivel (se suman a las ya conseguidas), vidas, mon
- 343 `level_cleared` 
- 391 `store_progress` Vidas/monedas al salir a mitad (pausa → Save & Quit) o tras Game Over.

## scripts/port/hammer.gd  `PortHammer`  (138 líneas)
Martillo del Traje de Martillo del MMIM (prefabs `Hammer` / `HammerUp`, script FireballMover).
- 29 `_ready` 
- 79 `_pose` 
- 92 `_physics_process` 
- 119 `_solid` 
- 135 `_flip` Cambio de mano (Unity → Godot): S·M·S con S = diag(1, 1, −1).

## scripts/port/hud.gd  `PortHud`  (75 líneas)
Marcador superior del juego original, con sus gráficos del ROM:
- 18 `obj4` 
- 36 `_ready` 
- 54 `_add` 
- 63 `set_values` 

## scripts/port/ice_block.gd  `PortIceBlock`  (98 líneas)
Enemigo congelado por una bola de hielo (como en Mario vs Luigi / NSMB Wii): bloque de hielo sólido
- 17 `freeze` 
- 35 `_ready` 
- 55 `_physics_process` 
- 69 `hit_from_below` 
- 73 `hit_from_above` 
- 77 `shatter` 
- 88 `release` 

## scripts/port/iceball.gd  `PortIceball`  (108 líneas)
Bola de hielo del MMIM (prefab `IceBall`, script FireballMover; gráficos iceball_0..3 de la copia del
- 30 `_ready` 
- 52 `_physics_process` 
- 91 `_enemy_hit` 
- 104 `_die` 

## scripts/port/items.gd  `PortItem`  (268 líneas)
Superchampiñón que sale de un bloque y camina. Sprite original del ROM
- 37 `_ready` 
- 107 `_physics_process` 
- 199 `_on_body` 
- 252 `_leaf_fall` Super Hoja: cae despacio balanceándose de lado a lado (como en SMB3 / MMIM), atraviesa el 

## scripts/port/level_select.gd  ``  (86 líneas)
Selector de mundos, niveles y zonas: lista todos los cursos del ROM y los carga con el mismo
- 11 `_ready` 
- 54 `_pretty` 
- 61 `_show` 
- 73 `_load` 
- 83 `_unhandled_key_input` 

## scripts/port/mario.gd  `PortMario`  (1954 líneas)
Mario con física estilo NSMB DS (1 bloque = 16 px, valores en px/s a 60 FPS).
- 138 `add_meter` Medido (partida 4, leyendo el medidor de la ROM fotograma a fotograma): cada cosa rota o e
- 142 `_meter_tick` 
- 168 `_ready` 
- 186 `mega_scale` Multiplicador de tamaño del modelo respecto a su tamaño normal (1 fuera de Mega).
- 194 `_apply_hitbox` 
- 219 `height` 
- 226 `_physics_process` 
- 537 `_move_horizontal` 
- 646 `_wall_at_low_sensor` Medido (triple salto, rozando el lado de un ?): la pared solo frena la caída si toca la pa
- 671 `_update_water` 
- 692 `_swim_step` 
- 713 `_belly_step` Deslizarse de barriga: agachado con velocidad en el suelo; sigue en el aire hasta aterriza
- 731 `_gravity_and_jumps` 
- 877 `_after_move` 
- 920 `_blocked_above` 
- 932 `is_pounding` 
- 940 `stomp_points` 
- 953 `spring_jump` 
- 967 `get_flower` 
- 1005 `_dec` QuantumUtils.Decrement: resta 1 si es mayor que 0; devuelve si ha quedado en 0.
- 1013 `_propeller_step` Física de la hélice como PlayerController.HandleMovement del MMIM. `vy` en px/f (positivo 
- 1069 `power` 
- 1073 `get_power` 
- 1111 `_spawn_fireball` 
- 1122 `shown_power` Medido: durante la pausa de 43 fotogramas los colores alternan: 5 fotogramas los nuevos, l
- 1129 `shows_fire_palette` 
- 1136 `stomp_bounce` 
- 1148 `grow` 
- 1159 `mega` 
- 1177 `_start_mega_shrink` 
- 1191 `is_mega` 
- 1196 `_late_score` Medido (partida 4): el original suma los 10 puntos del bloque roto 2 fotogramas después de
- 1203 `_mega_smash` 
- 1261 `star` Estrella: invencible 10 s (por defecto). Los enemigos que toca mueren (ver walker.gd).
- 1266 `is_star` 
- 1272 `knock` Retroceso (`Knockback` del MMIM: knockback = true, knockbackTimer = 0,5 s): salto corto ha
- 1287 `damage` 
- 1331 `kill_pit` Caída al vacío (medido, partida 5): muere cuando los pies pasan 54 px del fondo del nivel 
- 1339 `kill` 
- 1375 `start_goal` 
- 1385 `_goal_step` 
- 1418 `start_pipe` Entra o sale de una tubería: espera `wait` fotogramas y luego se mueve `dist` px en `dir`.
- 1440 `start_door` Puerta: MEDIDO (melonDS, A08_1 e I02_1): al pulsar arriba se abre la puerta; a los 15 f Ma
- 1449 `pipe_frozen` Los enemigos se paran mientras Mario se mueve dentro de una tubería (medido, partida 5), p
- 1453 `end_pipe` 
- 1463 `_pipe_step` 
- 1500 `_step_up` 
- 1528 `_floor_probe` 
- 1550 `_on_slope_edge` ¿Está Mario sobre el final de una pendiente? (ahí el escalón es solo de la aproximación)
- 1568 `_slope_normal` Normal de la pendiente bajo el centro de Mario (o cero si está en llano).
- 1577 `_push_head_down` 
- 1629 `_shell_step` Caparazón azul: corriendo a toda velocidad se mete en el caparazón y se desliza a velocida
- 1654 `_leaf_input` 
- 1671 `_tail_hits` El coletazo golpea enemigos y bloques a los lados (zona baja del cuerpo).
- 1700 `_drill_sound` 
- 1722 `_hammer_input` 
- 1779 `_twirl_input` 
- 1794 `_propeller_input` Hélice (StartPropeller del MMIM): pulsar la acción la lanza si no se ha usado en este salt
- 1820 `_mini_gravity` 
- 1848 `_vine_at` 
- 1856 `_try_climb` 
- 1876 `_climb_step` 
- 1918 `_end_climb` 
- 1926 `pick_up` Un objeto agarrable (caparazón parado) se coge pulsando correr; al soltar se lanza.
- 1934 `drop_held` 
- 1944 `_carry_step` 

## scripts/port/mario_model_view.gd  `PortMarioView`  (1854 líneas)
Dibuja a Mario con su modelo 3D y animaciones originales, extraídos del ROM del jugador,
- 38 `_capm` Gorra suelta (la de Luigi si es él y se puede leer).
- 47 `_p` Archivo del personaje elegido (p. ej. "model" → /player/luigi_model_LZ.bin).
- 51 `load_assets` 
- 97 `_ready` 
- 254 `is_active` 
- 275 `_xfade_time` Duración del fundido (s) según las transiciones del Animator de Mario en MMIM: caer → plan
- 298 `_ds_angle` 
- 305 `_turn` 
- 315 `_make` 
- 392 `_find` 
- 420 `_pick_animation` Animación según el estado, con las reglas medidas en el juego original (campo de animación
- 536 `_process` 
- 843 `_make_tail` 
- 871 `_mod_mesh` Malla de MMIM (`<name>.json` + `<name>.png`, vértices en el espacio del modelo de la DS re
- 898 `_mod_arrays` 
- 923 `_tail_pose` 
- 968 `_mm_eyes_tex` 
- 980 `mmim_body_available` True si están los recursos del Mario grande y pequeño propios del MMIM (mmim_large/small.j
- 992 `_joint_offsets` Proporciones propias (Luigi del MMIM, más alto que Mario): cuánto hay que mover la posició
- 1026 `_use_mvl` 
- 1196 `_eyes_shader` 
- 1218 `_blink` Parpadeo como en MvL (MarioPlayerAnimator): cada 3–9 s, entornados, cerrados y entornados 
- 1242 `_mirror_shader` 
- 1268 `_slash_update` 
- 1296 `_mvl_params` Parámetros del Animator como los pone MarioPlayerAnimator.UpdateAnimatorVariables (MvL), a
- 1354 `_mvl_poses` 
- 1379 `_mvl_sample` 
- 1389 `_mvl_props` Objetos de cada poder (AdditionalGameObjects de PowerupVisuals en MvL) y la capa "Addition
- 1419 `_mvl_facing` 
- 1489 `_mmim_params` 
- 1580 `_mmim_poses` 
- 1612 `_mmim_shear` 
- 1623 `_apply_shear` Aplica la cizalla de la pose (K por hueso) en las pieles del modelo: piel = K · global · r
- 1642 `_mmim_sample` 
- 1665 `_mmim_facing` 
- 1728 `c_skid` `skidding` / `turnaround` del PlayerController del MMIM sobre el derrape del port (física 
- 1732 `c_turn` 
- 1745 `_mm_facing_right` 
- 1760 `_mmim_drive_on` 
- 1767 `_mmim_props` Objetos por estado (UpdateAnimatorStates del MMIM) y aspas: propellerVelocity =
- 1794 `_compose` 
- 1802 `_smooth_switch` 
- 1828 `_smooth_flush` 

## scripts/port/mega_meter.gd  `PortMegaMeter`  (87 líneas)
Medidor de Mega Mario con los gráficos originales de `uiStudio/UI_O_1P_game_in_u_ncg.bin`
- 23 `_ready` 
- 38 `_add` 
- 47 `set_value` 
- 60 `show_award` Medido (partida 4): terminado el Mega, el medidor deja paso a un 1-UP por casilla llena du
- 75 `tick` 

## scripts/port/menu/game_over.gd  `PortGameOver`  (35 líneas)
Letrero de Game Over (letra del Wii; sin ella, una etiqueta) sobre fondo negro que aparece poco a poco.
- 11 `_ready` 
- 32 `_process` 

## scripts/port/menu/intro.gd  `PortIntro`  (383 líneas)
Intro del original (Mario y Peach llegan al castillo, cae un rayo, Bowser Jr. se lleva a Peach y
- 59 `load_track` 
- 67 `_ready` 
- 126 `_build_bg` Fondo demo_castle: tres franjas de nubes (como en el título) y los planos free/tikei; todo
- 164 `_pan_max` 
- 172 `_build_flowers` Flores 3D del escenario (s_hana1/2, actores 312): siguen el desplazamiento y se mecen (h1_
- 193 `_build_cloud` Nube de tormenta (actor 305 en (x, y) de T.C, con su tamaño y visibilidad): bolas de humo 
- 219 `_char` models[0] = cuerpo, models[1] = cabeza (se cuelga del hueso face_1); scale: escala del ori
- 245 `_at` Valor interpolado de unas claves [fotograma, v1, v2, ...] (lineal; el giro, columna rot_co
- 263 `_anim_frame` Animación de la escena en el fotograma fr: [nombre, fotograma de la animación].
- 274 `_pose` 
- 297 `_place` 
- 310 `_physics_process` 
- 369 `_unhandled_input` 
- 376 `_finish` 

## scripts/port/menu/main_menu.gd  ``  (1579 líneas)
Menú principal: el concepto aprobado v17 (estilo New Super Mario Bros. Wii), dibujado igual que el
- 61 `_ready` 
- 103 `_wait_bg` 
- 109 `_exit_tree` 
- 115 `_render_models` 
- 172 `_render_flower_frames` Flores del título meciéndose (h1_breeze, 150 fotogramas; se guardan los pares, a 30 por se
- 203 `_flower_viewport` 
- 216 `_pose_flower` 
- 225 `_char_viewport` Personaje en su SubViewport (cámara del concepto: ortográfica de 34 unidades, centro a 14)
- 248 `_pose_char` 
- 254 `_viewport2d` 
- 264 `_viewport` 
- 296 `_game` 
- 300 `_load` 
- 305 `_save` 
- 309 `_opt` 
- 313 `_opt_value` 
- 317 `_apply_settings` 
- 321 `_star_total` 
- 327 `_show` 
- 339 `_build` 
- 361 `_spr` Pieza animada: en vez de pintarse en la imagen fija va encima como nodo.
- 370 `_make_sprites` 
- 404 `_back_out` 
- 409 `_bounce_out` 
- 424 `_hop` Mueve las piezas: entrada, selección que late, moneda que gira, flechas que suben y bajan,
- 428 `_animate` 
- 496 `_screen_title` 
- 515 `image` 
- 519 `_base` 
- 534 `_back` 
- 539 `_key_icon` 
- 555 `_hint` Franja de ayuda con los botones: [["A", "OK"], ...]
- 569 `_button` 
- 586 `_star_counter` 
- 609 `_fit_h` 
- 614 `_mvl_icon` 
- 625 `_mode_icon` 
- 633 `_info_bar` 
- 640 `_screen_game` 
- 658 `_dual` Las dos pantallas del DS una junto a otra (como las capturas del concepto).
- 666 `_capture` Captura propia del jugador (dos pantallas del DS, 256×384) en user://menu_captures/, si la
- 677 `_preview` 
- 699 `_level_top_1_1` Pantalla de arriba del 1-1 al empezar, hecha con el constructor del juego: fondos (con la
- 724 `_bottom_wall` 
- 736 `_opt_summary` 
- 764 `_file_card` 
- 805 `_and_alpha` putalpha(máscara): la tarjeta es opaca, así que el alfa final es la máscara.
- 809 `_file_thumb` 
- 816 `_screen_files` 
- 830 `_nameplate` 
- 842 `_plate2` 
- 852 `_dim` 
- 863 `_place` Personaje (render 1200×1200, suelo en la fila 1105, centro en x=600) con su sombra.
- 886 `_head_top` Fila más alta del personaje (cabeza) en pantalla, con margen para la animación de espera.
- 893 `_tri` 
- 900 `_skin_column` 
- 923 `_screen_player` 
- 955 `_pcard` 
- 971 `_screen_mvl` 
- 1022 `_mvl_char` Personaje 3D (modelo de la ROM con su animación de espera) dentro de su tarjeta, nítido a 
- 1043 `_opt_row` 
- 1066 `_screen_options` 
- 1091 `_process` 
- 1123 `_say` Aviso corto arriba (en la franja del título, sin tapar nada): baja, se queda un momento y 
- 1141 `_toast_step` 
- 1158 `_unhandled_input` 
- 1362 `_go` Cambio de pantalla con fundido (la pantalla nueva se compone mientras está en negro).
- 1416 `_remap_rows` 
- 1426 `_songs` 
- 1436 `_sound_rows` 
- 1445 `_screen_list` Pantalla de lista dentro de Options (reasignar botones, prueba de sonido): como Options, c
- 1470 `_file_dialog` Exportar o importar las partidas (archivo .json) con el diálogo del sistema.
- 1499 `_ds_dialog` Import DS Save: partidas de un .sav de la DS (vidas, monedas, puntos, Monedas Estrella, mu
- 1519 `_next_level` Primer nivel sin terminar del mundo 1 (orden del mapa); si están todos, el 1-1.
- 1528 `_play_intro` Intro a pantalla completa (escalada entera de 256×192 con bandas negras); A/Start la salta
- 1550 `_start` 

## scripts/port/menu/map_dialog.gd  `MapDialog`  (500 líneas)
Cuadro de mensaje del mapa (cartel de Monedas Estrella), como el original:
- 37 `message` 
- 42 `bmg` Texto de un .bmg del ROM; el código 1A de número (largo 6) se cambia por `number`.
- 67 `setup` 
- 107 `hermite` Curva hermite de NW4R (pendientes por fotograma); dos claves en el mismo fotograma = salto
- 126 `_ready` 
- 157 `_tile` 
- 171 `_box_image` 
- 195 `_wii_img` 
- 204 `_grad` 
- 211 `_paint` Pinta `src` (intensidad del canal r, alfa a) estirada en `r` con color lerp(c0, c1, intens
- 235 `_wii_text` 
- 251 `_ready_wii` 
- 298 `_wii_button` Botón P_yesBase_00/P_noBase_00 como nodo propio (para escalarlo con los .brlan): degradado
- 329 `_redraw_wii` 
- 359 `_redraw` 
- 385 `input` Entrada (la pasa el mapa): izquierda/derecha cambian, A acepta, B = No.
- 417 `_wii_process` 
- 438 `_close` 
- 447 `_wii_anim` Aplica las curvas de los .brlan a la ventana, el fondo y los botones (Wii).
- 470 `_physics_process` 

## scripts/port/menu/map_hud.gd  `PortMapHud`  (352 líneas)
Marcadores del mapa del mundo, copiados de la OAM del original (melonDS, mapa del mundo 1):
- 74 `_ready` 
- 102 `_spr` 
- 113 `_anchor` 
- 118 `_shadowed` Como el original: la pieza en (x+1, y+1) y otra vez en (x, y).
- 128 `_wii_reserve` 
- 146 `_wii_top` 
- 164 `_wii_label` 
- 192 `_wii_string` 
- 215 `set_node` Casilla actual: kind = "1".."8", "A", "tower", "castle", "house", "cannon", "start" o "".
- 279 `_mini` 
- 285 `_open_mask` 
- 302 `_build_bottom` 

## scripts/port/menu/map_scene.gd  ``  (139 líneas)
Escena del mapa: el mapa del mundo (256×192, escalado entero y centrado sobre negro) con el
- 8 `_ready` 
- 92 `_scale_for` Escala de dibujo del 3D: la de la ventana (máximo 4 por el equipo de gama baja).
- 96 `_fit` 
- 108 `_play` 

## scripts/port/menu/menu_kit.gd  ``  (470 líneas)
Piezas del menú (concepto aprobado v17, estilo New Super Mario Bros. Wii) dibujadas en Image con
- 26 `wii` 
- 33 `tex` Imagen de una textura del Wii por nombre (busca en gameScene y stockItem).
- 50 `wtex` 
- 57 `_widths` 
- 80 `text` Texto: relleno con degradado (arriba→abajo), borde oscuro según la intensidad del glifo; s
- 125 `textc` 
- 132 `bar` Barra blanca redondeada del Wii (im_miniWindowBar) estirada por el centro y teñida.
- 152 `gloss` Brillo de arriba de los botones del Wii.
- 164 `shadow` 
- 169 `glow` Halo: copia del contorno en un color, desenfocada, con la imagen encima.
- 184 `pill` Botón ovalado con texto centrado (y opcionalmente un icono).
- 197 `frame_img` Recorta (o encaja) una imagen en w×h y la enmarca con esquinas redondeadas.
- 218 `_layers` Capas d_2d_I_M_{back,free,tikei}_demo_castle (512 de ancho, se repiten).
- 236 `_scene` Pinta las capas en una imagen w×192. back: desplazamiento de cada franja de nubes
- 257 `_flower` Flores 3D (s_hana1/2) ya renderizadas a 64×64 (1 px por unidad): opacas donde alfa > 128.
- 285 `title_objs` Logo y "©2006 Nintendo" (OBJ 4 bpp de UI_O_menu_title_logo), en una imagen 256×192.
- 291 `_objs_image` 
- 339 `t_scale` Escala una imagen del título (resolución DS) como la v17: ×4 por bloques y Lanczos.
- 346 `title_parts` Partes del título para animarlo: franjas de nubes que se desplazan (tiras más anchas que l
- 389 `t_flower` Fotograma de una flor (64×64, 1 px por unidad) escalado como el título.
- 396 `ds_top` Fondo de las demás pantallas (la pantalla de arriba del DS en el menú, ampliada ×5).
- 407 `base` Base común: cielo arriba, nivel desenfocado y oscurecido con rayas en medio, suelo abajo y
- 441 `glow_image` Halo amarillo detrás del personaje elegido (solo dentro de la franja central).
- 459 `glow_at` 

## scripts/port/menu/menu_paint.gd  ``  (339 líneas)
Dibujo 2D sobre Image con las mismas operaciones con las que se hizo el concepto aprobado (v17):
- 10 `img` 
- 17 `c8` 
- 22 `comp` Pone src encima de dst (mezcla por alfa), recortando lo que salga.
- 29 `paste` Copia src sobre dst sin mezclar (sustituye los píxeles, alfa incluido).
- 33 `crop` 
- 40 `bbox` Caja de los píxeles con alfa > 0 (como getbbox): [x0, y0, x1, y1] o vacío.
- 44 `trim` 
- 50 `lanczos` Lanczos con alfa premultiplicado.
- 62 `scale` 
- 67 `nearest` Vecino más cercano con el centro del píxel (igual para ampliar y reducir).
- 91 `blocks` Ampliación entera por bloques (vecino más cercano).
- 97 `_premul` 
- 114 `_unpremul` 
- 126 `tint` Tiñe con la luminancia (L de PIL) por un color, y multiplica el alfa.
- 141 `shadow` Sustituye el alfa por alfa·k/255 y el color por negro (base de una sombra).
- 156 `mul_alpha` Multiplica el alfa de i por una máscara (0..255 por píxel, mismo tamaño).
- 164 `alpha_of` 
- 174 `put_alpha` Pone el alfa (sustituye).
- 182 `rr_mask` Máscara de rectángulo redondeado [x0,y0,x1,y1] (incluidos) en una imagen w×h.
- 198 `rrect` Rellena (sin mezclar) un rectángulo redondeado, como ImageDraw.rounded_rectangle.
- 213 `rect` Rellena (sin mezclar) un rectángulo [x0,y0,x1,y1] incluidos.
- 220 `ellipse` Elipse rellena (sin mezclar) en la caja [x0,y0,x1,y1].
- 234 `polygon` Polígono relleno (sin mezclar), con borde opcional.
- 252 `_on_edge` 
- 261 `_line` 
- 272 `_box_radius` 
- 281 `blur` 
- 314 `_box_line` Una pasada de caja sobre line (en el sitio). ext: búfer de trabajo de tamaño n + 2r + 2.
- 332 `brightness` Oscurece como ImageEnhance.Brightness (mezcla con negro; el alfa se conserva).

## scripts/port/menu/pause_menu.gd  `PortPauseMenu`  (98 líneas)
Pausa en el nivel (Esc / Start): Continue o Exit (vuelve al menú guardando vidas y monedas).
- 15 `_ready` 
- 25 `_process` 
- 49 `_open` 
- 59 `_close` 
- 64 `_exit` 
- 73 `_build` 

## scripts/port/menu/world_map.gd  `PortWorldMap`  (1088 líneas)
Mapa del mundo 1 (pantalla de arriba): terreno 3D `map/w1.nsbmd`, caminos `map/w1_move.nsbca`
- 85 `anim_rate` MEDIDO (tabla WMAnimation del ov8 en 0x20E4010): todas las animaciones del mapa a velocida
- 99 `_ready` 
- 173 `_rest_yaw` Cartel de arriba: número del nivel, A (1-A), torre, castillo, casa Toad o la salida.
- 177 `node_kind` 
- 196 `_update_hud` 
- 203 `_path` Puntos de un camino (animación moveNN del original), en el sentido pedido.
- 217 `_compute_nodes` 
- 239 `_is_level` 
- 243 `_cleared` 
- 266 `revealed_paths` 
- 285 `_reachable` Casillas a las que se puede llegar andando por caminos abiertos desde la salida.
- 304 `_build_trees` 
- 317 `_build_props` Objetos de cada casilla (modelos del ROM): punto de nivel, agujero del 1-2, torre, castill
- 415 `_wii_fx` 
- 422 `_glowify` Las partículas del Wii se suman a la imagen (el borde negro de la textura no se ve): aquí 
- 438 `_fx_tex` 
- 449 `_spark` 
- 465 `_ring` 
- 497 `_fx_step` 
- 534 `_plan_reveal` 
- 560 `_add_reveal` Alfa de los materiales (vale también en el renderizador de compatibilidad, sin transparenc
- 570 `_set_fade` 
- 584 `_reveal_step` 
- 639 `_build_mario` 
- 680 `_update_cam` 
- 691 `_open` 
- 709 `_dialog_step` 
- 718 `_open_dialog` 
- 755 `_ask_save` 
- 768 `_build_signs` 
- 810 `_sign_step` 
- 849 `_dust` 
- 861 `_puff` 
- 897 `_level_neighbors` 
- 916 `_build_actors` 
- 958 `_actors_step` 
- 985 `_any_open_path` 
- 992 `_physics_process` 
- 1058 `_unhandled_input` 

## scripts/port/mod_assets.gd  `PortModAssets`  (85 líneas)
Recursos de la copia del jugador de Mario vs Luigi y de MiiBumm's Mega Item Mod (flor de hielo y
- 18 `_char` 
- 30 `root` 
- 52 `available` 
- 56 `tex` 
- 71 `sfx` Sonido de los mods (sfx/<nombre>.wav), o null si no está.
- 79 `json` 

## scripts/port/nds_rom.gd  `NdsRom`  (200 líneas)
Lector mínimo de ROM de Nintendo DS: cabecera, FNT (nombres) y FAT (posiciones).
- 13 `u16` 
- 17 `u32` 
- 21 `open` 
- 34 `_walk_dir` 
- 55 `has_file` 
- 59 `get_file` 
- 69 `lz77` Descompresión LZ77 (tipo 0x10) usada por los gráficos de NSMB DS.
- 111 `get_overlay` Overlay del ARM9 (descomprimido si viene con BLZ, como en NSMB).
- 129 `get_font` Fuente de los textos (NFTR, guardada con LZ77 dentro del ARM9). El ARM9 viene con BLZ hast
- 151 `blz` Descompresión "backward LZ" de los binarios de DS (overlays/ARM9).
- 187 `path_of` Nombre de un archivo a partir de su id (para las tablas del juego, que guardan id − 131).
- 194 `list_dir` 

## scripts/port/nds_sound.gd  `PortSound`  (999 líneas)
Sonido del juego original sacado de la ROM del jugador (`sound_data.sdat`): secuencias SSEQ
- 39 `se` 
- 45 `mod_se` Efecto de Mario vs Luigi / MMIM si el jugador tiene sus recursos; si no, el del DS.
- 68 `wii_se` Efecto que solo existe en NSMB Wii (`wii_name`), tocado con la prioridad y el reproductor 
- 75 `seq_name` Nombre de la secuencia número `idx` del sound_data ("" si no existe).
- 84 `bgm` 
- 107 `_u8` 
- 108 `_u16` 
- 109 `_u32` 
- 110 `_s16` 
- 115 `ensure_loaded` 
- 141 `_str` 
- 148 `_info` 
- 157 `_file` 
- 164 `_wave` 
- 232 `_psg` 
- 268 `_octave` 
- 281 `_bank` 
- 302 `_region` 
- 314 `_read_instr` 
- 336 `_pick` 
- 351 `_ready` 
- 371 `play_bgm` 
- 380 `stop_bgm` 
- 397 `stop_se` Detiene un efecto con liberación (como el juego), no con un corte.
- 408 `play_se` 
- 422 `play_se_at` Efecto por (archivo SSAR, índice), también los que no tienen nombre en el SDAT.
- 475 `_start_seq_by_name` 
- 486 `_start_seq` 
- 494 `_new_track` 
- 501 `_stop_seq` 
- 510 `_physics_process` 
- 533 `_process` 
- 545 `_sound_frame` 
- 605 `_tick` 
- 629 `_varlen` 
- 640 `_command` 
- 799 `_vars` 
- 806 `_var_op` 
- 818 `_var_op2` 
- 838 `_exec_value` Ejecuta un comando cuyo último argumento viene dado (prefijos aleatorio/variable).
- 861 `_skip_command` 
- 882 `_release_track` Las notas ligadas (tie) se sueltan al acabar la pista o al quitar la ligadura.
- 893 `_note_on` 
- 940 `_fall` 
- 947 `_free_voice` 
- 964 `_apply_voice` 

## scripts/port/nitro_anim.gd  `NitroAnim`  (166 líneas)
Animaciones de huesos de Nintendo DS (NSBCA / JNT0) leídas del ROM del jugador.
- 9 `parse` 
- 58 `has` 
- 62 `frames` 
- 66 `_index` 
- 77 `_pos` Posición fraccionaria en los datos de una pista: [muestra, siguiente, fracción]. Las pista
- 91 `_scalar_at` 
- 98 `_scalar` 
- 108 `_rot` 
- 132 `sample` Transform local de cada hueso en el fotograma dado (usa el reposo si no hay curva).

## scripts/port/nitro_font.gd  `NitroFont`  (123 líneas)
Fuente NFTR del juego (RomStore.FONT_FILE): glifos de 2 bits (CGLP), anchos (CWDH) y tabla de
- 25 `shared` 
- 33 `_load` 
- 76 `_glyph` 
- 80 `_adv` 
- 86 `_left` 
- 93 `width` 
- 101 `draw` Dibuja una línea en `img` desde (x, y) (y = arriba de la celda).

## scripts/port/nitro_model.gd  `NitroModel`  (666 líneas)
Lector de modelos 3D de Nintendo DS (NSBMD: MDL0 + TEX0) leídos del ROM del jugador.
- 12 `fx` 
- 16 `s16` 
- 21 `s32` 
- 26 `sx` 
- 32 `namelist` Lista de nombres de Nitro: devuelve [[nombre, offset_de_datos]].
- 45 `basis_from_rows` 
- 50 `pivot_basis` Matriz "pivote" comprimida (ya transpuesta a la convención correcta).
- 76 `parse` 
- 266 `parse_btx` Texturas de un archivo NSBTX (BTX0): nombre -> Image (primera paleta disponible o la indic
- 278 `_parse_object` 
- 303 `_rest_world` 
- 317 `_run_dl` 
- 403 `_parse_tex` 
- 424 `_pal` 
- 434 `ice_skin` Mario de hielo (Mario vs Luigi) y traje de tanuki (MMIM): sus texturas juntan las de la DS
- 474 `_cd` 
- 478 `_decode_texture` 
- 542 `_mirror_image` 
- 562 `_sphere_shader` 
- 581 `posed_bounds` Caja que ocupa el modelo con una pose (transformaciones locales por hueso), para colocar
- 605 `build` 

## scripts/port/nitro_sprite.gd  `PortNitroSprite`  (121 líneas)
Muestra un modelo 3D de NSMB DS (del ROM del jugador) como sprite 2D animado.
- 30 `setup` px <= 0: escala 1:1 (1 unidad del modelo = 1 píxel), que es como el juego dibuja la mayorí
- 50 `play` 
- 60 `_ready` 
- 93 `set_facing` 
- 97 `_process` 

## scripts/port/nsmb_level_builder.gd  `NsmbLevelBuilder`  (865 líneas)
Convierte un curso de NSMB DS (archivos del ROM del jugador) en datos para Godot:
- 62 `config_for` 
- 156 `_init` 
- 160 `_u16` 
- 164 `_file` 
- 168 `build` 
- 372 `_load_tilesets` 
- 394 `_colors` 
- 402 `_parse_objects` 
- 429 `_m16_entry` 
- 443 `_tile_slope` Superficie de un tile con comportamiento de pendiente (TileType::Slope, tipo en el byte ba
- 464 `_behavior` 
- 474 `_kind` 
- 489 `_subtile` 
- 517 `_map16_image` 
- 531 `_map16_image_over` Igual que _map16_image pero sustituyendo los datos de algunos tiles (animaciones).
- 558 `_render_object` 
- 582 `_fill` Reparte inicio / parte repetible / final para llenar n posiciones (como NSMB).
- 605 `_render_slope` 
- 665 `_merge_rects` 
- 720 `_extend_top` Une los triángulos de una misma cuesta (uno por cada 2×1 casillas) en un solo polígono. Se
- 746 `_merge_slope_chain` 
- 784 `_pipe_groups` 
- 817 `_paint_pipes` Las tuberías de NSMB DS no están en los tiles del nivel: el juego las dibuja como polígono
- 833 `_render_background` 

## scripts/port/pause_handler.gd  `PortPauseHandler`  (13 líneas)
Pausa con Esc / Start. Sigue funcionando mientras el árbol está en pausa.
- 6 `_ready` 
- 10 `_process` 

## scripts/port/pipe_body.gd  `PortPipe`  (47 líneas)
Tubería del nivel como cuerpo propio (dibujo: texturas originales de `polygon_unit/I_dokan.nsbtx`).
- 10 `setup` 
- 26 `smash` 

## scripts/port/pipe_wipe.gd  `PortPipeWipe`  (51 líneas)
Cortina negra de las transiciones de tubería del original: un borde ondulado que baja
- 25 `_ready` 
- 37 `_apply` 
- 45 `run` Recorre la cortina fotograma a fotograma (a 60 Hz).

## scripts/port/rom_loader.gd  ``  (78 líneas)
Pantalla inicial: el jugador elige su propio ROM de New Super Mario Bros. (USA).
- 10 `_ready` 
- 53 `_refresh` 
- 67 `_play` 
- 75 `_unhandled_input` 

## scripts/port/rom_store.gd  ``  (361 líneas)
Autoload "RomStore": recibe el ROM del propio jugador, extrae solo los
- 82 `_ready` 
- 88 `is_ready` 
- 95 `get_file` 
- 100 `get_model` Modelo 3D del ROM (se decodifica una vez y se reutiliza).
- 111 `get_obj_sprite` Sprite 2D de objeto (OBJ, 8 bpp) a partir de tiles del ROM y una paleta de 256 colores.
- 137 `get_anim` 
- 144 `forget_rom` 
- 152 `open_picker` 
- 168 `_open_web_picker` 
- 197 `_on_web_file` 
- 203 `_on_files_dropped` 
- 223 `load_rom_path` 
- 233 `load_rom_bytes` 
- 269 `save_cache` 
- 276 `load_cache` 
- 289 `_register_inputs` 
- 330 `_level_tables` 
- 346 `level_table` Archivo del tileset/fondo número `index` según las tablas del juego ("" si no hay).
- 353 `course_names` 

## scripts/port/score_popup.gd  `PortScorePopup`  (68 líneas)
Puntos que salen al pisar enemigos, con los gráficos del juego (`obj/I_score_l_ncg.bin`,
- 20 `glyph` points = -1: cartel "1UP" (glifos 8 y 9 de I_score_l, uno al lado del otro).
- 45 `_ready` 
- 51 `_physics_process` 

## scripts/port/spa_texture.gd  `SpaTexture`  (95 líneas)
Texturas de partículas del original (/particle/*.spa, bloques " TPS"), leídas de la ROM.
- 9 `get_tex` 
- 67 `get_quad` Cuarto de círculo reflejado en las 4 esquinas (como lo pinta el emisor del original).
- 90 `_find` 

## scripts/port/star_coin.gd  `PortStarCoin`  (35 líneas)
Moneda estrella (sprite 235): modelo original `enemy/coin.nsbmd`, girando.
- 11 `_ready` 
- 32 `_process` 

## scripts/port/tile_anim.gd  `PortTileAnim`  (17 líneas)
Reloj global de animaciones de tiles (como en el DS, todo el nivel va sincronizado).
- 5 `frame_for` 

## scripts/port/unity_anim.gd  `PortUnityAnim`  (248 líneas)
Animaciones del Mario de Mario vs Luigi (importadas por tools/import_mod_assets.py) sobre el esqueleto
- 17 `setup` 
- 27 `short_name` Clips del MMIM: también se registran con su nombre corto de la ROM ("mmim:mario_model_mg|r
- 36 `add_short_names` 
- 43 `has` 
- 47 `frames` 
- 53 `_locals` 
- 99 `shear_native` Corrección de cizalla por hueso (matrices K) del clip en el fotograma `frame` (tiempo prop
- 121 `lerp_k` 
- 133 `_d` Matriz de cambio (12 floats del clip) → Transform3D.
- 158 `_fix_table` 
- 168 `_arm_fix` 
- 189 `_flail_right` 
- 206 `_flail_fix` 
- 217 `sample` 
- 241 `sample_native` Muestra el clip en su propio tiempo (fotograma = segundos × 60), sin estirarlo a la duraci

## scripts/port/unity_animator.gd  `PortUnityAnimator`  (323 líneas)
Intérprete del Animator `LargeMario` de Mario vs Luigi, leído tal cual de la copia del jugador
- 36 `setup` 
- 53 `use_size` 
- 58 `play` Animator.Play(nombre): salta al estado sin fundido (HandleDeathAnimation: Play("deadstart"
- 67 `set_trigger` 
- 71 `state_name` 
- 77 `_clip_of` Clip (clave corta) y si repite, del estado `i`.
- 86 `_length` Duración del estado en segundos (Unity: un clip de longitud 0 o un estado vacío cuenta com
- 92 `_speed` 
- 102 `_cond_ok` 
- 116 `_exit_ok` 
- 127 `_has_trigger` 
- 134 `_check` 
- 167 `update` Avanza `dt` segundos. `pose_now` devuelve la pose mezclada actual (para congelarla si una
- 221 `layers_to_draw` Lo que hay que dibujar: [{key, frame (60/s), loop}] del destino, el origen (o pose congela
- 229 `_sample_info` 
- 245 `toggles` Valores de m_IsActive de la capa de objetos para el estado actual (nombre de objeto -> boo
- 268 `_resolve` Destinos >= 30000 son nodos de entrada/salida de submáquinas (selectores): su primera tran
- 287 `short_name` Nombre corto de un clip (sin prefijos del FBX ni "mmim:"), para casar con los nombres de l
- 295 `xfade` Duración en segundos del fundido que el Animator usa al pasar de un estado cuyo clip es `f

## scripts/port/walker.gd  `PortWalker`  (633 líneas)
Enemigo caminante genérico. "goomba": se aplasta. "koopa": se vuelve caparazón
- 56 `_ready` 
- 111 `_build_views` 
- 129 `_physics_process` 
- 288 `_shell_step` 
- 324 `_bump_enemy` ¿Hay suelo justo debajo del centro de los pies? El original apoya al Goomba/Koopa en un so
- 334 `_center_ground` 
- 345 `_ledge_step` Caída desde un borde con el sensor central: sin colisiones del cuerpo, con la pared compro
- 377 `_small_bump` Altura del escalón si todo lo que ha tocado de lado está a menos de 3 px de los pies (0 si
- 386 `_low_step` 
- 399 `_update_views` 
- 416 `_dummy_big` 
- 424 `_ground_ahead` 
- 447 `touch_test` 
- 471 `_on_body` 
- 534 `_award` 
- 550 `_squash` 
- 560 `knock_out` 
- 583 `_respawn_reset` 
- 607 `_carried_step` Llevado por Mario: sigue sus manos (o su cabeza con `head_carry`).
- 620 `released` Mario lo suelta: lanzado sale como una patada, si no se queda parado.
- 631 `debug_state` 

## scripts/port/wide_hud.gd  `PortWideHud`  (359 líneas)
HUD de la vista ancha, al estilo de New Super Mario Bros. Wii, con texturas de la copia del
- 32 `_ready` 
- 57 `_icon` 
- 68 `_mip` 
- 77 `_shadowed` Sombra suave debajo de cada pieza para que se lea sobre fondos claros.
- 91 `_text` Texto con las cifras del Wii. Como en la maqueta (hud_wii_v3): `pos` es el borde de la tin
- 126 `_build_box` 
- 168 `set_values` 
- 198 `item_icon` Textura del icono de reserva para `kind` (null si no hay).
- 229 `mega_recolor` Rojo del sombrero → amarillo-naranja; manchas blancas del sombrero → rojo. La cara (blanca
- 274 `_render_model` Icono de un objeto que el Wii no tiene: su modelo 3D original de la DS dibujado una vez, c
- 325 `_wii_style` Contorno oscuro (20, 14, 14) de `r` px alrededor de lo opaco.
- 339 `_outlined` 

## scripts/port/wii_assets.gd  `PortWiiAssets`  (317 líneas)
Lee recursos de la copia del jugador de New Super Mario Bros. Wii (carpeta extraída con Dolphin:
- 12 `root` 
- 26 `available` 
- 31 `_u32` 
- 35 `_u16` 
- 40 `arc` Archivos de un .arc (U8): nombre -> bytes.
- 63 `texture` Textura de un .tpl dentro de un .arc (primera imagen).
- 80 `_c565` 
- 84 `decode` 
- 148 `glyph` Glifo de la fuente de números/letras del HUD (mj2d01_marioFont_64_IA4.brfnt).
- 182 `breft_tex` Textura de un .breft (efectos del Wii, p. ej. Effect/effect_wnmario_map.breft): cabecera d
- 209 `font_glyph` 
- 276 `_find` 
- 284 `_cmap` 
- 311 `_find_from` 

## scripts/port/wii_sound.gd  `PortWiiSound`  (352 líneas)
Efectos de sonido "modernizados" con New Super Mario Bros. Wii, leídos de la copia del jugador
- 23 `_default_enabled` 
- 45 `_u32` 
- 49 `_u16` 
- 53 `_ref` 
- 57 `available` 
- 92 `wants` 
- 99 `_file` Bytes de un archivo del BRSAR: [datos, ondas] (primer grupo que lo contiene).
- 116 `seq` Secuencia traducida a SSEQ (little-endian) para el motor de DS.
- 135 `_convert` 
- 201 `_swap24` 
- 208 `bank` Banco sintético con el formato de PortSound: {"instr": {n: {...}}, "wars": []}.
- 229 `_be32` 
- 233 `_region` 
- 241 `lazy_wave` 
- 248 `_inst` 
- 273 `_sub` 
- 280 `wave` Onda de un RWAR (PCM8, PCM16 o DSP-ADPCM) como AudioStreamWAV.

## scripts/port/world_1_1.gd  ``  (1048 líneas)
Escena del 1-1 construida en tiempo de ejecución a partir del ROM del jugador.
- 66 `_ready` 
- 97 `_area_bgm` Música de la zona. 1-1 y su sala están medidas; el resto se elige por tileset (provisional
- 125 `_default_bottom` 
- 140 `_place_bottom` 
- 180 `_use_reserve` 
- 199 `_unhandled_input` 
- 212 `_unhandled_key_input` 
- 223 `_cycle_reserve` E: elige el objeto de la reserva (flor de hielo y Super Hoja solo si están los recursos de
- 232 `_build_ui` 
- 276 `_reveal` 
- 283 `_tex` 
- 287 `_build_world` 
- 461 `spawn_star_coin` Bandera de la meta: modelo 3D original (`obj_goal_flag`) colgado a la izquierda del mástil
- 471 `set_midway` 
- 477 `set_goal` 
- 494 `_add_goal_flag` 
- 520 `_add_block` 
- 529 `_spawn_item` 
- 542 `add_score` Puntos medidos en el original: moneda 100, moneda estrella 1000, pisotón 200 en cadena.
- 553 `_on_star_coin` 
- 564 `spawn_coin_at` Moneda en una celda (las del tileset y el sprite 57 "Coin"): mismo gráfico animado del ROM
- 574 `_add_coin` 
- 583 `_physics_process` 
- 628 `_entrance` 
- 637 `_check_pipes` Entradas de tubería: tipo 3 = boca hacia arriba (pulsar abajo encima), tipo 5 = boca later
- 693 `_go_through` 
- 704 `_door_model` Puertas: MEDIDO (capturas de A07_1 y A08_1): las que llevan a otra zona (la sala del jefe)
- 709 `enter_door` Entra por una puerta (ver PortDoor) y, con la pantalla ya cortándose, llama a `then`.
- 722 `_load_dest` 
- 754 `_reach_goal` 
- 777 `_freeze_world` Pausa del mundo mientras Mario se transforma en Mega (o vuelve); Mario sigue con su animac
- 791 `_on_shrunk` 
- 817 `_on_dying` En el original todo el nivel se congela mientras Mario está quieto al morir (30 fotogramas
- 831 `_on_died` 
- 866 `_game_over` Game Over: letrero, se guardan 5 vidas en el archivo y se vuelve al menú (como en la DS, s
- 885 `_update_hud` 
- 900 `_goal_frame` Tras aterrizar del mástil (medido): a los 112 fotogramas el reloj baja 3 unidades por foto
- 948 `_end_level` 
- 993 `_add_goal_base_edge` Medido: la base del mástil para a Mario 1 px antes que una casilla normal (a x = base − 8)
- 1004 `_reload` 
- 1015 `warp_to` Salida especial (sprite 155): misma transición que una tubería, sin animación de tubería.
- 1035 `_arrive_on_vine` Llegada trepando (entrada tipo 21, destino de la planta del 1-1): Mario aparece agarrado a

