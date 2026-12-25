class_name PortHud
extends Node2D
## Marcador superior del juego original, con sus gráficos del ROM:
## `uiStudio/UI_O_1P_game_in_u_ncg.bin` (4 bpp) y paletas de `UI_O_1P_game_in_o_ud_ncl.bin`.
## Posiciones tomadas de la OAM del juego en el 1-1 (pantalla de 256 px de ancho).

const NCG := "/uiStudio/UI_O_1P_game_in_u_ncg.bin"
const NCL := "/uiStudio/UI_O_1P_game_in_o_ud_ncl.bin"
const SCALE := 1.0

var _digits := []
var _coin_digits := []
var _time_digits := []
static var show_timer := true   # Options → Show Timer
var _clock: Sprite2D


static func obj4(g: PackedByteArray, p: PackedByteArray, offset: int, w: int, h: int, pal: int) -> ImageTexture:
	var img := Image.create_empty(w, h, false, Image.FORMAT_RGBA8)
	var tw := w / 8
	for t in tw * (h / 8):
		for y in 8:
			for x in 8:
				var o := offset + t * 32 + y * 4 + x / 2
				if o >= g.size():
					continue
				var c := (g[o] >> (4 * (x % 2))) & 15
				if c == 0:
					continue
				var po := (pal * 16 + c) * 2
				var v := p[po] | (p[po + 1] << 8)
				img.set_pixel((t % tw) * 8 + x, (t / tw) * 8 + y, Color8((v & 31) * 255 / 31, ((v >> 5) & 31) * 255 / 31, ((v >> 10) & 31) * 255 / 31))
	return ImageTexture.create_from_image(img)


func _ready() -> void:
	var g := NdsRom.lz77(RomStore.get_file(NCG))
	var p := NdsRom.lz77(RomStore.get_file(NCL))
	if g.is_empty() or p.is_empty():
		return
	for d in 10:
		_digits.append(obj4(g, p, d * 0x80, 8, 16, 0))
	scale = Vector2(SCALE, SCALE)
	_add(obj4(g, p, 0x580, 16, 16, 3), Vector2(13, 0))     # moneda
	_add(obj4(g, p, 0x500, 16, 16, 0), Vector2(26, 0))     # ×
	for i in 2:
		_coin_digits.append(_add(_digits[0], Vector2(42 + i * 8, 0)))
	var right := PortCamera.GAME_SIZE.x / SCALE - 256.0  # ancho del juego (la ventana puede venir del menú)
	_clock = _add(obj4(g, p, 0x600, 16, 16, 6), Vector2(right + 202, 0))  # reloj
	for i in 3:
		_time_digits.append(_add(_digits[0], Vector2(right + 218 + i * 8, 0)))


func _add(tex: Texture2D, pos: Vector2) -> Sprite2D:
	var s := Sprite2D.new()
	s.texture = tex
	s.centered = false
	s.position = pos
	add_child(s)
	return s


func set_values(coins: int, time_left: int) -> void:
	if _digits.is_empty():
		return
	var c := "%02d" % clampi(coins, 0, 99)
	for i in 2:
		_coin_digits[i].texture = _digits[int(c[i])]
	var t := "%03d" % clampi(time_left, 0, 999)
	for i in 3:
		_time_digits[i].texture = _digits[int(t[i])]
		_time_digits[i].visible = show_timer
	if _clock:
		_clock.visible = show_timer
