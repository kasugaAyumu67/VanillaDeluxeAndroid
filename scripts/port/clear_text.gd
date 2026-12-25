class_name PortClearText
extends Node2D
## Letrero "Mario Clear" de la meta: `obj/A_text_marioclear_ncg.bin` (4 bpp, tres OBJ de 64×32 y
## uno de 32×32) con la paleta 1 de `UI_O_1P_game_in_o_ud_ncl.bin`. Todo medido en la OAM de melonDS
## (partida 2), contado desde que la cámara de la meta empieza a retroceder (`goal_cam_t` 32):
## - t 57: entra por la derecha en x = 248 y avanza 12 px/f hasta x = 16 (y = 40).
## - t 98–106: destello: silueta azul (paleta 14) y luego blanca (paleta 15) con una escala
##   afín 256/240 → 256/213 → 256/240 alrededor del centro del letrero.
## - Al echar a andar Mario hacia el castillo sale por la izquierda a 12 px/f.
const NCG := "/obj/A_text_marioclear_ncg.bin"
const NCL := "/uiStudio/UI_O_1P_game_in_o_ud_ncl.bin"
const W := 224
const H := 32
const PULSE := {98: [14, 256], 99: [14, 240], 100: [14, 227], 101: [14, 215], 102: [15, 213],
	103: [15, 213], 104: [15, 215], 105: [15, 227], 106: [1, 240]}

var _tex := {}
var _spr := Sprite2D.new()
var _x := 248.0
var ds_origin := Vector2.ZERO  # esquina de la pantalla de la DS dentro de la vista
var view_w := 256.0            # el letrero se centra en la vista (en la DS, x 16–240)


func _ready() -> void:
	var g := NdsRom.lz77(RomStore.get_file(NCG))
	var p := NdsRom.lz77(RomStore.get_file(NCL))
	if g.is_empty() or p.is_empty():
		return
	var blue := PackedByteArray()
	var white := PackedByteArray()
	for i in 16:
		blue.append_array([0xC0, 0x3C])
		white.append_array([0x18, 0x02] if i == 1 else [0xFF, 0x7F])
	_tex[1] = _build(g, p.slice(32, 64))
	_tex[14] = _build(g, blue)
	_tex[15] = _build(g, white)
	_spr.centered = true
	_spr.texture = _tex[1]
	add_child(_spr)
	visible = false


func _build(g: PackedByteArray, pal: PackedByteArray) -> ImageTexture:
	var img := Image.create_empty(W, H, false, Image.FORMAT_RGBA8)
	# OBJ en modo 1D (límite de 128 bytes): 64×32, 64×32, 64×32 y 32×32 seguidos.
	var parts := [[0, 64], [1024, 64], [2048, 64], [3072, 32]]
	var ox := 0
	for part in parts:
		var tw: int = part[1] / 8
		for t in tw * 4:
			for y in 8:
				for x in 8:
					var o: int = part[0] + t * 32 + y * 4 + x / 2
					if o >= g.size():
						continue
					var c := (g[o] >> (4 * (x % 2))) & 15
					if c == 0:
						continue
					var v := pal[c * 2] | (pal[c * 2 + 1] << 8)
					img.set_pixel(ox + (t % tw) * 8 + x, (t / tw) * 8 + y, Color8((v & 31) * 255 / 31, ((v >> 5) & 31) * 255 / 31, ((v >> 10) & 31) * 255 / 31))
		ox += part[1]
	return ImageTexture.create_from_image(img)


## `t`: fotogramas de la cámara de la meta en la fase en el suelo; `leave_t` > 0 mientras Mario anda al castillo.
func step(t: int, leave_t: int) -> void:
	if _tex.is_empty():
		return
	var key := 1
	var s := 1.0
	if leave_t > 0:
		_x = minf(16.0, 16.0 - 12.0 * leave_t)
	elif t >= 52:  # la vista ancha empieza unos px antes: entra desde fuera con la misma llegada
		_x = maxf(16.0, 248.0 - 12.0 * (t - 57))
		if PULSE.has(t):
			key = PULSE[t][0]
			s = 256.0 / float(PULSE[t][1])
	else:
		visible = false
		return
	visible = _x > -W
	_spr.texture = _tex[key]
	_spr.scale = Vector2(s, s)
	# Escala alrededor del centro del letrero en pantalla (x 16–240, y 40–72 cuando está quieto).
	var cx := view_w / 2.0 + (_x - 16.0)
	_spr.position = Vector2(cx, ds_origin.y + 56.0)


func hide_text() -> void:
	visible = false
