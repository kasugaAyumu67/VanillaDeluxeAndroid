class_name PortWorldMap
extends Node2D
## Mapa del mundo 1 (pantalla de arriba): terreno 3D `map/w1.nsbmd`, caminos `map/w1_move.nsbca`
## (move00…move22: una animación por camino, como en el original) y Mario andando entre casillas.
## MEDIDO (RAM del original en el mapa, tabla de mundos en 0x20E79C4): casillas, sus conexiones
## [destino, camino, banderas] (bits 0-1 = dirección 0 arriba 1 derecha 2 abajo 3 izquierda;
## 0x40 = el camino se recorre al revés) y los caminos con cartel de Monedas Estrella (5).
## Caminos (nodos moveNN del terreno) ocultos hasta abrirse, como en el original (con una partida
## nueva sólo el de la salida): se ve el que toca un nivel terminado y los que siguen por cruces.
## Puntos de nivel (map_point.nsbtp): salida point_start, terminado point_clear, alcanzable rojo,
## sin alcanzar point_ng. Árboles y setas: w1_tree con su animación.
## APROXIMADO: el seguimiento de la cámara (suavizado) y los desbloqueos
## (un camino hacia delante se abre al terminar el nivel de la casilla).

const WorldScript := preload("res://scripts/port/world_1_1.gd")

signal play_level(code: String)
signal back

const NODES := [
	[0, [[1, 0, 0x1]]],
	[1, [[0, 0, 0x43], [2, 1, 0x1], [17, 21, 0x2]]],
	[2, [[1, 1, 0x43], [3, 2, 0x1], [18, 10, 0x0]]],
	[3, [[2, 2, 0x43], [14, 3, 0x1], [8, 11, 0x2]]],
	[13, [[14, 4, 0x43], [5, 5, 0x1], [9, 12, 0x0]]],
	[4, [[4, 5, 0x43], [15, 6, 0x1], [10, 13, 0x2]]],
	[5, [[15, 7, 0x43], [16, 8, 0x1], [13, 17, 0x0]]],
	[14, [[16, 9, 0x43]]],
	[18, [[3, 11, 0x40]]],
	[16, [[4, 12, 0x43]]],
	[19, [[5, 13, 0x40]]],
	[17, [[12, 14, 0x41]]],
	[9, [[15, 15, 0x42], [11, 14, 0x3], [16, 16, 0x1]]],
	[18, [[6, 17, 0x43]]],
	[20, [[3, 3, 0x43], [4, 4, 0x1], [18, 22, 0x40]]],
	[20, [[5, 6, 0x43], [6, 7, 0x2], [12, 15, 0x0]]],
	[20, [[6, 8, 0x42], [12, 16, 0x40], [7, 9, 0x1]]],
	[23, [[1, 21, 0x40]]],
	[17, [[2, 10, 0x43], [14, 22, 0x1]]],
]
## Caminos con cartel de Monedas Estrella (en la tabla de caminos: 5 monedas, bandera 2).
const SIGN_PATHS := [11, 13, 15, 17]
## Casas Toad: tipo de casilla → curso. NSMB-Code-Reference (StageNodes y Game::ToadHouses):
## 18 verde = 1UP (I01), 17 roja = objeto (I02), 19 amarilla = Mega (I03), 23 azul = fondos (I04).
const HOUSE_CODES := {18: "I01", 17: "I02", 19: "I03", 23: "I04"}
var houses_done: Array = []
var _house_code := ""
const LEVELS := {1: "A01", 2: "A02", 3: "A03", 4: "A07", 5: "A04", 6: "A05", 7: "A08", 12: "A06"}
## MEDIDO (melonDS): en el original ARRIBA es la dirección 2 y ABAJO la 0 (en el 1-3, ARRIBA va al
## cartel de la casa verde; en el cruce tras el 1-4, ABAJO va al 1-A).
const DIRS := {"ui_up": 2, "ui_right": 1, "ui_down": 0, "ui_left": 3}

var node := 0
var cleared := {}
var star_coins := 0   # Monedas Estrella que se pueden gastar (recogidas − gastadas)
var signs: Array = []   # caminos de cartel ya pagados
signal sign_opened(path: int)
var who := "mario"
var lives := 5
var show_bottom := false
## Vista ancha (384×216, como los niveles con el HUD del Wii): misma escala de píxeles que la DS,
## se ve más mapa a los lados y arriba/abajo.
var wide := false
## Resolución interna del 3D (×N): se dibuja a la escala de la ventana para que no se vea pixelado.
var render_scale := 1
const WIDE := Vector2i(384, 216)
var hud := PortMapHud.new()
var _sv := SubViewport.new()
var _cam := Camera3D.new()
var _mario := Node3D.new()
var _body := Node3D.new()   # giro de Mario (el padre lo inclina hacia la cámara)
var _skel: Skeleton3D
var _rests := []
var _anim: NitroAnim
var _moves: NitroAnim
var _pos := {}          # casilla -> Vector3
var _walk: Array = []   # puntos del camino en curso
var _yaw_target := 0.0
var _anim_name := ""
var _entering := -1   # fotogramas desde que se pulsó entrar al nivel
const ENTER_FADE := 40
var _anim_t := 0.0
## MEDIDO (tabla WMAnimation del ov8 en 0x20E4010): todas las animaciones del mapa a velocidad 1,0
## (quieto = small_wait, andar = walk, empiezan desde su primer fotograma).
func anim_rate(_n: String) -> float:
	return 1.0

const TURN_STEP := PI / 8.0
## MEDIDO (comparando capturas con el original): la casa Toad va 30 unidades detrás de su casilla,
## y en la casilla se ve un punto (negro si aún no se llega, rojo si se llega).
const HOUSE_OFF := Vector3(0, 0, -30)
const FORT_OFF := Vector3(0, 0, -30)   # MEDIDO (captura de melonDS con el mundo avanzado): torre como las casas; -40 y -50 se alejan del original
var _wi := 0
var _to := -1
var _f := 0
var _out := TextureRect.new()


func _ready() -> void:
	_sv.size = (WIDE if wide else Vector2i(256, 192)) * render_scale
	_sv.own_world_3d = true
	_sv.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	add_child(_sv)
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.background_mode = Environment.BG_COLOR
	env.environment.background_color = Color8(120, 200, 248)
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color.WHITE
	env.environment.ambient_light_energy = 0.75
	_sv.add_child(env)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-50, -20, 0)
	sun.light_energy = 0.5
	_sv.add_child(sun)
	_moves = RomStore.get_anim("/map/w1_move.nsbca")
	var hide := []
	var shown := revealed_paths()
	if seen_all:   # partida sin la lista: lo abierto ya se vio (se guarda para la próxima)
		seen_paths = shown.keys()
		paths_seen.emit.call_deferred(seen_paths)
	for i in 23:
		if not shown.has(i) or not seen_paths.has(i):
			hide.append("move%02d" % i)
	_plan_reveal(shown)
	var _ov := {"~hide_bones": hide, "@alpha": 1}
	_ov["@texmtx"] = 1   # MEDIDO (comparando con el original): sin la matriz/recorte de textura salían
	                     # triángulos pálidos en el suelo y caminos que el original no muestra
	var terrain := RomStore.get_model("/map/w1.nsbmd", 0, _ov)
	if terrain:
		_sv.add_child(terrain.build())
	var plan := _reveal
	_reveal = []
	for r in plan:   # un modelo por camino nuevo, para que aparezcan de uno en uno
		_add_reveal(r)
	_build_trees()
	_compute_nodes()
	_build_props()
	_build_signs()
	_build_actors()
	_build_mario()
	_cam.fov = 36.0 if not wide else rad_to_deg(2.0 * atan(tan(deg_to_rad(18.0)) * WIDE.y / 192.0))
	_sv.add_child(_cam)
	_out.texture = _sv.get_texture()
	_out.scale = Vector2.ONE / render_scale
	_out.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	add_child(_out)
	hud.wii = wide   # DS (dos pantallas): todo del original; vista ancha: recursos del Wii
	hud.screen = Vector2(WIDE) if wide else Vector2(256, 192)
	hud.reserve = WorldScript.reserve
	var pts := []
	var open_paths := revealed_paths()
	for a in NODES.size():
		for c in NODES[a][1]:
			if open_paths.has(c[1]) and c[1] != 0:   # el de la salida ya está en la máscara de partida nueva
				pts.append(_path(c[1], false))
	hud.revealed_points = pts
	add_child(hud)
	hud.bottom.position.y = 192
	hud.bottom.visible = show_bottom
	_mario.position = _pos.get(node, Vector3.ZERO)
	_body.rotation.y = 0.0
	_yaw_target = 0.0
	_update_cam(true)
	_update_hud()


## Cartel de arriba: número del nivel, A (1-A), torre, castillo, casa Toad o la salida.
## Hacia dónde mira Mario parado. MEDIDO (melonDS, partida nueva, comparando capturas del 1-1 a los
## 40-450 f de llegar con giros de 0° a 180°: el mejor es 90°): sigue mirando hacia donde andaba y
## la animación small_wait (180 f, velocidad 1,0 en la tabla del ov8 0x20E4010) gira la cabeza y el
## cuerpo. Al empezar, de frente a la cámara.
func _rest_yaw(_i: int) -> float:
	return _body.rotation.y


func node_kind(i: int) -> String:
	if i == 0:
		return "start"
	var code: String = LEVELS.get(i, "")
	if code in ["A01", "A02", "A03", "A04", "A05"]:
		return str(int(code.substr(1)))
	match code:
		"A06": return "A"
		"A07": return "tower"
		"A08": return "castle"
	if int(NODES[i][0]) in [17, 18, 19, 23]:
		return "house"
	if int(NODES[i][0]) == 16:
		return "cannon"
	if int(NODES[i][0]) == 20:
		return "fork"   # MEDIDO (OAM de melonDS en el cruce tras el 1-3): "W1-" + punto (tile 51, paleta 3)
	return ""


func _update_hud() -> void:
	var code: String = LEVELS.get(node, "")
	var got: Array = cleared.get(code, [])
	hud.set_node(node_kind(node), code != "", got, star_coins, lives, _pos.get(node, Vector3.ZERO))


## Puntos de un camino (animación moveNN del original), en el sentido pedido.
func _path(i: int, reverse: bool) -> Array:
	var name := "move%02d" % i
	if _moves == null or not _moves.anims.has(name):
		return []
	var n := int(_moves.anims[name].frames)
	var pts := []
	for fr in n:
		var t: Array = _moves.sample(name, fr, [Transform3D()])
		pts.append((t[0] as Transform3D).origin)
	if reverse:
		pts.reverse()
	return pts


func _compute_nodes() -> void:
	_pos[0] = Vector3.ZERO
	var todo := [0]
	while not todo.is_empty():
		var a: int = todo.pop_front()
		for c in NODES[a][1]:
			var b: int = c[0]
			if _pos.has(b):
				continue
			var p := _path(c[1], (c[2] & 0x40) != 0)
			if p.is_empty():
				continue
			_pos[b] = p[p.size() - 1]
			if not _pos.has(a):
				_pos[a] = p[0]
			todo.append(b)
	# la casilla de salida es el principio del primer camino
	var p0 := _path(0, false)
	if not p0.is_empty():
		_pos[0] = p0[0]


func _is_level(i: int) -> bool:
	return LEVELS.has(i)


func _cleared(i: int) -> bool:
	return cleared.has(LEVELS.get(i, ""))


## Caminos que se ven: los que tocan un nivel terminado y, desde ahí, los que siguen por cruces
## (casillas que no son nivel ni salida). Los secretos y los de monedas estrella, sólo si se abren.
## MEDIDO (melonDS: se marca cada nivel como superado y se lee la partida): caminos que abre la
## salida normal de cada nivel del mundo 1. Los de las casas Toad y el resto no se abren así
## (carteles de Monedas Estrella, salidas secretas…).
const UNLOCKS := {1: [1], 2: [2], 3: [3, 4], 4: [5], 5: [6, 7], 6: [8, 9], 12: [9, 14, 16], 7: []}
## MEDIDO (melonDS: meta secreta tocada con la casilla puesta, partida leída): la del 1-2 (A02_2
## x 1344) abre 10, 22 y 4 (casa roja, atajo al cruce y a la torre); la de la torre (A07_3), el 12
## (cañón). La casilla queda con banderas 0xC0 (la normal, 0xD0). La casa azul (21): al acabar el juego.
const SECRET_UNLOCKS := {2: [10, 22, 4], 4: [12]}
var secrets: Array = []
var normal: Array = []   # niveles con la salida normal hecha
var game_done := false
## Caminos ya enseñados: los nuevos (recién abiertos) se revelan con la animación del original.
var seen_paths: Array = []
var seen_all := false
signal paths_seen(paths: Array)


func revealed_paths() -> Dictionary:
	var out := {0: true}   # el camino de la salida al 1-1 se ve siempre (partida nueva)
	for n in UNLOCKS:
		if normal.has(LEVELS.get(n, "")):
			for pth in UNLOCKS[n]:
				out[pth] = true
	for n in SECRET_UNLOCKS:
		if secrets.has(LEVELS[n]):
			for pth in SECRET_UNLOCKS[n]:
				out[pth] = true
	if game_done:
		out[21] = true
	# Carteles de Monedas Estrella ya pagados.
	for pth in signs:
		out[pth] = true
	return out


## Casillas a las que se puede llegar andando por caminos abiertos desde la salida.
func _reachable() -> Dictionary:
	var seen := {0: true}
	var todo := [0]
	var open := revealed_paths()   # sin _open(): ese abre el cartel
	while not todo.is_empty():
		var a: int = todo.pop_front()
		for c in NODES[a][1]:
			if open.has(c[1]) and not seen.has(c[0]):
				seen[c[0]] = true
				todo.append(c[0])
	return seen


## Árboles y setas del mapa (w1_tree, en coordenadas del mundo) meciéndose.
var _trees: Skeleton3D
var _tree_rests := []
var _tree_anim: NitroAnim


func _build_trees() -> void:
	var m := RomStore.get_model("/map/w1_tree.nsbmd", 0, {"@alpha": 1})
	if m == null:
		return
	_trees = m.build()
	_sv.add_child(_trees)
	for b in m.bones:
		_tree_rests.append(b.rest)
	_tree_anim = RomStore.get_anim("/map/w1_tree.nsbca")


## Objetos de cada casilla (modelos del ROM): punto de nivel, agujero del 1-2, torre, castillo y
## casas Toad (kinoko r/g/b/p según el tipo de casilla 16-19).
func _build_props() -> void:
	# la casa roja junto al 1-2 es la de tipo 17 (captura del original); el resto de colores, a ojo
	# Tipos de casilla (NSMB-Code-Reference, WorldmapNodeType): 13 torre, 14 castillo, 16 cañón
	# (sin modelo propio en /map), 17 casa roja, 18 verde, 19 amarilla ("big"), 23 azul ("ao1")
	var by_type := {13: "/map/w1_tower.nsbmd", 14: "/map/w1_castle.nsbmd",
		17: "/map/w1_kinoko_r.nsbmd", 18: "/map/w1_kinoko_g.nsbmd", 19: "/map/w1_kinoko_b.nsbmd", 23: "/map/w1_kinoko_a.nsbmd"}
	var reach := _reachable()
	var shown := revealed_paths()
	for i in NODES.size():
		if not _pos.has(i):
			continue
		var t: int = NODES[i][0]
		# MEDIDO (captura del original, partida nueva): la casa azul (tipo 23, junto al 1-1) no se ve
		# mientras su camino (move21) está cerrado.
		if t == 23 and not NODES[i][1].any(func(c): return shown.has(c[1])):
			continue
		# mariowiki: la casa Toad desaparece del mapa una vez jugada.
		if HOUSE_CODES.has(t) and houses_done.has(i):
			continue
		var path := ""
		if by_type.has(t):
			path = by_type[t]
		elif LEVELS.has(i) or i == 0:   # la salida lleva su punto (point_start)
			path = "/map/map_point.nsbmd"
		if path == "":
			continue
		# punto de nivel: texturas de map_point.nsbtp (point_start c5.4, point_clear c5.1, point_ng c5.3;
		# el rojo c5.2 es el de un nivel al que se puede llegar y aún no se ha terminado)
		var ov := {}
		# La bandera de la torre solo aparece cuando la torre está superada (original: sin bandera antes).
		if t == 13 and not cleared.has(LEVELS.get(i, "")):
			ov["~hide_bones"] = ["flag", "flag2"]
		if path == "/map/map_point.nsbmd":
			if i == 0:
				ov = {"point_c5.1": "point_c5.4", "pal:point_c5.1": "point_c5.4.tga"}
			elif not _cleared(i):
				ov = {"point_c5.1": "point_c5.2" if reach.has(i) and not _rv_to.has(i) else "point_c5.3"}
		var m := RomStore.get_model(path, 0, ov)
		if m == null:
			continue
		var n: Node3D = m.build()
		n.position = _pos[i] - Vector3(0, 6, 0)   # MEDIDO: los puntos van en el suelo (y 0); las casillas (Mario) en y 6
		if path.contains("kinoko_") or t == 13 or t == 14:
			n.position += HOUSE_OFF if path.contains("kinoko_") else FORT_OFF
			var pt := RomStore.get_model("/map/map_point.nsbmd", 0, {"point_c5.1": "point_c5.2" if reach.has(i) and not _rv_to.has(i) else "point_c5.3"})
			if pt:
				var pn: Node3D = pt.build()
				pn.position = _pos[i] - Vector3(0, 6, 0)
				_sv.add_child(pn)
				if _rv_to.has(i):
					_rv_point[i] = pn
		elif _rv_to.has(i):
			_rv_point[i] = n
		_sv.add_child(n)
		# Casas Toad: el tejado de color va sobre la casa de madera (w1_kinoko_p), como en el original.
		if path.contains("kinoko_"):
			var wood := RomStore.get_model("/map/w1_kinoko_p.nsbmd")
			if wood:
				var wn: Node3D = wood.build()
				wn.position = n.position
				_sv.add_child(wn)


## --- Caminos nuevos al volver de un nivel ------------------------------------------------------
## MEDIDO (melonDS, 1-2 terminado, capturas cada 10 f): tras el fundido (30 f) la cámara se acerca
## (×1,3; SE_SYS_ZOOM_IN) y va por el camino nuevo hasta la casilla siguiente en ~80 f con un brillo
## en la punta (SE_OBJ_NEW_ROAD); el camino aparece poco a poco (~140 f); al llegar, el punto negro
## pasa a rojo (SE_SYS_NEW_POINT); a los ~160 f la cámara vuelve a Mario (~20 f, SE_SYS_ZOOM_OUT).
## APROXIMADO: el aro del punto nuevo (no está hecho) y el brillo (el de los bloques, I_kirakira).
const RV_WAIT := 30
const RV_PAN := 80
const RV_FADE := 140
const RV_OUT := 160
const RV_ZOOM := 1.0 / 1.3
var _reveal: Array = []    # [camino, desde, hasta]
var _rv_to := {}           # casillas que aparecen
var _rv_point := {}        # casilla -> punto (para ponerlo rojo)
var _rv_mesh: Array = []
var _rv_i := 0
var _rv_t := -RV_WAIT
var _zoom := 1.0
var _focus = null          # Vector3 al que mira la cámara (null = Mario)
var _fx: Array = []        # [nodo, edad, tipo]
var _pop: Array = []       # [punto nuevo, edad]
## MEDIDO (capturas cada 2 f): el punto rojo crece en ~6 f; un aro rosa plano sale de él y se
## abre a ~2 veces mientras se apaga (~16 f); brillos rosas suben por la punta del camino.
## Texturas de /particle/spl_coursesel.spa (partículas del mapa): brillo rosa 20-27 (fotogramas),
## aro 7 (un cuarto, reflejado a las 4 esquinas).
const SPA := "/particle/spl_coursesel.spa"


## Vista ancha: efectos del Wii (Effect/effect_wnmario_map.breft): brillo wmy_cs_anm_kira01-10,
## aro wmy_cs_ring02 (un cuarto reflejado), nube wmy_cs_anm_smoke01-09 (texturas de 64 px).
## Tamaño, color y tiempos: los medidos en la DS (decidido: el mapa es el de la DS y las medidas
## del .breff del Wii son para la cámara de otro mapa; solo cambia el dibujo).
const WII_FX := "Effect/effect_wnmario_map.breft"


func _wii_fx() -> bool:
	return wide and PortWiiAssets.available()


static var _glow := {}
## Las partículas del Wii se suman a la imagen (el borde negro de la textura no se ve): aquí se
## pasa la intensidad al alfa para pintarlas con mezcla normal.
static func _glowify(t: Texture2D) -> Texture2D:
	if t == null:
		return null
	if _glow.has(t):
		return _glow[t]
	var im := t.get_image()
	im.convert(Image.FORMAT_RGBA8)
	for y in im.get_height():
		for x in im.get_width():
			var c := im.get_pixel(x, y)
			im.set_pixel(x, y, Color(1, 1, 1, c.r * c.a))
	var out := ImageTexture.create_from_image(im)
	_glow[t] = out
	return out


func _fx_tex(kind: String, i: int) -> Texture2D:
	if _wii_fx():
		match kind:
			"spark": return _glowify(PortWiiAssets.breft_tex(WII_FX, "wmy_cs_anm_kira%02d" % (1 + i % 10)))
			"smoke": return _glowify(PortWiiAssets.breft_tex(WII_FX, "wmy_cs_anm_smoke%02d" % (1 + mini(i, 8))))
	match kind:
		"spark": return SpaTexture.get_tex(SPA, i)
		"smoke": return SpaTexture.get_tex(SPA, 35 + i)
	return null


func _spark(at: Vector3, base := 20) -> void:
	var sp := Sprite3D.new()
	sp.texture = _fx_tex("spark", base if not _wii_fx() else 0)
	sp.set_meta("base", base)
	if _wii_fx():
		sp.modulate = Color8(248, 140, 190) if base == 20 else Color8(255, 240, 150)
	sp.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	sp.pixel_size = 0.25 if _wii_fx() else 0.6
	sp.shaded = false
	sp.no_depth_test = true
	sp.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	sp.position = at + Vector3(randf_range(-6, 6), randf_range(2, 8), randf_range(-4, 4))
	_sv.add_child(sp)
	_fx.append([sp, 0, "spark"])


func _ring(at: Vector3) -> void:
	var mi := MeshInstance3D.new()
	var pm := PlaneMesh.new()
	pm.size = Vector2.ONE
	mi.mesh = pm
	var mat := StandardMaterial3D.new()
	mat.albedo_texture = SpaTexture.get_quad(SPA, 7)
	if _wii_fx():   # aro del Wii: un cuarto reflejado a las 4 esquinas, rosado
		var q := PortWiiAssets.breft_tex(WII_FX, "wmy_cs_ring02")
		if q:
			var qi := q.get_image()
			qi.convert(Image.FORMAT_RGBA8)
			var w := qi.get_width()
			var full := Image.create(w * 2, w * 2, false, Image.FORMAT_RGBA8)
			for y in w:
				for x in w:
					var c := qi.get_pixel(x, y) * Color(1.0, 0.7, 0.8)
					full.set_pixel(x, y, c)
					full.set_pixel(2 * w - 1 - x, y, c)
					full.set_pixel(x, 2 * w - 1 - y, c)
					full.set_pixel(2 * w - 1 - x, 2 * w - 1 - y, c)
			mat.albedo_texture = ImageTexture.create_from_image(full)
	mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
	mat.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED
	mat.render_priority = -1
	mat.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	mi.material_override = mat
	mi.position = at + Vector3(0, 0.5, 0)
	_sv.add_child(mi)
	_fx.append([mi, 0, "ring"])


func _fx_step() -> void:
	if not _pop.is_empty():
		_pop[1] += 1
		(_pop[0] as Node3D).scale = Vector3.ONE * minf(1.0, 0.3 + 0.7 * _pop[1] / 6.0)
		if _pop[1] >= 6:
			_pop = []
	for e in _fx.duplicate():
		e[1] += 1
		var n: Node3D = e[0]
		if e[2] == "spark":
			n.position.y += 0.25
			var b0: int = n.get_meta("base", 20)
			(n as Sprite3D).texture = _fx_tex("spark", e[1] / 2) if _wii_fx() else SpaTexture.get_tex(SPA, b0 + mini(7 if b0 == 20 else 3, e[1] / 2))
			(n as Sprite3D).modulate.a = clampf((16 - e[1]) / 6.0, 0.0, 1.0)
			if e[1] >= 16:
				n.queue_free()
				_fx.erase(e)
		elif e[2] == "dust":
			(n as Sprite3D).texture = _fx_tex("smoke", e[1] * 3 / 4) if _wii_fx() else SpaTexture.get_tex(SPA, 35 + mini(2, e[1] / 4))   # bola, aro, aro de puntos
			if e[1] >= 12:
				n.queue_free()
				_fx.erase(e)
		elif e[2] == "puff":   # nube blanca (spl_coursesel 35-40), ~16 f
			(n as Sprite3D).texture = _fx_tex("smoke", e[1] / 2) if _wii_fx() else SpaTexture.get_tex(SPA, 35 + mini(5, e[1] / 3))
			(n as Sprite3D).modulate.a = clampf((18 - e[1]) / 6.0, 0.0, 1.0)
			if e[1] >= 18:
				n.queue_free()
				_fx.erase(e)
		else:
			var k: float = e[1] / 16.0
			n.scale = Vector3.ONE * lerpf(30.0, 66.0, k)
			((n as MeshInstance3D).material_override as StandardMaterial3D).albedo_color.a = 1.0 - k
			if e[1] >= 16:
				n.queue_free()
				_fx.erase(e)


func _plan_reveal(shown: Dictionary) -> void:
	var fresh := {}
	for pth in shown:
		if not seen_paths.has(pth):
			fresh[pth] = true
	if fresh.is_empty():
		return
	# por orden desde la casilla de Mario (BFS por caminos ya vistos y nuevos)
	var seen := {node: true}
	var todo := [node]
	while not todo.is_empty():
		var a: int = todo.pop_front()
		for c in NODES[a][1]:
			if seen.has(c[0]) or not shown.has(c[1]):
				continue
			seen[c[0]] = true
			todo.append(c[0])
			if fresh.has(c[1]):
				_reveal.append([c[1], a, c[0], (c[2] & 0x40) != 0])
				_rv_to[c[0]] = true
				fresh.erase(c[1])
	for pth in fresh:   # sin conexión con Mario: se dan por vistos sin animación
		seen_paths.append(pth)


## Alfa de los materiales (vale también en el renderizador de compatibilidad, sin transparency).
func _add_reveal(r: Array) -> void:
	var one := RomStore.get_model("/map/w1.nsbmd", 0, {"~only_bones": ["move%02d" % r[0]], "@alpha": 1, "@texmtx": 1})
	var pn: Node3D = one.build() if one else Node3D.new()
	_set_fade(pn, 0.0)
	_sv.add_child(pn)
	_rv_mesh.append(pn)
	_reveal.append(r)
	_rv_to[r[2]] = true


func _set_fade(n: Node, a: float) -> void:
	n.visible = a > 0.0
	for mi in n.find_children("*", "MeshInstance3D", true, false):
		var mesh: Mesh = (mi as MeshInstance3D).mesh
		for i in mesh.get_surface_count():
			var mat := mesh.surface_get_material(i) as StandardMaterial3D
			if mat == null:
				continue
			if not mat.has_meta("a0"):
				mat.set_meta("a0", mat.albedo_color.a)
				mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
			mat.albedo_color.a = float(mat.get_meta("a0")) * a


func _reveal_step() -> void:
	_rv_t += 1
	if _rv_t <= 0:
		return
	if _rv_i >= _reveal.size():   # vuelta a Mario
		var k := float(_rv_t) / 20.0
		_zoom = lerpf(RV_ZOOM, 1.0, minf(k, 1.0))
		_focus = null
		if _rv_t >= 20:
			_reveal = []
			_rv_mesh = []
			_rv_to.clear()
			_rv_i = 0
			paths_seen.emit(seen_paths)
			_sign_zoomed = false
			if _save_ask:   # tras abrir un cartel (o pasar torre/castillo) el original pregunta si guardar
				_save_ask = false
				_ask_save()
		return
	var r: Array = _reveal[_rv_i]
	if _rv_i == 0 and _rv_t == 1 and not _sign_zoomed:
		PortSound.se("SE_SYS_ZOOM_IN")
	if _rv_t == 1:
		PortSound.se("SE_OBJ_NEW_ROAD")
	_zoom = lerpf(_zoom, RV_ZOOM, 0.3)
	var pts := _path(r[0], r[3])
	if not pts.is_empty():
		var head: Vector3 = pts[mini(pts.size() - 1, int(float(_rv_t) / RV_PAN * pts.size()))]
		# MEDIDO (capturas): la cámara recorre ~la mitad del camino (Mario queda a la izquierda)
		_focus = (pts[0] as Vector3).lerp(head, 0.5)
		if _rv_t <= RV_PAN and _rv_t % 3 == 1:
			_spark(head)
	_set_fade(_rv_mesh[_rv_i], minf(1.0, float(_rv_t) / RV_FADE))
	if _rv_t == RV_PAN and _rv_point.has(r[2]):
		PortSound.se("SE_SYS_NEW_POINT")
		var old: Node3D = _rv_point[r[2]]
		var red := RomStore.get_model("/map/map_point.nsbmd", 0, {"point_c5.1": "point_c5.2"})
		if red and not _cleared(r[2]):
			var rn: Node3D = red.build()
			rn.position = old.position
			_sv.add_child(rn)
			old.queue_free()
			_pop = [rn, 0]
			_ring(rn.position)
			for k in 4:
				_spark(rn.position + Vector3(0, 6, 0))
	var last := _rv_i == _reveal.size() - 1
	if _rv_t >= (RV_OUT if last else RV_FADE):
		seen_paths.append(r[0])
		_rv_i += 1
		_rv_t = 0
		if last:
			PortSound.se("SE_SYS_ZOOM_OUT")


func _build_mario() -> void:
	var pl := "luigi" if who == "luigi" else "mario"
	var body := RomStore.get_model("/player/%s_model_LZ.bin" % pl, MARIO_MODEL)
	var head := RomStore.get_model("/player/%s_head_cap_LZ.bin" % pl, MARIO_MODEL, {"@texmtx": 1})
	_anim = RomStore.get_anim("/player/pl_map_LZ.bin")   # MEDIDO (RAM): animaciones del mapa (small_wait, walk, run)
	if body == null:
		return
	_sv.add_child(_mario)
	_mario.add_child(_body)
	_mario.rotation.x = -atan2(CAM_OFF.y, CAM_OFF.z) * MARIO_TILT
	_skel = body.build()
	_body.add_child(_skel)
	if head:
		var att := BoneAttachment3D.new()
		_skel.add_child(att)
		att.bone_name = "face_1"
		att.add_child(head.build())
	for b in body.bones:
		_rests.append(b.rest)
	_mario.scale = Vector3.ONE * MARIO_K


## MEDIDO: en el mapa va el modelo pequeño (partida nueva: Mario pequeño) a escala 1 (silueta
## igual a la del original en la salida: 14×17 px) con las animaciones de pl_map (small_wait, walk).
## MEDIDO (capturas, partida nueva): Mario pequeño = modelo 1 a escala 1. Grande (con poder):
## modelo 0; APROXIMADO su escala (1,3), sin captura del original con Mario grande.
var MARIO_MODEL := 0 if WorldScript.carry_big else 1
var MARIO_K := 1.3 if WorldScript.carry_big else 1.0
## Mario se inclina hacia la cámara (en el original se le ve de frente, no desde arriba).
const MARIO_TILT := 0.0
## MEDIDO (cámara del mapa, actor 322 en la RAM): mira a (x acotada, 9, z) desde 336 unidades,
## 49,2° por encima (posición = objetivo + (0; 254,46; 219,43)); x acotada a [-285, 544] en el mundo 1.
## MEDIDO (melonDS): con Mario en el 1-5 (z −64) y en el 1-A (z +64) la imagen del mapa es la
## misma salvo Mario: la cámara no sigue la profundidad en el mundo 1 (se queda en la fila del medio).
const CAM_Z := Vector2(0, 0)
const CAM_OFF := Vector3(0, 254.46, 219.43)
const WIDE_ZOOM := 0.88   # vista ancha: un poco más cerca que el DS (a petición, no medido)
const CAM_Y := 9.0
const CAM_X := Vector2(-285, 544)


func _update_cam(snap := false) -> void:
	var c: Vector3 = _mario.position if _focus == null else _focus
	c.x = clampf(c.x, CAM_X.x, CAM_X.y)
	c.y = CAM_Y
	if _focus == null:   # las animaciones (caminos, cartel) sí se acercan a lo que enseñan
		c.z = clampf(c.z, CAM_Z.x, CAM_Z.y)
	var want := c + CAM_OFF * (WIDE_ZOOM if wide else 1.0) * _zoom
	_cam.position = want if snap else _cam.position.lerp(want, 0.15)
	_cam.look_at(_cam.position - CAM_OFF, Vector3.UP)


func _open(_from: int, c: Array) -> bool:
	if revealed_paths().has(c[1]):
		return true
	# MEDIDO (melonDS): los caminos 11, 13, 15 y 17 tienen cartel; al ir hacia él, a los 34 f sale
	# el cuadro "You need 5 Star Coins…" (Yes/No, empieza en No). Con Yes se pagan 5 (SE_SYS_STAR_COIN_DEC)
	# y el camino se enseña; sin 5 monedas sale "You don't have enough Star Coins!".
	if c[1] in SIGN_PATHS and revealed_paths().has(_any_open_path(_from)) and _dialog == null and _dialog_wait < 0:
		_dialog_wait = 34
		_dialog_path = [c[1], _from, c[0], (c[2] & 0x40) != 0]
		return false
	return false


var _dialog: MapDialog
var _dialog_wait := -1
var _dialog_path: Array = []


func _dialog_step() -> void:
	if _dialog_wait < 0:
		return
	_dialog_wait -= 1
	if _dialog_wait >= 0:
		return
	_open_dialog()


func _open_dialog() -> void:
	_dialog = MapDialog.new()
	var enough := star_coins >= 5
	_dialog.setup(MapDialog.message(6 if enough else 10), [MapDialog.message(0), MapDialog.message(1)] if enough else [])
	if wide:
		_dialog.position = Vector2(WIDE - Vector2i(256, 192)) / 2.0
		_dialog.wii = PortWiiAssets.available()   # vista ancha: la ventana del Wii
	add_child(_dialog)
	_dialog.closed.connect(func(choice: int):
		_dialog = null
		if choice == 0 and enough:
			_sign_t = 0)


## --- Cartel de Monedas Estrella (/map/map_dragon.nsbmd, animación "dragon") -------------------
## MEDIDO (melonDS, capturas cada 4 f tras aceptar, camino 11): el cartel está sobre el camino a
## ~15 unidades de la casilla 3 (comparado con captura: el tablero en y 69-82); a los ~12 f brillos y se pagan las
## 5 monedas; a los ~68 f la cámara se acerca; a los ~76 f el cartel sale volando (animación del
## .nsbca) y al acabar queda una nube; luego el camino se revela como siempre y, al volver la
## cámara, el juego pregunta "Save?" (Yes/No).
## El .nsbtp del cartel alterna tdora_n.1 y tdora_n.2, que en el modelo apuntan a la misma textura y
## paleta (comprobado: mismos desplazamientos en TEX0): no cambia nada, no hace falta aplicarlo.
## MEDIDO (melonDS: pie del tablero en pantalla con Mario en las casillas 3, 5, 6 y 12, pasado
## al suelo con la cámara del port): [casilla o cruce de donde se cuenta, distancia por el camino].
const SIGN_AT := {11: [3, 16.0], 13: [5, 16.0], 15: [15, 29.3], 17: [6, 53.3]}
var _sign_nodes := {}      # camino -> Skeleton3D del cartel
var _sign_anim: NitroAnim
var _sign_rests := []
var _sign_t := -1
var _save_ask := false
var _sign_zoomed := false
## World flags TowerFinished/FortressFinished (NSMB-Code-Reference: «Triggers the save screen»):
## al volver de pasar una torre o un castillo el mapa pregunta "Save?" (tras enseñar los caminos).
var ask_save := false
var _ask_t := 0


func _ask_save() -> void:
	_dialog = MapDialog.new()
	_dialog.setup(MapDialog.message(7), [MapDialog.message(0), MapDialog.message(1)])
	_dialog.save_mode = true
	if wide:
		_dialog.position = Vector2(WIDE - Vector2i(256, 192)) / 2.0
		_dialog.wii = PortWiiAssets.available()
	add_child(_dialog)
	_dialog.saving.connect(func(): save_requested.emit())
	_dialog.closed.connect(func(_choice: int): _dialog = null)
signal save_requested


func _build_signs() -> void:
	var mdl := RomStore.get_model("/map/map_dragon.nsbmd")
	_sign_anim = RomStore.get_anim("/map/map_dragon.nsbca")
	if mdl == null:
		return
	_sign_rests = []
	for b in mdl.bones:
		_sign_rests.append(b.rest)
	var open := revealed_paths()
	for pth in SIGN_PATHS:
		if open.has(pth):
			continue
		var ends := []
		for i in NODES.size():
			for c in NODES[i][1]:
				if c[1] == pth:
					ends.append(i)
		if ends.is_empty():
			continue
		var from: int = SIGN_AT.get(pth, [ends.min()])[0]
		var dist: float = SIGN_AT.get(pth, [0, 16.0])[1]
		var pts := _path(pth, false)
		if pts.is_empty():
			continue
		if (pts[0] as Vector3).distance_to(_pos[from]) > (pts[-1] as Vector3).distance_to(_pos[from]):
			pts.reverse()
		var at: Vector3 = pts[-1]
		var acc := 0.0
		for k in range(1, pts.size()):
			var seg := (pts[k] as Vector3).distance_to(pts[k - 1])
			if acc + seg >= dist:
				at = (pts[k - 1] as Vector3).lerp(pts[k], (dist - acc) / seg)
				break
			acc += seg
		var n: Skeleton3D = mdl.build()
		n.position = at
		# MEDIDO (capturas): el cartel mira a la cámara (no se ve aplastado desde arriba)
		n.basis = Basis(Vector3.RIGHT, -atan2(CAM_OFF.y, CAM_OFF.z))
		_sv.add_child(n)
		_sign_nodes[pth] = n


func _sign_step() -> void:
	if _sign_t < 0:
		return
	_sign_t += 1
	var pth: int = _dialog_path[0]
	var sg: Skeleton3D = _sign_nodes.get(pth)
	var at: Vector3 = sg.position if sg else _pos[_dialog_path[1]]
	if _sign_t == 12:
		star_coins -= 5
		signs.append(pth)
		sign_opened.emit(pth)
		PortSound.se("SE_SYS_STAR_COIN_DEC")
		_update_hud()
		for k in 6:
			_spark(at + Vector3(0, 14, 0), 12 + k % 8)
	if _sign_t == 68:
		PortSound.se("SE_SYS_ZOOM_IN")
	if _sign_t >= 68:
		_zoom = lerpf(_zoom, RV_ZOOM, 0.3)
		_focus = (_focus if _focus != null else _mario.position).lerp(at, 0.3)
	var nf: int = int(_sign_anim.frames("dragon")) if _sign_anim and _sign_anim.has("dragon") else 60
	var fr := _sign_t - 76
	if sg and fr >= 0 and fr < nf and _sign_anim:
		var poses: Array = _sign_anim.sample("dragon", fr, _sign_rests)
		for i in poses.size():
			sg.set_bone_pose(i, poses[i])
	if fr == nf:
		_puff(at)
		if sg:
			sg.queue_free()
			_sign_nodes.erase(pth)
	if fr == nf + 10:
		_sign_t = -1
		_save_ask = true
		_sign_zoomed = true
		_add_reveal(_dialog_path)
		_rv_t = 0   # la cámara ya está cerca: sin espera ni segundo acercamiento


func _dust(at: Vector3) -> void:
	var sp := Sprite3D.new()
	sp.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	sp.pixel_size = 0.275 if _wii_fx() else 0.55
	sp.shaded = false
	sp.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	sp.texture = _fx_tex("smoke", 0)
	sp.position = at
	_sv.add_child(sp)
	_fx.append([sp, 0, "dust"])


func _puff(at: Vector3) -> void:
	var sp := Sprite3D.new()
	sp.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	sp.pixel_size = 0.3 if _wii_fx() else 0.6
	sp.shaded = false
	sp.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
	sp.position = at + Vector3(0, 6, 0)
	_sv.add_child(sp)
	_fx.append([sp, 0, "puff"])


## --- Bloques ? voladores del mapa (MainSave.wmActors, tipo FlyingBlock) --------------------------
## MEDIDO (melonDS, 24 vueltas al mapa): en una partida nueva están en las casillas 3 y 6; cada vez
## que se vuelve de un nivel cada uno pasa a una casilla de nivel vecina (los cruces no cuentan) al
## azar, solo entre 3, 4, 5, 6 y 12 y nunca en la del otro. Al cargar el mapa vuela de la vieja a la
## nueva (~72 f del 1-3 a la torre) y luego se queda flotando. Si Mario entra al nivel donde está,
## dentro sale el bloque rojo (sprite 117) y al golpearlo desaparece del mapa.
## Modelo /enemy/pata_block.nsbmd (animación "swing") con la sombra /map/map_shadow.nsbmd.
## APROXIMADO: la espera antes de volar, la trayectoria (recta) y la vuelta alrededor de la casilla.
const FLYING_START := [3, 6]
const FLYING_NODES := [3, 4, 5, 6, 12]
const FLY_WAIT := 60
const FLY_FRAMES_3_4 := 72.0
const FLY_HEIGHT := 22.0
static var returned := false   # se vuelve de un nivel (los bloques se mueven)
var actors: Array = []
var move_actors := false
var actors_fixed: Array = []   # huecos que acaban de volver por puntos: no se mueven
signal actors_moved(actors: Array)
var _act_nodes: Array = []    # [Node3D raíz, Skeleton3D bloque, rests, Skeleton3D sombra, rests sombra]
var _act_from: Array = []
var _act_t := 0
var _blk_anim: NitroAnim
var _shd_anim: NitroAnim


func _level_neighbors(n: int) -> Array:
	var out := []
	var seen := {n: true}
	var todo := [n]
	while not todo.is_empty():
		var a: int = todo.pop_front()
		for c in NODES[a][1]:
			var b: int = c[0]
			if seen.has(b):
				continue
			seen[b] = true
			if LEVELS.has(b):
				if b in FLYING_NODES:
					out.append(b)
			elif NODES[b][0] == 20:   # cruce: se sigue
				todo.append(b)
	return out


func _build_actors() -> void:
	_act_from = actors.duplicate()
	if move_actors:
		var taken := []
		for i in actors.size():
			var a: int = actors[i]
			if a < 0 or i in actors_fixed:
				taken.append(a)
				continue
			var opts := _level_neighbors(a).filter(func(x): return not actors.has(x) and not taken.has(x))
			if not opts.is_empty():
				actors[i] = opts[randi() % opts.size()]
			taken.append(actors[i])
		actors_moved.emit(actors)
	# El bloque del mapa es el rojo: textura y paleta block_tex.2 (del .nsbtp)
	var blk := RomStore.get_model("/enemy/pata_block.nsbmd", 0, {"block_tex.1": "block_tex.2", "pal:block_tex.1_pl": "block_tex.2_pl"})
	var shd := RomStore.get_model("/map/map_shadow.nsbmd", 0, {"@alpha": 1})
	_blk_anim = RomStore.get_anim("/enemy/pata_block.nsbca")
	_shd_anim = RomStore.get_anim("/map/map_shadow.nsbca")
	for i in actors.size():
		if actors[i] < 0 or blk == null:
			_act_nodes.append(null)
			continue
		var root := Node3D.new()
		var b: Skeleton3D = blk.build()
		b.position.y = FLY_HEIGHT
		root.add_child(b)
		var br := []
		for bo in blk.bones:
			br.append(bo.rest)
		var sh: Skeleton3D = shd.build() if shd else null
		var sr := []
		if sh:
			sh.position.y = 0.5
			root.add_child(sh)
			for bo in shd.bones:
				sr.append(bo.rest)
		root.position = _pos[_act_from[i]]
		_sv.add_child(root)
		_act_nodes.append([root, b, br, sh, sr])


func _actors_step() -> void:
	_act_t += 1
	var d34: float = (_pos[3] as Vector3).distance_to(_pos[4])
	for i in _act_nodes.size():
		var e = _act_nodes[i]
		if e == null:
			continue
		var a: Vector3 = _pos[_act_from[i]]
		var b: Vector3 = _pos[actors[i]]
		var fdur := maxf(1.0, FLY_FRAMES_3_4 * a.distance_to(b) / maxf(d34, 1.0))
		var k := clampf(float(_act_t - FLY_WAIT) / fdur, 0.0, 1.0)
		# MEDIDO (capturas cada 8 f): ya en su casilla da vueltas alrededor de ella con la sombra
		# debajo. APROXIMADO: radio 14 y una vuelta cada 96 f.
		var orbit := Vector3(sin(_act_t * TAU / 96.0), 0, cos(_act_t * TAU / 96.0)) * 14.0 * clampf((_act_t - FLY_WAIT - fdur) / 20.0, 0.0, 1.0)
		(e[0] as Node3D).position = a.lerp(b, k) + orbit
		if b.x != a.x or b.z != a.z:
			(e[1] as Node3D).rotation.y = atan2(b.x - a.x, b.z - a.z) if k > 0.0 and k < 1.0 else 0.0
		if _blk_anim and _blk_anim.has("swing"):
			var poses: Array = _blk_anim.sample("swing", _act_t % maxi(1, _blk_anim.frames("swing")), e[2])
			for j in poses.size():
				(e[1] as Skeleton3D).set_bone_pose(j, poses[j])
		if e[3] and _shd_anim and _shd_anim.has("shadow"):
			var sp: Array = _shd_anim.sample("shadow", _act_t % maxi(1, _shd_anim.frames("shadow")), e[4])
			for j in sp.size():
				(e[3] as Skeleton3D).set_bone_pose(j, sp[j])


func _any_open_path(n: int) -> int:
	for c in NODES[n][1]:
		if revealed_paths().has(c[1]):
			return c[1]
	return -1


func _physics_process(_d: float) -> void:
	_f += 1
	# pequeño: small_wait y walk (los mismos para Luigi); grande: wait/walk o L_wait/L_walk
	var big_l := MARIO_MODEL == 0 and who == "luigi"
	var name := "small_wait" if MARIO_MODEL == 1 else ("L_wait" if big_l else "wait")
	if not _reveal.is_empty():
		_reveal_step()
	_fx_step()
	_actors_step()
	if ask_save:
		_ask_t += 1
		if not _reveal.is_empty():
			_save_ask = true   # se pregunta al acabar de enseñar los caminos
			ask_save = false
		elif _ask_t >= 40 and _dialog == null:
			ask_save = false
			_ask_save()
	_dialog_step()
	_sign_step()
	if _entering >= 0:
		# Entrar al nivel: animación course_in (índice 4 de la tabla WMAnimation, velocidad 1,0) y
		# SE_SYS_COURSE_IN. MEDIDO (melonDS, capturas cada 8 f): se gira hacia la cámara en ~16 f y el
		# fundido a negro empieza ~40 f después de pulsar (negro del todo a ~64 f).
		name = "course_in"
		_body.rotation.y = move_toward(_body.rotation.y, 0.0, PI / 32.0)   # MEDIDO: ~16 f para 90°
		_entering += 1
		if _entering == ENTER_FADE:
			play_level.emit(_house_code if _house_code != "" else LEVELS[node])
	elif not _walk.is_empty():
		name = "L_walk" if big_l else "walk"
		var target: Vector3 = _walk[_wi]
		var dv := target - _mario.position
		if Vector2(dv.x, dv.z).length() > 0.01:
			_body.rotation.y = atan2(dv.x, dv.z)
		_mario.position = target
		# MEDIDO (capturas cada 2 f): al andar suelta una nubecita blanca a los pies, detrás, cada ~12 f;
		# se deshace en un aro de puntos en ~12 f (spl_coursesel 35-37) y se queda en su sitio.
		if _wi % 12 == 4:
			var back := Vector3(sin(_body.rotation.y), 0, cos(_body.rotation.y)) * -4.0
			_dust(_mario.position + back + Vector3(0, 2, 0))
		_wi += 1
		if _wi >= _walk.size():
			_walk = []
			node = _to
			_yaw_target = _rest_yaw(node)
			_update_hud()
	elif absf(angle_difference(_body.rotation.y, _yaw_target)) > 0.001:
		var d := angle_difference(_body.rotation.y, _yaw_target)
		_body.rotation.y += clampf(d, -TURN_STEP, TURN_STEP)
	if _anim and _anim.anims.has(name) and _skel:
		if name != _anim_name:
			_anim_name = name
			_anim_t = 0.0
		var nf := maxi(1, int(_anim.anims[name].frames))
		var fr := mini(int(_anim_t), nf - 1) if name == "course_in" else int(_anim_t) % nf
		var poses: Array = _anim.sample(name, fr, _rests)
		_anim_t += anim_rate(name)
		for i in poses.size():
			_skel.set_bone_pose(i, poses[i])
	_update_cam()
	if _trees and _tree_anim and _tree_anim.anims.has("tree"):
		var tp: Array = _tree_anim.sample("tree", _f % maxi(1, int(_tree_anim.anims.tree.frames)), _tree_rests)
		for i in tp.size():
			_trees.set_bone_pose(i, tp[i])


func _unhandled_input(e: InputEvent) -> void:
	if _dialog != null:
		for a in ["ui_left", "ui_right", "ui_accept", "ui_cancel"]:
			if e.is_action_pressed(a):
				_dialog.input(a)
		if e.is_action_pressed("jump"):
			_dialog.input("ui_accept")
		return
	if _entering >= 0 or not _reveal.is_empty() or _dialog_wait >= 0 or _sign_t >= 0:
		return
	if not _walk.is_empty():
		return
	for a in DIRS:
		if e.is_action_pressed(a):
			for c in NODES[node][1]:
				if (c[2] & 3) == DIRS[a] and _open(node, c):
					_walk = _path(c[1], (c[2] & 0x40) != 0)
					_wi = 0
					_to = c[0]
					return
	if e.is_action_pressed("ui_accept") or e.is_action_pressed("jump"):
		if not LEVELS.has(node) and HOUSE_CODES.has(NODES[node][0]) and not houses_done.has(node) and _entering < 0 and _walk.is_empty():
			_house_code = HOUSE_CODES[NODES[node][0]]
			_entering = 0
			PortSound.se("SE_SYS_COURSE_IN_L" if who == "luigi" else "SE_SYS_COURSE_IN")
		elif LEVELS.has(node) and _entering < 0 and _walk.is_empty():
			_entering = 0
			PortSound.se("SE_SYS_COURSE_IN_L" if who == "luigi" else "SE_SYS_COURSE_IN")
	elif e.is_action_pressed("ui_cancel"):
		back.emit()
