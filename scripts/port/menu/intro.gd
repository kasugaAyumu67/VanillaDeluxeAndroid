class_name PortIntro
extends Node2D
## Intro del original (Mario y Peach llegan al castillo, cae un rayo, Bowser Jr. se lleva a Peach y
## Mario lo persigue). Todo sale de la ROM: fondo demo_castle (como el título), modelos y animaciones
## de la intro (pl_ttl opm_*, peach_ttl opp_*, koopajr_ttl opj_*), nube de tormenta (thunder_jugem)
## y música BGM_OPENING_DEMO1/2.
## Todo MEDIDO en el original (melonDS, RAM de los actores de la escena 305-312 en cada fotograma,
## tools/emu/intro_track.py -> data/intro_track.json): posición, giro, escala, animación (nombre,
## fotograma y velocidad) de Mario (308), Peach (309) y Bowser Jr. (306); posición, tamaño y
## visibilidad de la nube (305); desplazamiento del escenario (las flores 312 lo siguen 1:1, las
## matas igual, el castillo ×0,4 y el cielo ×0,2) y fundidos (entrada 2-34, salida 1628-1660).
## APROXIMADO: la forma de la nube, el dibujo del rayo y el humo de la torre (sprites 2D).
## Se salta con A, Start o clic. Al acabar emite `finished`.

signal finished

const TRACK_PATH := "res://data/intro_track.json"
var T := {}
var LENGTH := 1712
## Rayos (MEDIDO, brillo de las capturas): la pantalla baja al 73 % en estos tramos y suena el
## trueno al empezar cada uno. El primero deja la torre humeando.
const STRIKES := [[527, 535], [576, 583], [624, 631]]
const THUNDER_AT := 527
const MUSIC2_AT := 760
const FADE_IN := [2, 34]
const FADE_OUT := [1628, 1660]
## Escalas del original (fx 4096 = 1): flores y nube; los personajes llevan la suya en el JSON.
const FLOWERS := ["s_hana1", "s_hana2"]
## Desplazamiento de cada plano respecto al de las matas (medido por correlación en las capturas).
const PAN_FREE := 0.4
const PAN_BACK := 0.2

var f := 0
var _sv := SubViewport.new()
var _chars := {}
var _flowers: Array = []
var _flower_anim: NitroAnim = null
var _bg_back: Array[TextureRect] = []
var _bg_front: Array[TextureRect] = []
var _ground := TextureRect.new()
var _flash := ColorRect.new()
var _black := ColorRect.new()
var _cloud := Node2D.new()
var _puffs: Array[Sprite2D] = []
var _smoke: Array[Texture2D] = []
var _tower: Array[Sprite2D] = []
## Punta de la torre del castillo en pantalla (después del desplazamiento del escenario).
const TOWER := Vector2(196, 66)
## Fila desde la que el suelo (plano de las matas) tapa a los modelos: Mario se mete detrás al
## alejarse hacia el castillo (medido: con los pies en y=160 se ve entero, con y=179 no se ve).
const GROUND_Y := 160
var _out := TextureRect.new()
var _done := false
var who := "mario"
## Resolución interna (×N): el 3D y los planos se dibujan a la escala de la ventana.
var render_scale := 1
## Vista ancha (16:9): se ve 43 px más del escenario a cada lado (342×192).
var wide := false
var EX := 0
var W := 256


static func load_track() -> Dictionary:
	var fa := FileAccess.open(TRACK_PATH, FileAccess.READ)
	if fa == null:
		return {}
	var d = JSON.parse_string(fa.get_as_text())
	return d if d is Dictionary else {}


func _ready() -> void:
	T = load_track()
	LENGTH = int(T.get("length", LENGTH))
	EX = 43 if wide else 0
	W = 256 + 2 * EX
	_sv.size = Vector2i(W, 192) * render_scale
	_sv.canvas_item_default_texture_filter = Viewport.DEFAULT_CANVAS_ITEM_TEXTURE_FILTER_NEAREST
	_sv.own_world_3d = true
	_sv.transparent_bg = true
	_sv.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	add_child(_sv)
	_build_bg()
	var cam := Camera3D.new()
	cam.projection = Camera3D.PROJECTION_ORTHOGONAL
	cam.size = 192.0
	cam.position = Vector3(128, 96, 200)
	cam.far = 1000.0
	_sv.add_child(cam)
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.background_mode = Environment.BG_CANVAS   # el fondo 2D (capa -1) detrás de los modelos
	env.environment.background_canvas_max_layer = -1
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color(1, 1, 1)
	env.environment.ambient_light_energy = 0.7
	_sv.add_child(env)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-40, -30, 0)
	sun.light_energy = 0.6
	_sv.add_child(sun)
	var pl := "luigi" if who == "luigi" else "mario"
	_chars.M = _char([RomStore.get_model("/player/%s_model_LZ.bin" % pl, 0), RomStore.get_model("/player/%s_head_cap_LZ.bin" % pl, 0, {"@texmtx": 1})],
		[RomStore.get_anim("/player/pl_ttl_LZ.bin"), RomStore.get_anim("/player/pl_%s_LZ.bin" % pl)], 2.0)
	_chars.P = _char([RomStore.get_model("/enemy/peach.nsbmd")], [RomStore.get_anim("/enemy/peach_ttl.nsbca"), RomStore.get_anim("/enemy/peach.nsbca")], 1.125)
	_chars.J = _char([RomStore.get_model("/enemy/koopa_jr.nsbmd")], [RomStore.get_anim("/enemy/koopajr_ttl.nsbca"), RomStore.get_anim("/enemy/koopajr.nsbca")], 1.125)
	_build_flowers()
	_build_cloud()
	_out.texture = _sv.get_texture()
	_out.scale = Vector2.ONE / render_scale
	_out.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	add_child(_out)
	var front := CanvasLayer.new()   # dentro del SubViewport, por encima de los modelos 3D
	front.layer = 1
	front.scale = Vector2.ONE * render_scale
	_sv.add_child(front)
	front.add_child(_ground)
	_flash.color = Color(1, 1, 1, 0)
	_flash.size = Vector2(W, 192)
	add_child(_flash)
	_black.color = Color(0, 0, 0, 1)
	_black.size = Vector2(W, 192)
	add_child(_black)
	if PortSound.instance == null:
		add_child(PortSound.new())
	if PortSound.instance:
		PortSound.instance.play_bgm("BGM_OPENING_DEMO1")


## Fondo demo_castle: tres franjas de nubes (como en el título) y los planos free/tikei; todo se
## desplaza con el escenario (PAN_BACK, PAN_FREE y 1:1). El suelo del plano tikei (filas desde
## GROUND_Y) va además delante de los modelos.
func _build_bg() -> void:
	var K = load("res://scripts/port/menu/menu_kit.gd")
	var Ls: Dictionary = K._layers()
	var layer := CanvasLayer.new()
	layer.layer = -1
	layer.scale = Vector2.ONE * render_scale
	layer.offset = Vector2(EX * render_scale, 0)
	_sv.add_child(layer)
	var maxpan := _pan_max()
	if Ls.get("back") != null:
		var back: Image = Ls.back
		for b in [[0, 64], [64, 104], [104, 192]]:
			var strip := back.get_region(Rect2i(0, 288 + b[0], back.get_width(), b[1] - b[0]))
			var tex := ImageTexture.create_from_image(strip)
			for rep in 3:
				var tr := TextureRect.new()
				tr.texture = tex
				tr.position = Vector2(rep * back.get_width(), b[0])
				layer.add_child(tr)
				_bg_back.append(tr)
	for n in [["free", 477, PAN_FREE], ["tikei", 425, 1.0]]:
		var L: Image = Ls.get(n[0])
		if L == null:
			continue
		var wd := W + int(ceil(maxpan * float(n[2]))) + 1
		var reg := Image.create(wd, 192, false, L.get_format())
		for x in wd:
			reg.blit_rect(L, Rect2i(posmod(x - EX + int(n[1]), L.get_width()), 288, 1, 192), Vector2i(x, 0))
		var tr := TextureRect.new()
		tr.texture = ImageTexture.create_from_image(reg)
		tr.set_meta("k", n[2])
		layer.add_child(tr)
		_bg_front.append(tr)
		if n[0] == "tikei":
			_ground.texture = ImageTexture.create_from_image(reg.get_region(Rect2i(0, GROUND_Y, wd, 192 - GROUND_Y)))
			_ground.position.y = GROUND_Y
			_ground.set_meta("k", 1.0)


func _pan_max() -> float:
	var m := 0.0
	for k in T.get("pan", []):
		m = maxf(m, float(k[1]))
	return m


## Flores 3D del escenario (s_hana1/2, actores 312): siguen el desplazamiento y se mecen (h1_breeze).
func _build_flowers() -> void:
	_flower_anim = RomStore.get_anim("/enemy/s_hana.nsbca")
	var fl: Array = T.get("F", [])
	for i in mini(fl.size(), FLOWERS.size()):
		var m := RomStore.get_model("/enemy/%s.nsbmd" % FLOWERS[i], 0)
		if m == null:
			continue
		var sk = m.build()
		var piv := Node3D.new()
		piv.add_child(sk)
		piv.scale = Vector3.ONE * float(fl[i].get("scale", 1.0))
		_sv.add_child(piv)
		var rests := []
		for b in m.bones:
			rests.append(b.rest)
		_flowers.append({"pivot": piv, "skel": sk, "rests": rests, "x": float(fl[i].x), "y": float(fl[i].y),
			"len": int(fl[i].get("len", 150))})


## Nube de tormenta (actor 305 en (x, y) de T.C, con su tamaño y visibilidad): bolas de humo del ROM
## (obj/I_kemuri_l, paleta 1 de I_enemy) oscurecidas. APROXIMADO: la forma (4 grandes y 2 pequeñas).
func _build_cloud() -> void:
	for fr in 4:
		_smoke.append(RomStore.get_obj_sprite("/obj/I_kemuri_l_ncg.bin", fr * 16, 4, 4, "/obj/I_enemy_ncl.bin", 1))
	var layer := CanvasLayer.new()
	layer.layer = -1
	layer.scale = Vector2.ONE * render_scale
	layer.offset = Vector2(EX * render_scale, 0)
	_sv.add_child(layer)
	layer.add_child(_cloud)
	for o in [[-12, -2, 1.0], [0, -6, 1.0], [12, -3, 1.0], [4, 4, 0.9], [-28, 2, 0.45], [-36, 3, 0.35]]:
		var sp := Sprite2D.new()
		sp.position = Vector2(o[0], o[1])
		sp.scale = Vector2.ONE * o[2]
		sp.modulate = Color(0.33, 0.35, 0.38)
		_cloud.add_child(sp)
		_puffs.append(sp)
	for i in 6:
		var sp := Sprite2D.new()
		sp.modulate = Color(0.75, 0.75, 0.75)
		sp.visible = false
		layer.add_child(sp)
		_tower.append(sp)


## models[0] = cuerpo, models[1] = cabeza (se cuelga del hueso face_1); scale: escala del original.
## Mario (px > 0): su modelo no está en las mismas unidades; px = alto en pantalla con escala 1
## del original (fx 8192), comparado con las capturas.
func _char(models: Array, anims: Array, scale: float, px := 0.0) -> Dictionary:
	if models.is_empty() or models[0] == null:
		return {}
	var pivot := Node3D.new()
	_sv.add_child(pivot)
	var body: NitroModel = models[0]
	var skel = body.build()
	pivot.add_child(skel)
	if models.size() > 1 and models[1] != null and skel is Skeleton3D:
		var att := BoneAttachment3D.new()
		skel.add_child(att)
		att.bone_name = "face_1"
		att.add_child((models[1] as NitroModel).build())
	var rests := []
	for b in body.bones:
		rests.append(b.rest)
	if px > 0.0:
		var h := 16.0
		if skel is Node3D and skel.get_child_count() > 0 and skel.get_child(0) is MeshInstance3D:
			h = maxf(1.0, (skel.get_child(0) as MeshInstance3D).get_aabb().size.y)
		scale = px / h
	pivot.visible = false
	return {"pivot": pivot, "skel": skel, "rests": rests, "anims": anims, "k": scale}


## Valor interpolado de unas claves [fotograma, v1, v2, ...] (lineal; el giro, columna rot_col, salta).
static func _at(keys: Array, fr: int, rot_col := -1) -> Array:
	if keys.is_empty():
		return []
	var a: Array = keys[0]
	for i in range(1, keys.size()):
		var b: Array = keys[i]
		if b[0] >= fr:
			var t := 0.0 if b[0] == a[0] else clampf(float(fr - a[0]) / float(b[0] - a[0]), 0.0, 1.0)
			var out := []
			for c in range(1, a.size()):
				out.append((a[c] if t < 1.0 else b[c]) if c == rot_col else lerpf(a[c], b[c], t))
			return out
		a = b
	return a.slice(1)


## Animación de la escena en el fotograma fr: [nombre, fotograma de la animación].
## Tramos [desde, nombre, fotograma inicial, velocidad, bucle].
static func _anim_frame(segs: Array, fr: int, n: int) -> float:
	var cur: Array = []
	for e in segs:
		if fr >= int(e[0]):
			cur = e
	if cur.is_empty():
		return 0.0
	var v: float = float(cur[2]) + float(cur[3]) * (fr - int(cur[0]))
	return fposmod(v, float(n)) if cur[4] else clampf(v, 0.0, float(n - 1))


func _pose(c: Dictionary, segs: Array, fr: int) -> void:
	if c.is_empty() or not (c.skel is Skeleton3D):
		return
	var cur: Array = []
	for e in segs:
		if fr >= int(e[0]):
			cur = e
	if cur.is_empty():
		return
	var name: String = cur[1]
	var an: NitroAnim = null
	for a in c.anims:
		if a != null and (a as NitroAnim).anims.has(name):
			an = a
			break
	if an == null:
		return
	var n: int = maxi(1, int(an.anims[name].frames))
	var poses: Array = an.sample(name, int(_anim_frame(segs, fr, n)), c.rests)
	for i in poses.size():
		(c.skel as Skeleton3D).set_bone_pose(i, poses[i])


func _place(c: Dictionary, k: String, fr: int) -> void:
	if c.is_empty() or not T.has(k):
		return
	var p := _at(T[k].pos, fr, 2)
	if p.is_empty():
		return
	var piv: Node3D = c.pivot
	piv.position = Vector3(p[0], 192.0 - p[1], 10.0 if k == "J" else 0.0)
	piv.rotation.y = float(p[2]) / 65536.0 * TAU
	piv.scale = Vector3.ONE * c.k * (float(p[3]) if p.size() > 3 else 1.0)
	piv.visible = p[0] > -60.0 and p[0] < 320.0


func _physics_process(_d: float) -> void:
	if _done:
		return
	f += 1
	var pp := _at(T.get("pan", []), f)
	var pan: float = pp[0] if not pp.is_empty() else 0.0
	# cielo: franjas a 0,25 / 0,125 / 0 px por fotograma (como el título) más PAN_BACK del escenario
	for i in _bg_back.size():
		var band := i / 3
		var w := _bg_back[i].texture.get_width()
		var sp: float = [0.25, 0.125, 0.0][band]
		_bg_back[i].position.x = -fposmod(floorf(f * sp + pan * PAN_BACK), w) + (i % 3 - 1) * w
	for tr in _bg_front:
		tr.position.x = -floorf(pan * float(tr.get_meta("k"))) - EX
	_ground.position.x = -floorf(pan) - EX
	for fl in _flowers:
		(fl.pivot as Node3D).position = Vector3(fl.x - pan, 192.0 - fl.y, -50.0)
		if _flower_anim != null and _flower_anim.anims.has("h1_breeze") and fl.skel is Skeleton3D:
			var poses: Array = _flower_anim.sample("h1_breeze", f % int(fl.len), fl.rests)
			for i in poses.size():
				(fl.skel as Skeleton3D).set_bone_pose(i, poses[i])
	for k in ["M", "P", "J"]:
		_place(_chars.get(k, {}), k, f)
		if T.has(k):
			_pose(_chars.get(k, {}), T[k].anim, f)
	# nube: posición, tamaño (fx 8192 = 1) y visibilidad del actor 305
	var cp := _at(T.get("C", []), f)
	if not cp.is_empty():
		_cloud.position = Vector2(cp[0], cp[1])
		_cloud.scale = Vector2.ONE * float(cp[2])
		_cloud.visible = cp[3] > 0.5
	# humo de la torre del castillo después del rayo
	for i in _tower.size():
		var t := float((f - THUNDER_AT + i * 20) % 120) / 120.0
		_tower[i].visible = f >= THUNDER_AT + i * 20
		_tower[i].position = Vector2(TOWER.x + t * 10.0, TOWER.y - t * 26.0)
		_tower[i].scale = Vector2.ONE * lerpf(0.25, 0.55, t)
		_tower[i].modulate.a = 1.0 - t
		_tower[i].texture = _smoke[int(t * 4.0) % 4]
	for i in _puffs.size():
		_puffs[i].texture = _smoke[(f / 8 + i) % _smoke.size()]
	# fundidos medidos (brillo del DS): entrada y salida lineales de 32 fotogramas
	var lit := clampf(float(f - FADE_IN[0]) / float(FADE_IN[1] - FADE_IN[0]), 0.0, 1.0)
	lit = minf(lit, clampf(float(FADE_OUT[1] - f) / float(FADE_OUT[1] - FADE_OUT[0]), 0.0, 1.0))
	_black.color.a = 1.0 - lit
	# rayos: oscurecimiento y trueno
	var dim := 0.0
	for st in STRIKES:
		if f == int(st[0]):
			PortSound.se("SE_AMB_OPDM_THUNDER")
		if f >= int(st[0]) and f <= int(st[1]):
			dim = 0.27
	_flash.color = Color(0, 0, 0, dim)
	if f == MUSIC2_AT and PortSound.instance:
		PortSound.instance.play_bgm("BGM_OPENING_DEMO2")
	if f >= LENGTH:
		_finish()


func _unhandled_input(e: InputEvent) -> void:
	if _done or f < 20:
		return
	if e.is_action_pressed("ui_accept") or e.is_action_pressed("jump") or (e is InputEventMouseButton and e.pressed):
		_finish()


func _finish() -> void:
	if _done:
		return
	_done = true
	if PortSound.instance:
		PortSound.instance.stop_bgm(false)
	finished.emit()
