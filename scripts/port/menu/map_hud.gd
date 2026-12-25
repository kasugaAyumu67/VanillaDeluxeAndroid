class_name PortMapHud
extends Node2D
## Marcadores del mapa del mundo, copiados de la OAM del original (melonDS, mapa del mundo 1):
## - arriba (`top`): cartel "W1-x" con sus Monedas Estrella, monedas estrella totales y botón redondo.
##   Gráficos `uiStudio/UI_O_1P_course_select_u_ncg` (desplazamientos en bytes, 1D) y paletas de
##   `UI_O_1P_course_select_o_ud_ncl`. Con el HUD del Wii (opción por defecto) el texto, las monedas
##   y los números salen de la copia del Wii (PortWiiAssets), en las mismas posiciones.
## - abajo (`bottom`): fondos `d_2d_UI_O_course_select_kabe01/waku_d_nsc` y el mapa pequeño
##   `d_2d_UI_O_1P_course_select_w1map(_mask)_nsc` (tiles/paleta `_b_d_ncg/ncl`) y objetos de
##   `UI_O_1P_course_select_d.nce.bncd` ("World 1", vidas, islas de los mundos, icono de Mario).
## APROXIMADO: la posición del icono de Mario en el mapa pequeño (escala medida en 2 casillas) y
## el mapa pequeño con la máscara entera (la de una partida nueva).

const U_NCG := "/uiStudio/UI_O_1P_course_select_u_ncg.bin"
const NCL := "/uiStudio/UI_O_1P_course_select_o_ud_ncl.bin"
const D_OBJ := "/uiStudio/UI_O_1P_course_select_d.nce.bncd"
const BG_NCG := "/uiStudio/d_2d_UI_O_1P_course_select_b_d_ncg.bin"
const BG_NCL := "/uiStudio/d_2d_UI_O_1P_course_select_b_d_ncl.bin"
const BG_LAYERS := ["/uiStudio/d_2d_UI_O_course_select_kabe01_d_nsc.bin", "/uiStudio/d_2d_UI_O_course_select_waku_d_nsc.bin",
	"/uiStudio/d_2d_UI_O_1P_course_select_w1map_nsc.bin", "/uiStudio/d_2d_UI_O_1P_course_select_w1map_mask_nsc.bin"]
const GS := "Layout/gameScene/gameScene.arc"
const BG_SHIFT_Y := 4

## Arriba, fijos: [x, y, ancho, alto, desplazamiento, paleta]
const TOP_FIXED := [[1, 5, 32, 16, 4480, 3], [33, 5, 32, 16, 4736, 3], [65, 5, 32, 16, 4992, 3],
	[3, 161, 32, 32, 5376, 2], [211, 147, 32, 32, 7552, 1], [243, 147, 16, 32, 8064, 1], [211, 179, 32, 16, 8320, 1], [243, 179, 16, 16, 8576, 1]]
## Letras con sombra (se dibujan dos veces: +1,+1 y encima): "W", "-" y "×".
const TOP_SHADOWED := [[8, 4, 16, 16, 4352, 1], [40, 4, 16, 16, 4224, 1], [31, 169, 16, 16, 7424, 0]]
const DIGIT16 := 1152          # "1" en 1280: cifra d en 1152 + d·128 (paleta 1)
const ICONS := {"A": 2304, "tower": 3456, "castle": 3712, "house": 2816, "cannon": 3200, "start": 10880, "fork": 4096}
## MEDIDO (OAM de melonDS con el mundo 1 avanzado): torre = tile 46, castillo = tile 48, cruce = tile 51
## (byte = (tile − 19) · 128 en este archivo, como la cifra "1" = tile 29),
## todos con paleta 3 (unidad de 128 bytes). Los demás iconos, paleta 1 (sin medir).
const ICON_PAL := {"tower": 3, "castle": 3, "start": 3, "fork": 3}
const SLOT := 11264            # hueco de Moneda Estrella (paleta 2)
## Abajo (en el orden de la OAM): [x, y, ancho, alto, desplazamiento, paleta, volteo h]
const BOTTOM_FIXED := [[12, 8, 32, 16, 3176, 1, 0], [44, 8, 32, 16, 3432, 1, 0], [13, 9, 32, 16, 3176, 1, 0], [45, 9, 32, 16, 3432, 1, 0],
	[202, 8, 16, 16, 3816, 0, 0], [203, 9, 16, 16, 3816, 0, 0],
	[178, 4, 16, 16, 3944, 9, 0], [194, 4, 8, 16, 4072, 9, 0], [178, 20, 16, 8, 4136, 9, 0], [194, 20, 8, 8, 4200, 9, 0],
	[170, 8, 32, 16, 4232, 3, 0], [202, 8, 32, 16, 4488, 3, 0], [234, 8, 16, 16, 4744, 3, 0],
	[23, 137, 16, 16, 12456, 0, 0], [65, 137, 16, 16, 12584, 0, 0], [107, 118, 16, 16, 12712, 0, 0], [107, 158, 16, 16, 12840, 0, 0],
	[149, 135, 16, 16, 12968, 0, 0], [191, 116, 16, 16, 13096, 0, 0], [191, 156, 16, 16, 13224, 0, 0], [233, 135, 16, 16, 13352, 0, 0],
	[15, 111, 16, 16, 13480, 0, 0], [7, 121, 32, 32, 6568, 5, 0], [49, 121, 32, 32, 7080, 8, 0], [91, 102, 32, 32, 7592, 8, 0],
	[91, 142, 32, 32, 8104, 8, 0], [133, 119, 32, 32, 8616, 8, 0], [175, 100, 32, 32, 9128, 8, 0], [175, 140, 32, 32, 9640, 8, 0],
	[217, 119, 32, 32, 10152, 8, 0], [28, 135, 32, 16, 5544, 2, 0],
	[69, 122, 32, 16, 5800, 2, 0], [69, 138, 32, 8, 6056, 2, 0], [69, 143, 32, 16, 6184, 2, 0], [69, 159, 32, 8, 6248, 2, 0],
	[113, 122, 32, 16, 5800, 2, 1], [113, 138, 32, 8, 6056, 2, 1], [113, 143, 32, 16, 6184, 2, 1], [113, 159, 32, 8, 6248, 2, 1],
	[153, 122, 32, 16, 5800, 2, 0], [153, 138, 32, 8, 6056, 2, 0], [153, 143, 32, 16, 6184, 2, 0], [153, 159, 32, 8, 6248, 2, 0],
	[197, 122, 32, 16, 5800, 2, 1], [197, 138, 32, 8, 6056, 2, 1], [197, 143, 32, 16, 6184, 2, 1], [197, 159, 32, 8, 6248, 2, 1]]
const B_DIGIT := 1512           # cifra d (8×16) en 1512 + d·64 (paleta 0)
const B_WORLD := 2152           # "1" de "World 1" (paleta 1)
const B_MARIO := 5160           # icono "M" del mapa pequeño (paleta 3); "L" en 5288
## Mapa pequeño: icono en (12, 56) en la salida (x = -352) y en (32, 56) en el 1-1; el castillo
## queda en x 222 (15,3 px cada 64 unidades salvo el primer tramo); 20 px cada 64 en z.
const MINI_O := Vector2(12, 56)
const MINI_K := Vector2(190.0 / 832.0, 20.0 / 64.0)

var wii := false
## Tamaño de la pantalla de arriba: en la vista ancha lo de la derecha y lo de abajo se pegan a
## sus bordes (mismas distancias que en la DS).
var screen := Vector2(256, 192)
var top := Node2D.new()
var bottom := Node2D.new()
var _g := PackedByteArray()
var _p := PackedByteArray()
var _d := PackedByteArray()
var _label: Array = []
var _slots: Array = []
var _count: Array = []
var _lives: Array = []
var _mini_mario: Sprite2D


func _ready() -> void:
	_g = NdsRom.lz77(RomStore.get_file(U_NCG))
	_p = NdsRom.lz77(RomStore.get_file(NCL))
	_d = RomStore.get_file(D_OBJ)
	wii = wii and PortWiiAssets.available()
	add_child(top)
	add_child(bottom)
	# MEDIDO: la pantalla de abajo lleva oscurecimiento de 1/16 en todas las capas (BLDCNT 0x00FF).
	bottom.modulate = Color(15.0 / 16.0, 15.0 / 16.0, 15.0 / 16.0)
	if _g.is_empty() or _p.is_empty():
		return
	var wide := screen.x > 256.0
	for e in TOP_FIXED:
		if wii and e[1] == 161:
			continue   # moneda estrella del DS: en el Wii, la suya
		if wide and e[0] >= 211:
			continue   # reserva del DS (círculo): en la vista ancha, el recuadro del Wii
		_spr(top, _g, e)
	if wide:
		_wii_reserve()
	if wii:
		_wii_top()
	else:
		for e in TOP_SHADOWED:
			_shadowed(top, _g, e)
	_build_bottom()


func _spr(parent: Node, g: PackedByteArray, e: Array, pos_off := Vector2.ZERO) -> Sprite2D:
	var s := Sprite2D.new()
	s.centered = false
	s.texture = PortHud.obj4(g, _p, int(e[4]), int(e[2]), int(e[3]), int(e[5]))
	s.position = _anchor(Vector2(e[0], e[1])) + pos_off if parent == top else Vector2(e[0], e[1]) + pos_off
	if e.size() > 6 and e[6]:
		s.flip_h = true
	parent.add_child(s)
	return s


func _anchor(p: Vector2) -> Vector2:
	return p + Vector2(screen.x - 256.0 if p.x >= 128.0 else 0.0, screen.y - 192.0 if p.y >= 96.0 else 0.0)


## Como el original: la pieza en (x+1, y+1) y otra vez en (x, y).
func _shadowed(parent: Node, g: PackedByteArray, e: Array) -> Array:
	return [_spr(parent, g, e, Vector2(1, 1)), _spr(parent, g, e)]


## Vista ancha: recuadro de reserva del HUD ancho (PortWideHud, con el marco del Wii y sus iconos),
## abajo a la derecha (donde el DS tiene su círculo), con el aspecto del juego.
var reserve := ""
var _wh: PortWideHud


func _wii_reserve() -> void:
	_wh = PortWideHud.new()
	top.add_child(_wh)
	for c in _wh.get_children():
		c.visible = c == _wh._box
	_wh.set_values(0, 0, 0, 0, [], reserve)
	for c in _wh.get_children():
		c.visible = c == _wh._box
	var want := Vector2(screen.x - 1.0 - PortWideHud.M - 21.0, screen.y - PortWideHud.M - 21.0)
	_wh.position = want - _wh._box.position


## Arriba con recursos del Wii: "W1-x" con la fuente del Wii, huecos de Moneda Estrella y moneda
## estrella grande del Wii; mismo sitio que en el DS.
var _wii_text := Node2D.new()
var _wii_count := Node2D.new()


func _wii_top() -> void:
	top.add_child(_wii_text)
	top.add_child(_wii_count)
	var big := PortWiiAssets.texture(GS, "im_collectionCoin_01.tpl")
	if big:
		var s := Sprite2D.new()
		s.centered = false
		s.texture = big
		s.scale = Vector2.ONE * 26.0 / big.get_height()
		s.position = _anchor(Vector2(6, 164))
		top.add_child(s)


## "W1-x" del Wii en las casillas del cartel del DS: cada letra centrada en su hueco de 16×16
## (W en x 8, mundo en 25, guion en 40, nivel en 56), con la tinta medida de cada glifo.
const LABEL_SLOTS := [["W", 8], ["1", 25], ["-", 40]]


func _wii_label(kind: String) -> void:
	for c in _wii_text.get_children():
		c.queue_free()
	var slots := LABEL_SLOTS.duplicate()
	if kind.length() == 1:
		slots.append([kind, 56])
	for sl in slots:
		var g := PortWiiAssets.glyph(sl[0])
		if g == null:
			continue
		var ink := g.get_image().get_used_rect()
		if ink.size.y <= 0:
			continue
		var h := 18.0 if sl[0] != "-" else 5.0   # alto de la tinta, como las letras del DS (y 5-18)
		var k := h / ink.size.y
		var pos := Vector2(float(sl[1]) + 8.0 - (ink.position.x + ink.size.x / 2.0) * k, 13.0 - (ink.position.y + ink.size.y / 2.0) * k)
		for o in [Vector2(1, 1), Vector2.ZERO]:
			var s := Sprite2D.new()
			s.centered = false
			s.texture = g
			s.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
			s.scale = Vector2.ONE * k
			s.position = pos + o
			if o != Vector2.ZERO:
				s.modulate = Color(0, 0, 0, 0.6)
			_wii_text.add_child(s)


func _wii_string(parent: Node2D, text: String, pos: Vector2, h: float) -> void:
	for c in parent.get_children():
		c.queue_free()
	var x := pos.x
	for ch in text:
		var g := PortWiiAssets.glyph(ch)
		if g == null:
			x += h * 0.5
			continue
		var k := h / g.get_height()
		for o in [Vector2(1, 1), Vector2.ZERO]:
			var s := Sprite2D.new()
			s.centered = false
			s.texture = g
			s.scale = Vector2.ONE * k
			s.position = Vector2(x, pos.y) + o
			if o != Vector2.ZERO:
				s.modulate = Color(0, 0, 0, 0.6)
			parent.add_child(s)
		x += g.get_width() * k * (0.62 if ch == "x" else 0.72)


## Casilla actual: kind = "1".."8", "A", "tower", "castle", "house", "cannon", "start" o "".
func set_node(kind: String, has_slots: bool, got: Array, total_star_coins: int, lives: int, mini_pos: Vector3) -> void:
	for n in _label + _slots + _count + _lives:
		n.queue_free()
	_label = []
	_slots = []
	_count = []
	_lives = []
	if wii:
		_wii_label(kind)
		_wii_string(_wii_count, "x%d" % total_star_coins, _anchor(Vector2(33, 167)), 17.0)
		if kind.length() > 1 and ICONS.has(kind):
			_label += _shadowed(top, _g, [56, 4, 16, 16, ICONS[kind], ICON_PAL.get(kind, 1)])
		if has_slots and PortWideHud.show_stars:   # Options → Star Coin HUD
			for i in 3:
				var t := PortWiiAssets.texture(GS, "im_collectionCoin_01.tpl" if i < got.size() and got[i] else "im_collectionOff_00.tpl")
				if t:
					var s := Sprite2D.new()
					s.centered = false
					s.texture = t
					s.scale = Vector2.ONE * 13.0 / t.get_height()
					s.position = Vector2(26 + 15 * i, 25)   # debajo de las letras del Wii (más altas que las del DS)
					top.add_child(s)
					_slots.append(s)
	else:
		_label += _shadowed(top, _g, [25, 4, 16, 16, DIGIT16 + 128, 1])   # mundo 1
		if kind.length() == 1 and kind.is_valid_int():
			_label += _shadowed(top, _g, [56, 4, 16, 16, DIGIT16 + 128 * int(kind), 1])
		elif ICONS.has(kind):
			if kind == "start" or kind == "fork":
				_label.append(_spr(top, _g, [57, 5, 16, 16, ICONS[kind], 3]))
			else:
				_label += _shadowed(top, _g, [56, 4, 16, 16, ICONS[kind], ICON_PAL.get(kind, 1)])
		if has_slots and PortWideHud.show_stars:
			for i in 3:
				var s := _spr(top, _g, [25 + 15 * i, 20, 16, 16, SLOT, 2])
				if i < got.size() and got[i]:
					# Conseguida: la Moneda Estrella grande (5376, 32×32) a la mitad. APROXIMADO: el gráfico
					# del original para el hueco lleno no está en esta hoja (se carga aparte).
					s.texture = PortHud.obj4(_g, _p, 5376, 32, 32, 2)
					s.scale = Vector2(0.5, 0.5)
				_slots.append(s)
		var digits := str(clampi(total_star_coins, 0, 999))
		for i in digits.length():
			_count += _shadowed(top, _g, [56 + 8 * i, 169, 8, 16, int(digits[i]) * 128, 0])   # cifras de 8×16 cada 128 bytes (0 en 0, 1 en 128…)
	if not _d.is_empty():
		var lv := str(clampi(lives, 0, 99))
		for i in lv.length():
			for o in [Vector2(1, 1), Vector2.ZERO]:
				var s := Sprite2D.new()
				s.centered = false
				s.texture = PortHud.obj4(_d, _p, B_DIGIT + int(lv[i]) * 64, 8, 16, 0)
				s.position = Vector2(229 + 8 * i, 8) + o
				bottom.add_child(s)
				_lives.append(s)
		if _mini_mario:
			_mini_mario.position = _mini(mini_pos) - Vector2(8, 8)


## Máscara del mapa pequeño (tapa los tramos sin abrir): se quitan sus tiles por donde pasan los
## caminos abiertos. APROXIMADO: posición de los caminos en el mapa pequeño con la misma escala
## que el icono de Mario (el tile bajo cada punto).
var revealed_points: Array = []


func _mini(p: Vector3) -> Vector2:
	var mx := p.x + 352.0
	var px := mx * 20.0 / 64.0 if mx <= 64.0 else 20.0 + (mx - 64.0) * 190.0 / 832.0
	return MINI_O + Vector2(px, p.z * MINI_K.y) + Vector2(8, 8)


func _open_mask(scr: PackedByteArray) -> PackedByteArray:
	var out := scr.duplicate()
	var hdr := 0x24 if scr.size() >= 4 and scr.slice(0, 4).get_string_from_ascii() == "RCSN" else 0
	for path in revealed_points:   # cada camino abierto: sus puntos, recorridos de 2 en 2 px
		for i in range(1, path.size()):
			var a := _mini(path[i - 1]) - Vector2(0, BG_SHIFT_Y)
			var b := _mini(path[i]) - Vector2(0, BG_SHIFT_Y)
			var n := maxi(1, int(a.distance_to(b) / 2.0))
			for k in n + 1:
				var c := a.lerp(b, float(k) / n)
				var tx: int = int(c.x / 8.0)
				var ty: int = int(c.y / 8.0)
				if tx >= 0 and tx < 32 and ty >= 0 and ty < 24:
					out.encode_u16(hdr + (ty * 32 + tx) * 2, 0)
	return out


func _build_bottom() -> void:
	var g := NdsRom.lz77(RomStore.get_file(BG_NCG))
	var p := NdsRom.lz77(RomStore.get_file(BG_NCL))
	if g.is_empty() or p.is_empty():
		return
	var img := Image.create_empty(256, 192, false, Image.FORMAT_RGBA8)
	var bs := PortBottomScreen.new()
	for i in BG_LAYERS.size():
		var li := Image.create_empty(256, 192 + 8, false, Image.FORMAT_RGBA8)
		var scr := NdsRom.lz77(RomStore.get_file(BG_LAYERS[i]))
		if i == BG_LAYERS.size() - 1:
			scr = _open_mask(scr)
		bs._draw_bg(li, scr, g, p, i > 0)
		# MEDIDO (capturas): los marcos y el mapa pequeño van 4 px más arriba (desplazamiento del fondo)
		var dy: int = 0 if i == 0 else BG_SHIFT_Y
		img.blend_rect(li, Rect2i(0, dy, 256, 192), Vector2i.ZERO) if i > 0 else img.blit_rect(li, Rect2i(0, 0, 256, 192), Vector2i.ZERO)
	bs.free()
	var bg := Sprite2D.new()
	bg.centered = false
	bg.texture = ImageTexture.create_from_image(img)
	bottom.add_child(bg)
	if _d.is_empty():
		return
	var order := BOTTOM_FIXED.duplicate()
	order.reverse()   # en la OAM el primero queda encima: se pintan del último al primero
	var luigi := PortMarioView.character == "luigi"
	var g2 := NdsRom.lz77(RomStore.get_file(PortBottomScreen.OBJ2_NCG)) if luigi else PackedByteArray()
	var p2 := NdsRom.lz77(RomStore.get_file(PortBottomScreen.OBJ2_NCL)) if luigi else PackedByteArray()
	# Cabeza de Luigi: hoja de 2 jugadores, tiles 13-21, paleta 7 (como en la pantalla de los niveles)
	const HEAD := {3944: 13, 4072: 17, 4136: 19, 4200: 21}
	for e in order:
		var s := Sprite2D.new()
		s.centered = false
		if luigi and not g2.is_empty() and HEAD.has(int(e[4])):
			s.texture = PortHud.obj4(g2, p2, HEAD[int(e[4])] * 32, int(e[2]), int(e[3]), 7)
		else:
			s.texture = PortHud.obj4(_d, _p, int(e[4]), int(e[2]), int(e[3]), int(e[5]))
		s.position = Vector2(e[0], e[1])
		s.flip_h = e[6] == 1
		bottom.add_child(s)
	for o in [Vector2(1, 1), Vector2.ZERO]:
		var s := Sprite2D.new()
		s.centered = false
		s.texture = PortHud.obj4(_d, _p, B_WORLD, 16, 16, 1)
		s.position = Vector2(77, 8) + o
		bottom.add_child(s)
	_mini_mario = Sprite2D.new()
	_mini_mario.centered = false
	_mini_mario.texture = PortHud.obj4(_d, _p, B_MARIO + (128 if luigi else 0), 16, 16, 1 if luigi else 3)   # "L": paleta 1 (verde y blanco, como la "M" roja y blanca)   # "L" de Luigi al lado de la "M"
	bottom.add_child(_mini_mario)
