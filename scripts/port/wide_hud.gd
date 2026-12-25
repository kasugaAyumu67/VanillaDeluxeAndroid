class_name PortWideHud
extends Node2D
## HUD de la vista ancha, al estilo de New Super Mario Bros. Wii, con texturas de la copia del
## jugador (PortWiiAssets). Coordenadas en píxeles del juego (384×216); las texturas se dibujan
## reducidas con filtro lineal, por eso la vista ancha usa content_scale_mode = CANVAS_ITEMS.

const GS := "Layout/gameScene/gameScene.arc"
const SI := "Layout/stockItem/stockItem.arc"
const M := 7.0          # margen
const DIG_H := 12.0     # alto de los números
const ADV := 0.70       # avance de cada número (proporción del ancho de celda)
const ITEM_ICONS := {"mushroom": "im_kinoko_02.tpl", "flower": "im_fireFlower_02.tpl",
	"mini": "im_mameKinoko_02.tpl", "propeller": "im_propeller_02.tpl", "star": "im_star_02.tpl", "ice": "im_iceFlower_02.tpl"}
## Objetos que el Wii no tiene en la reserva: se hacen con recursos originales.
## - mega: el champiñón del Wii recoloreado con los colores del Mega Champiñón de la DS
##   (sombrero amarillo-naranja, manchas rojas).
## - shell: el caparazón azul 3D de la DS (`player/mario_shell_LZ.bin`) renderizado una vez.
static var _made := {}

var _rows := {}
var _stars: Array[Sprite2D] = []
## Options: reloj y Monedas Estrella visibles.
static var show_timer := true
static var show_stars := true
var _timer_icon: Sprite2D
var _box := Node2D.new()
var _box_icon := Sprite2D.new()
var _coin_on: Texture2D
var _coin_off: Texture2D


func _ready() -> void:
	texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	# La maqueta alinea a la derecha incluyendo la sombra (4 px a 1536 = 1 px aquí).
	var right: float = PortCamera.GAME_SIZE.x - 1.0
	var face := "im_luijiIcon_01.tpl" if PortMarioView.character == "luigi" else "im_marioIcon_01.tpl"
	_icon(PortWiiAssets.texture(GS, face), Vector2(M, M), 14.5)
	_rows["lives"] = Vector2(M + 16.0, M + 3.5)
	_icon(PortWiiAssets.texture(GS, "im_coin_01.tpl"), Vector2(M + 2.25, M + 17.0), 10.0)
	_rows["coins"] = Vector2(M + 16.0, M + 19.0)
	_coin_off = PortWiiAssets.texture(GS, "im_collectionOff_00.tpl")
	_coin_on = PortWiiAssets.texture(GS, "im_collectionCoin_01.tpl")
	for i in 3:
		_stars.append(_icon(_coin_off, Vector2(M + 1.0 + i * 10.0, M + 30.0), 8.5))
	# Derecha, como la maqueta: tiempo pegado al margen, reloj 3 px a su izquierda y los puntos
	# 11 px a la izquierda del reloj (anchos medidos con la tinta de "400").
	_rows["time"] = Vector2(right - M, M + 2.5)
	var tw := _text("time", "400", true)
	var timer := PortWiiAssets.texture(GS, "im_timer_00.tpl")
	var tiw := 10.0 * (timer.get_width() / float(timer.get_height())) if timer else 10.0
	_timer_icon = _icon(timer, Vector2(right - M - tw - 3.0 - tiw, M + 1.5), 10.0)
	_rows["score"] = Vector2(right - M - tw - 3.0 - tiw - 11.0, M + 2.5)
	_rows["score_h"] = 11.0
	_build_box(Vector2(right - M - 21.0, M + 17.5), 21.0)


func _icon(t: Texture2D, pos: Vector2, h: float) -> Sprite2D:
	var s := Sprite2D.new()
	s.centered = false
	s.texture = _mip(t)
	if t:
		s.scale = Vector2.ONE * h / t.get_height()
	s.position = pos
	_shadowed(s)
	return s


func _mip(t: Texture2D) -> Texture2D:
	if t == null:
		return null
	var img := t.get_image()
	img.generate_mipmaps()
	return ImageTexture.create_from_image(img)


## Sombra suave debajo de cada pieza para que se lea sobre fondos claros.
func _shadowed(s: Sprite2D) -> void:
	var sh := Sprite2D.new()
	sh.centered = false
	sh.texture = s.texture
	sh.scale = s.scale
	sh.position = s.position + Vector2(0.75, 0.75)
	sh.modulate = Color(0, 0, 0, 0.35)
	add_child(sh)
	add_child(s)
	s.set_meta("shadow", sh)


## Texto con las cifras del Wii. Como en la maqueta (hud_wii_v3): `pos` es el borde de la tinta
## (izquierdo, o derecho si `right_align`), no el de la celda. Devuelve el ancho de la tinta.
func _text(key: String, value: String, right_align := false) -> float:
	var old: Array = _rows.get(key + "_nodes", [])
	for n in old:
		n.get_meta("shadow").queue_free()
		n.queue_free()
	var nodes := []
	var pos: Vector2 = _rows[key]
	var h: float = _rows.get(key + "_h", DIG_H)
	var xs := []
	var x := 0.0
	var ink_l := INF
	var ink_r := -INF
	var ink_t := INF
	for c in value:
		var g := PortWiiAssets.glyph(c)
		var gh: float = g.get_height() if g else 63.0
		var gw: float = g.get_width() if g else 60.0
		var sc: float = h / gh
		var r := Rect2i(0, 0, int(gw), int(gh))
		if g:
			r = g.get_image().get_used_rect()
		ink_l = minf(ink_l, x + r.position.x * sc)
		ink_r = maxf(ink_r, x + r.end.x * sc)
		ink_t = minf(ink_t, r.position.y * sc)
		xs.append(x)
		x += (0.62 if c == "x" else ADV) * gw * sc
	var ox: float = (pos.x - ink_r) if right_align else (pos.x - ink_l)
	for i in value.length():
		var g := PortWiiAssets.glyph(value[i])
		if g:
			nodes.append(_icon(g, Vector2(ox + xs[i], pos.y - ink_t), h))  # pos.y = borde superior de la tinta
	_rows[key + "_nodes"] = nodes
	return ink_r - ink_l


func _build_box(pos: Vector2, size: float) -> void:
	_box.position = pos
	add_child(_box)
	var fill := Polygon2D.new()
	fill.polygon = PackedVector2Array([Vector2(1, 1), Vector2(size - 1, 1), Vector2(size - 1, size - 1), Vector2(1, size - 1)])
	fill.color = Color(20 / 255.0, 30 / 255.0, 70 / 255.0, 0.6)  # aproximado: el color real está en stockItem_27.brlyt
	_box.add_child(fill)
	var corner := _mip(PortWiiAssets.texture(SI, "im_kadomaruFlame_00.tpl"))
	if corner:
		var k := 4.0
		var sc := Vector2.ONE * k / corner.get_width()
		for r in [[0.0, Vector2(0, 0)], [PI / 2, Vector2(size, 0)], [PI, Vector2(size, size)], [-PI / 2, Vector2(0, size)]]:
			var s := Sprite2D.new()
			s.centered = false
			s.texture = corner
			s.scale = sc
			s.rotation = r[0]
			s.position = r[1]
			_box.add_child(s)
		# Bordes rectos: la última fila/columna de la esquina estirada (como la maqueta).
		var cw := corner.get_width()
		var ev := AtlasTexture.new()
		ev.atlas = corner
		ev.region = Rect2(0, cw - 1, cw, 1)
		var eh := AtlasTexture.new()
		eh.atlas = corner
		eh.region = Rect2(cw - 1, 0, 1, cw)
		for e in [[ev, Vector2(k / cw, size - 2.0 * k), Vector2(0, k), 0.0], [ev, Vector2(k / cw, size - 2.0 * k), Vector2(size, size - k), PI],
				[eh, Vector2(size - 2.0 * k, k / cw), Vector2(k, 0), 0.0], [eh, Vector2(size - 2.0 * k, k / cw), Vector2(size - k, size), PI]]:
			var es := Sprite2D.new()
			es.centered = false
			es.texture = e[0]
			es.scale = e[1]
			es.position = e[2]
			es.rotation = e[3]
			_box.add_child(es)
	_box_icon.centered = false
	_box_icon.position = Vector2(2.25, 2.25)
	_box.add_child(_box_icon)
	_box.visible = true


func set_values(lives: int, coins: int, score: int, time_left: int, stars: Array, item: String) -> void:
	var sig := "%d|%d|%d|%d|%s|%s" % [lives, coins, score, time_left, str(stars), item]
	if sig == get_meta("sig", ""):
		return
	set_meta("sig", sig)
	_text("lives", "x%d" % lives)
	_text("coins", "x%02d" % coins)
	_text("score", "%08d" % score, true)
	_text("time", "%03d" % time_left if show_timer else "", true)
	if _timer_icon:
		_timer_icon.visible = show_timer
		_timer_icon.get_meta("shadow").visible = show_timer
	for i in 3:
		var t: Texture2D = _coin_on if i < stars.size() and stars[i] else _coin_off
		_stars[i].texture = _mip(t)
		_stars[i].get_meta("shadow").texture = _stars[i].texture
		_stars[i].visible = show_stars
		_stars[i].get_meta("shadow").visible = show_stars
	var icon_name: String = ITEM_ICONS.get(item, "")
	_box.visible = true  # el recuadro de reserva se ve siempre (vacío si no hay objeto)
	if icon_name != "" or item in ["mega", "shell", "leaf", "mini", "hammer", "propeller"]:
		var t := _mip(item_icon(item))
		_box_icon.texture = t
		if t:
			_box_icon.scale = Vector2.ONE * 16.5 / t.get_height()
	else:
		_box_icon.texture = null


## Textura del icono de reserva para `kind` (null si no hay).
func item_icon(kind: String) -> Texture2D:
	# Reserva al estilo de NSMB Wii: la flor de hielo es su propio icono (copia del jugador); la Super Hoja
	# no existe en el Wii y se hace a su estilo con el sprite de MMIM: suavizada a 64 px y con contorno.
	if ITEM_ICONS.has(kind):
		var wt := PortWiiAssets.texture(SI, ITEM_ICONS[kind])
		if wt != null or kind != "ice":
			return wt
	if kind == "leaf" or kind == "ice" or kind == "mini" or kind == "hammer" or kind == "propeller":
		if not _made.has(kind):
			# Iconos de reserva del mod; si faltan, el sprite del objeto en el nivel (mismo estilo Wii).
			var src: Texture2D = null
			for nm in {"leaf": ["reserve_leaf.png", "leaffall_1.png"], "ice": ["reserve_ice.png", "ice_flower.png"],
					"mini": ["reserve_mini.png", "mini_mushroom.png"], "hammer": ["reserve_hammer.png", "hammer_suit.png"],
					"propeller": ["reserve_propeller.png", "propeller_0.png"]}[kind]:
				src = PortModAssets.tex(nm)
				if src:
					break
			_made[kind] = _wii_style(src.get_image()) if src else null
		return _made[kind]
	if _made.has(kind):
		return _made[kind]
	match kind:
		"mega":
			_render_model("mega", "/enemy/obj_big_kinoko.nsbmd", Vector3(18, 0, 0))
		"shell":
			_render_model("shell", "/player/mario_shell_LZ.bin", Vector3(205, 30, 0))
	return _made.get(kind)


## Rojo del sombrero → amarillo-naranja; manchas blancas del sombrero → rojo. La cara (blanca, abajo)
## se distingue de las manchas por su posición: componentes blancos con el centro en la mitad baja.
static func mega_recolor(src: Image) -> Image:
	var img := src.duplicate() as Image
	img.convert(Image.FORMAT_RGBA8)
	var w := img.get_width()
	var h := img.get_height()
	var white := PackedByteArray()
	white.resize(w * h)
	for y in h:
		for x in w:
			var c := img.get_pixel(x, y)
			if c.a < 0.05:
				continue
			if c.s > 0.35 and (c.h < 0.06 or c.h > 0.93):
				# sombrero: misma luz, tono amarillo-naranja (más amarillo en las zonas claras)
				img.set_pixel(x, y, Color.from_hsv(lerpf(0.07, 0.13, c.v), clampf(c.s * 0.95, 0.0, 1.0), clampf(c.v * 1.08, 0.0, 1.0), c.a))
			elif c.s < 0.22 and c.v > 0.7:
				white[y * w + x] = 1
	# componentes de blanco
	var seen := PackedByteArray()
	seen.resize(w * h)
	for i in w * h:
		if white[i] == 0 or seen[i] == 1:
			continue
		var stack := [i]
		var comp := []
		seen[i] = 1
		var sy := 0
		while not stack.is_empty():
			var j: int = stack.pop_back()
			comp.append(j)
			sy += j / w
			for d in [1, -1, w, -w]:
				var n: int = j + d
				if n >= 0 and n < w * h and white[n] == 1 and seen[n] == 0 and absi((n % w) - (j % w)) <= 1:
					seen[n] = 1
					stack.append(n)
		if float(sy) / comp.size() < h * 0.5:
			for j in comp:
				var c := img.get_pixel(j % w, j / w)
				img.set_pixel(j % w, j / w, Color.from_hsv(0.0, 0.85, clampf(c.v * 0.95, 0.0, 1.0), c.a))
	return img


## Icono de un objeto que el Wii no tiene: su modelo 3D original de la DS dibujado una vez, con
## el contorno oscuro de los iconos del Wii (como `im_megaKinoko_DS` de la maqueta).
func _render_model(kind: String, path: String, rot: Vector3) -> void:
	var m := RomStore.get_model(path, 0)
	if m == null:
		return
	_made[kind] = null
	var vp := SubViewport.new()
	vp.size = Vector2i(160, 160)
	vp.transparent_bg = true
	vp.own_world_3d = true
	vp.msaa_3d = Viewport.MSAA_4X
	vp.render_target_update_mode = SubViewport.UPDATE_ONCE
	add_child(vp)
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color.WHITE
	env.environment.ambient_light_energy = 0.55
	vp.add_child(env)
	var l := DirectionalLight3D.new()
	l.rotation_degrees = Vector3(-35, 25, 0)
	l.light_energy = 0.9
	vp.add_child(l)
	var piv := Node3D.new()
	piv.add_child(m.build())
	piv.rotation_degrees = rot
	vp.add_child(piv)
	var aabb: AABB = (piv.get_child(0).get_child(0) as MeshInstance3D).get_aabb()
	var cam := Camera3D.new()
	cam.projection = Camera3D.PROJECTION_ORTHOGONAL
	cam.size = aabb.size.length() * 1.1
	cam.position = Vector3(0, 0, 50)
	vp.add_child(cam)
	await RenderingServer.frame_post_draw
	await RenderingServer.frame_post_draw
	# Recortar a un cuadrado centrado en lo dibujado (el origen del modelo no es su centro).
	var img := vp.get_texture().get_image()
	var r := img.get_used_rect()
	var side := maxi(r.size.x, r.size.y) + 2
	var sq := Image.create_empty(side, side, false, Image.FORMAT_RGBA8)
	sq.blit_rect(img, r, Vector2i((side - r.size.x) / 2, (side - r.size.y) / 2))
	sq.resize(60, 60, Image.INTERPOLATE_LANCZOS)  # tamaño de los iconos del Wii (64 px)
	var pad := Image.create_empty(64, 64, false, Image.FORMAT_RGBA8)
	pad.blit_rect(sq, Rect2i(0, 0, 60, 60), Vector2i(2, 2))
	_made[kind] = ImageTexture.create_from_image(_outlined(pad, 2))
	vp.queue_free()
	set_meta("sig", "")  # redibujar con el icono ya hecho


## Contorno oscuro (20, 14, 14) de `r` px alrededor de lo opaco.
## Icono de reserva de los mods (43×53) → icono de 64 px como los del Wii: suavizado, centrado y con el
## mismo contorno oscuro que los iconos hechos con modelos.
static func _wii_style(src: Image) -> ImageTexture:
	var img := src.duplicate() as Image
	img.convert(Image.FORMAT_RGBA8)
	var r := img.get_used_rect()
	img = img.get_region(r)
	var sc := 56.0 / maxf(img.get_width(), img.get_height())
	var w := maxi(1, roundi(img.get_width() * sc))
	var h := maxi(1, roundi(img.get_height() * sc))
	img.resize(w, h, Image.INTERPOLATE_LANCZOS)
	var pad := Image.create_empty(64, 64, false, Image.FORMAT_RGBA8)
	pad.blit_rect(img, Rect2i(0, 0, w, h), Vector2i((64 - w) / 2, (64 - h) / 2))
	return ImageTexture.create_from_image(_outlined(pad, 2))


static func _outlined(src: Image, r: int) -> Image:
	var w := src.get_width()
	var h := src.get_height()
	var out := Image.create_empty(w, h, false, Image.FORMAT_RGBA8)
	var dark := Color8(20, 14, 14)
	for y in h:
		for x in w:
			var a := 0.0
			for dy in range(-r, r + 1):
				for dx in range(-r, r + 1):
					if dx * dx + dy * dy > r * r:
						continue
					var xx := x + dx
					var yy := y + dy
					if xx >= 0 and yy >= 0 and xx < w and yy < h:
						a = maxf(a, src.get_pixel(xx, yy).a)
			if a > 0.0:
				out.set_pixel(x, y, Color(dark, a))
	out.blend_rect(src, Rect2i(0, 0, w, h), Vector2i.ZERO)
	return out
