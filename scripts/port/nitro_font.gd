class_name NitroFont
extends RefCounted
## Fuente NFTR del juego (RomStore.FONT_FILE): glifos de 2 bits (CGLP), anchos (CWDH) y tabla de
## caracteres (CMAP). Dibuja como el original: blanco con sombra gris a la derecha y debajo, y un
## píxel más de avance entre letras (MEDIDO en melonDS: "You need 5 Star Coins to" = 170 px).
const WHITE := Color8(251, 251, 251)
const SHADOW := Color8(97, 97, 97)
const LINE := 19   # MEDIDO: separación entre líneas del cuadro de mensaje

static var _shared: NitroFont
var _d: PackedByteArray
var _cglp := 0
var _cw := 0
var _ch := 0
var _gsize := 0
var _bpp := 2
var _alt := 0
var _wfirst := 0
var _wlast := -1
var _widths := 0
var _def_adv := 0
var _map := {}


static func shared() -> NitroFont:
	if _shared == null:
		var f := NitroFont.new()
		if f._load(RomStore.get_file(RomStore.FONT_FILE)):
			_shared = f
	return _shared


func _load(d: PackedByteArray) -> bool:
	if d.size() < 0x40 or d.slice(0, 4).get_string_from_ascii() != "RTFN":
		return false
	_d = d
	var f := NdsRom.u16(d, 12)   # tamaño de la cabecera
	_alt = NdsRom.u16(d, f + 10)
	_def_adv = d[f + 14]
	var pg := NdsRom.u32(d, f + 16)
	var pw := NdsRom.u32(d, f + 20)
	var pm := NdsRom.u32(d, f + 24)
	_cw = d[pg]
	_ch = d[pg + 1]
	_gsize = NdsRom.u16(d, pg + 2)
	_bpp = d[pg + 6]
	_cglp = pg + 8
	_wfirst = NdsRom.u16(d, pw)
	_wlast = NdsRom.u16(d, pw + 2)
	_widths = pw + 8
	var p := pm
	var guard := 0
	while p > 0 and p + 12 <= d.size() and guard < 64:
		guard += 1
		var cs := NdsRom.u16(d, p)
		var ce := NdsRom.u16(d, p + 2)
		var mt := NdsRom.u16(d, p + 4)
		match mt:
			0:
				var off := NdsRom.u16(d, p + 12)
				for c in range(cs, ce + 1):
					_map[c] = off + c - cs
			1:
				for c in range(cs, ce + 1):
					var g := NdsRom.u16(d, p + 12 + 2 * (c - cs))
					if g != 0xFFFF:
						_map[c] = g
			2:
				var n := NdsRom.u16(d, p + 12)
				for k in n:
					_map[NdsRom.u16(d, p + 14 + 4 * k)] = NdsRom.u16(d, p + 16 + 4 * k)
		p = NdsRom.u32(d, p + 8)
	return true


func _glyph(c: int) -> int:
	return _map.get(c, _alt)


func _adv(g: int) -> int:
	if g >= _wfirst and g <= _wlast:
		return _d[_widths + 3 * (g - _wfirst) + 2]
	return _def_adv


func _left(g: int) -> int:
	if g >= _wfirst and g <= _wlast:
		var v: int = _d[_widths + 3 * (g - _wfirst)]
		return v - 256 if v > 127 else v
	return 0


func width(text: String) -> int:
	var w := 0
	for i in text.length():
		w += _adv(_glyph(text.unicode_at(i))) + (1 if i < text.length() - 1 else 0)
	return w


## Dibuja una línea en `img` desde (x, y) (y = arriba de la celda).
func draw(img: Image, text: String, x: int, y: int) -> void:
	var pix := []
	var cx := x
	for i in text.length():
		var g := _glyph(text.unicode_at(i))
		var base := _cglp + g * _gsize
		var gx := cx + _left(g)
		for py in _ch:
			for px in _cw:
				var n := (py * _cw + px) * _bpp
				var v := (_d[base + n / 8] >> (8 - _bpp - (n % 8))) & ((1 << _bpp) - 1)
				if v != 0:
					pix.append(Vector2i(gx + px, y + py))
		cx += _adv(g) + 1
	var r := Rect2i(Vector2i.ZERO, img.get_size())
	for p in pix:   # sombra primero (derecha, abajo y diagonal), luego el blanco encima
		for o in [Vector2i(1, 0), Vector2i(0, 1), Vector2i(1, 1)]:
			if r.has_point(p + o):
				img.set_pixelv(p + o, SHADOW)
	for p in pix:
		if r.has_point(p):
			img.set_pixelv(p, WHITE)
