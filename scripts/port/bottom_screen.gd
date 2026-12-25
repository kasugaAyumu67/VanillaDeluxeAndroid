class_name PortBottomScreen
extends Node2D
## Pantalla inferior de la DS durante el nivel, con los gráficos originales:
## fondo `d_2d_UI_O_1P_game_in_kabe01_d_nsc` + panel `d_2d_UI_O_1P_game_in_d_nsc` (tiles
## `d_2d_UI_O_1P_game_in_b_d_ncg`, paleta `_b_d_ncl`) y objetos de `UI_O_1P_game_in_d_ncg`
## con la paleta `UI_O_1P_game_in_o_ud_ncl`. Posiciones copiadas de la OAM del juego (1-1).

const BG_NCG := "/uiStudio/d_2d_UI_O_1P_game_in_b_d_ncg.bin"
const BG_NCL := "/uiStudio/d_2d_UI_O_1P_game_in_b_d_ncl.bin"
const PANEL := "/uiStudio/d_2d_UI_O_1P_game_in_d_nsc.bin"
const WALL := "/uiStudio/d_2d_UI_O_1P_game_in_kabe01_d_nsc.bin"
const COURSE_MAP := "/uiStudio/d_2d_UI_O_1P_coursemap_d_nsc.bin"
const OBJ_NCG := "/uiStudio/UI_O_1P_game_in_d_ncg.bin"
const OBJ_NCL := "/uiStudio/UI_O_1P_game_in_o_ud_ncl.bin"
const SIZES := [
	[Vector2i(8, 8), Vector2i(16, 16), Vector2i(32, 32), Vector2i(64, 64)],
	[Vector2i(16, 8), Vector2i(32, 8), Vector2i(32, 16), Vector2i(64, 32)],
	[Vector2i(8, 16), Vector2i(8, 32), Vector2i(16, 32), Vector2i(32, 64)],
]

var _g := PackedByteArray()
var _p := PackedByteArray()
var _digits := []
var _score := []
var _lives := []
var _marker: Node2D
var _stars := []
var _world_digits := []
var _level_digits := []


func _ready() -> void:
	var bg_g := NdsRom.lz77(RomStore.get_file(BG_NCG))
	var bg_p := NdsRom.lz77(RomStore.get_file(BG_NCL))
	_g = NdsRom.lz77(RomStore.get_file(OBJ_NCG))
	_p = NdsRom.lz77(RomStore.get_file(OBJ_NCL))
	if bg_g.is_empty() or _g.is_empty():
		return
	var img := Image.create_empty(256, 192, false, Image.FORMAT_RGBA8)
	_draw_bg(img, NdsRom.lz77(RomStore.get_file(WALL)), bg_g, bg_p, false)
	_draw_bg(img, NdsRom.lz77(RomStore.get_file(PANEL)), bg_g, bg_p, true)
	_draw_bg(img, NdsRom.lz77(RomStore.get_file(COURSE_MAP)), bg_g, bg_p, true)
	var bg := Sprite2D.new()
	bg.texture = ImageTexture.create_from_image(img)
	bg.centered = false
	add_child(bg)
	for d in 10:
		_digits.append(_obj(d * 2, Vector2i(8, 16), 0))
	# Caja de objeto y "No Item"
	for q in [[184, 120, false, false], [216, 120, true, false], [184, 152, false, true], [216, 152, true, true]]:
		_put(456, Vector2i(32, 32), 5, Vector2(q[0], q[1]), q[2], q[3])
	_put(408, Vector2i(32, 8), 0, Vector2(192, 148))
	_put(412, Vector2i(16, 8), 0, Vector2(224, 148))
	# "W1-1" (cada letra se dibuja dos veces, como en el original)
	for o in [Vector2(1, 1), Vector2.ZERO]:
		_put(98, Vector2i(16, 16), 1, Vector2(20, 12) + o)
		_world_digits.append(_put(26, Vector2i(16, 16), 6, Vector2(37, 12) + o))
		_put(94, Vector2i(16, 16), 1, Vector2(52, 12) + o)
		_level_digits.append(_put(26, Vector2i(16, 16), 6, Vector2(68, 12) + o))
	# Vidas: cabeza del jugador (Mario o Luigi), "×" y número
	_head(Vector2(175, 8))
	for o in [Vector2(1, 1), Vector2.ZERO]:
		_put(114, Vector2i(16, 16), 0, Vector2(197, 12) + o)
		_lives.append(_put(10, Vector2i(8, 16), 0, Vector2(225, 12) + o))
	# Marcador de progreso
	_marker = Node2D.new()
	add_child(_marker)
	var hm := _head(Vector2(0, 0))
	hm.reparent(_marker)
	var tri := _put(472, Vector2i(16, 16), 3, Vector2(4, 24))
	tri.reparent(_marker)
	# Monedas estrella (moneda de 32×32 en los tiles 436-451, paleta 2), una por hueco.
	for c in [Vector2(47, 166), Vector2(92, 160), Vector2(137, 154)]:
		var sc := _put(436, Vector2i(32, 32), 2, c - Vector2(16, 16))
		sc.visible = false
		_stars.append(sc)
	# Puntuación: 8 cifras inclinadas y "SCORE"
	_put(102, Vector2i(32, 16), 0, Vector2(22, 121))
	_put(110, Vector2i(16, 16), 0, Vector2(54, 121))
	for o in [Vector2(1, 1), Vector2.ZERO]:
		for i in 8:
			_score.append(_put(0, Vector2i(8, 16), 0, Vector2(74 + 8 * i, 117 - i) + o))


## Pared de ladrillos de la pantalla inferior repetida a lo ancho de la ventana (relleno lateral).
static func wall_strip() -> TextureRect:
	var g := NdsRom.lz77(RomStore.get_file(BG_NCG))
	var p := NdsRom.lz77(RomStore.get_file(BG_NCL))
	if g.is_empty():
		return null
	var img := Image.create_empty(256, 192, false, Image.FORMAT_RGBA8)
	var inst := PortBottomScreen.new()
	inst._draw_bg(img, NdsRom.lz77(RomStore.get_file(WALL)), g, p, false)
	inst.free()
	var tr := TextureRect.new()
	tr.texture = ImageTexture.create_from_image(img)
	tr.stretch_mode = TextureRect.STRETCH_TILE
	tr.size = Vector2(PortCamera.GAME_SIZE.x, 192)
	tr.position = Vector2.ZERO
	return tr


func _draw_bg(img: Image, s: PackedByteArray, g: PackedByteArray, p: PackedByteArray, transparent: bool) -> void:
	for k in mini(s.size() / 2, 32 * 24):
		var v := s[k * 2] | (s[k * 2 + 1] << 8)
		var t := v & 0x3FF
		var hf := (v & 0x400) != 0
		var vf := (v & 0x800) != 0
		var pal := v >> 12
		for y in 8:
			for x in 8:
				var o := t * 32 + y * 4 + x / 2
				if o >= g.size():
					continue
				var ci := (g[o] >> (4 * (x % 2))) & 15
				if ci == 0 and transparent:
					continue
				var po := (pal * 16 + ci) * 2
				if po + 1 >= p.size():
					continue
				var c := p[po] | (p[po + 1] << 8)
				var px := (k % 32) * 8 + (7 - x if hf else x)
				var py := (k / 32) * 8 + (7 - y if vf else y)
				img.set_pixel(px, py, Color8((c & 31) * 255 / 31, ((c >> 5) & 31) * 255 / 31, ((c >> 10) & 31) * 255 / 31))


func _obj(tile: int, sz: Vector2i, pal: int) -> ImageTexture:
	# Tiles de 4 bpp en orden 1D (32 bytes por tile), como en la VRAM de objetos del juego.
	return PortHud.obj4(_g, _p, tile * 32, sz.x, sz.y, pal)


func _put(tile: int, sz: Vector2i, pal: int, pos: Vector2, hf := false, vf := false) -> Sprite2D:
	var s := Sprite2D.new()
	s.texture = _obj(tile, sz, pal)
	s.centered = false
	s.position = pos
	s.flip_h = hf
	s.flip_v = vf
	add_child(s)
	return s


## Rótulo "W<mundo>-<nivel>" del original: los dígitos amarillos 1-8 están en la hoja de objetos a partir del
## tile 26, de 4 en 4 (1 = 26, 2 = 30 ... 8 = 54, paleta 6). El código de zona es letra de mundo (A = 1) + número.
## Solo se cambian los niveles numerados 1-8; el resto (torres, castillos, barcos) conserva el rótulo anterior.
func set_level_label(level_code: String) -> void:
	if _g.is_empty() or level_code.length() < 3:
		return
	var w := level_code.unicode_at(0) - 64
	var n := int(level_code.substr(1))
	if w < 1 or w > 8 or n < 1 or n > 8:
		return
	for sp in _world_digits:
		sp.texture = _obj(26 + 4 * (w - 1), Vector2i(16, 16), 6)
	# Número de nivel según el mapa (A07 Torre, A06 1-A, A08 Castillo no tienen cifra: se ocultan).
	var shown := {6: 0, 7: 0, 8: 0}.get(n, n) as int if w == 1 else n
	for sp in _level_digits:
		sp.visible = shown > 0
		if shown > 0:
			sp.texture = _obj(26 + 4 * (shown - 1), Vector2i(16, 16), 6)


## Cabeza de Luigi: la hoja de 1 jugador solo trae la de Mario; la de Luigi está en la de 2 jugadores
## (`UI_O_2P_game_in_d_ncg`, tiles 13-21 tras la de Mario en 4-12, paleta 7 de `d_2d_UI_O_2P_game_in_o_ud_ncl`).
const OBJ2_NCG := "/uiStudio/UI_O_2P_game_in_d_ncg.bin"
const OBJ2_NCL := "/uiStudio/d_2d_UI_O_2P_game_in_o_ud_ncl.bin"
var _g2 := PackedByteArray()
var _p2 := PackedByteArray()


func _head(pos: Vector2) -> Node2D:
	var n := Node2D.new()
	n.position = pos
	add_child(n)
	var luigi := PortMarioView.character == "luigi"
	if luigi and _g2.is_empty():
		_g2 = NdsRom.lz77(RomStore.get_file(OBJ2_NCG))
		_p2 = NdsRom.lz77(RomStore.get_file(OBJ2_NCL))
	luigi = luigi and not _g2.is_empty() and not _p2.is_empty()
	for part in [[118, Vector2i(16, 16), Vector2(0, 0)], [122, Vector2i(8, 16), Vector2(16, 0)], [124, Vector2i(16, 8), Vector2(0, 16)], [126, Vector2i(8, 8), Vector2(16, 16)]]:
		var s := Sprite2D.new()
		s.texture = PortHud.obj4(_g2, _p2, (part[0] - 118 + 13) * 32, part[1].x, part[1].y, 7) if luigi else _obj(part[0], part[1], 7)
		s.centered = false
		s.position = part[2]
		n.add_child(s)
	return n


## Banderín del punto intermedio en el mapa (OBJ 16×32, tile 488, paleta 1; medido: x 133 para el
## punto de x 2448, misma escala que el marcador de Mario, y = 50).
func show_midway(mid_x: float) -> void:
	if _g.is_empty():
		return
	_put(488, Vector2i(16, 32), 1, Vector2(floorf(6.575 + mid_x * 0.05358) - 4.0, 50))
	if _marker:
		move_child(_marker, -1)


## Medido: el icono va de x = 19 (Mario en 231,9) a x = 166 (Mario en 2975,6).
func set_values(score: int, lives: int, mario_x: float, star_coins: Array = []) -> void:
	if _digits.is_empty():
		return
	for i in mini(_stars.size(), star_coins.size()):
		_stars[i].visible = star_coins[i]
	var t := "%08d" % clampi(score, 0, 99999999)
	for k in 2:
		for i in 8:
			_score[k * 8 + i].texture = _digits[int(t[i])]
	for s in _lives:
		s.texture = _digits[clampi(lives, 0, 9)]
	if _marker:
		# Medido: en la puerta del castillo (x 4248) el icono se queda en x = 220 (final del mapa).
		_marker.position = Vector2(minf(floorf(6.575 + mario_x * 0.05358) - 4.0, 220.0), 42)
