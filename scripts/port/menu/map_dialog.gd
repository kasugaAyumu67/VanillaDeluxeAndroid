class_name MapDialog
extends Node2D
## Cuadro de mensaje del mapa (cartel de Monedas Estrella), como el original:
## - texto de /script/course.bmg (6: "You need 5 Star Coins…", 10: "You don't have enough…",
##   0/1: Yes/No), fuente del ARM9 (NitroFont);
## - marco y flechas de /uiStudio/UI_O_menu_common_window_o_u_ncg.bin (esquina redondeada 20,
##   borde 21/24, relleno 25, flecha 0+1), relleno negro y borde blanco al 60 % (MEDIDO: mezcla
##   0,4 del fondo);
## MEDIDO en melonDS (capturas fotograma a fotograma): cuadro x 13..242, y 39..152; líneas desde
## y 59 cada 19 px, centradas; Yes centrado en x 80 y No en 175 (y 126), flechas a 6 px del texto;
## abre creciendo desde 0,48 en 4 f (SE_SYS_WINDOW_OPEN) y el texto sale al quinto; al elegir, el
## texto se va y encoge en 4 f (SE_SYS_WINDOW_CLOSE). Empieza en "No".
signal closed(choice: int)   # 0 = Yes, 1 = No / sin opciones
signal saving   # "Save?" → Yes: el mapa guarda mientras se ve "Saving..."
## MEDIDO (melonDS): tras Yes en "Save?" el mismo cuadro pasa a "Saving..." ~130 f y luego a
## "Saved." con el botón A (tiles 68-71, en x 207 y 127) hasta que se pulsa A. Una línea sola va
## arriba en y 88 (centrada en x).
var save_mode := false
var _saving := -1
var _a_icon := false

const BOX := Rect2i(13, 39, 230, 114)
const NCG := "/uiStudio/UI_O_menu_common_window_o_u_ncg.bin"
const SCALES := [0.48, 0.62, 0.74, 0.85, 1.0]
var _lines: PackedStringArray = []
var _options: Array = []
var _sel := 1
var _t := 0
var _closing := -1
var _frame: Sprite2D
var _text: Sprite2D
var _arrow_r: Texture2D
var _arrow_l: Texture2D
var _a_tex: Image


static func message(index: int) -> String:
	return bmg("/script/course.bmg", index, 5)


## Texto de un .bmg del ROM; el código 1A de número (largo 6) se cambia por `number`.
static func bmg(file: String, index: int, number: int) -> String:
	var d := RomStore.get_file(file)
	if d.size() < 64:
		return ""
	var inf := 32
	var dat := inf + NdsRom.u32(d, inf + 4) + 8
	var es := NdsRom.u16(d, inf + 10)
	var off := NdsRom.u32(d, inf + 16 + index * es)
	var s := ""
	var j := dat + off
	while j + 1 < d.size():
		var c := NdsRom.u16(d, j)
		if c == 0:
			break
		if c == 0x1A:   # código: 1A len tipo… (largo 6 = número del juego)
			var ln: int = d[j + 2]
			if ln == 6:
				s += str(number)
			j += ln
			continue
		s += char(c)
		j += 2
	return s


func setup(text: String, options: Array) -> void:
	_lines = text.split("\n")
	_options = options
	_sel = 1 if options.size() > 1 else 0


## Vista ancha: la ventana Sí/No del Wii (Layout/yesnoWindow, panel N_yesnoWindow_00 de
## yesnoWindow_11.brlyt) con su fuente (mj2d00_MessageFont_32_I4.brfnt). Datos del .brlyt:
## fondo P_bg_00 528×322 en degradado de colores de vértice blanco→(220,200,100); P_stripe_00
## (im_strip00, alfa 255→128); marco W_yesnoWindow_00 542×330 con im_kadomaruFlame en las 4
## esquinas, tinte (220,220,115); texto T_question_00 blanco con sombra T_questionS_00 (185,180,150)
## en (4,33)-(0,35); botones de 232×53 (verde (140,220,93)→(255,250,128)) en x ±126, y −118, marco
## W_button (im_graButton_*), texto T_yes_01/T_no_00 (de (17,45,17) a blanco). Lienzo de 608×456
## escalado a la altura de la vista (216).
## Animaciones de los .brlan del mismo .arc (curvas hermite de NW4R, ver WII_*):
## - inWindow/inBG: la ventana crece de 0 a 0,997 y aparece en 10 f; el fondo oscuro, en 10 f.
## - on/offYesNoButton: el botón elegido crece a 1,17 y queda en 1,13 (5 f) y su texto T_yes_00
##   (verde (0,100,0), desplazado 4,3) sube a alfa 80; el otro vuelve a 1,0 en 3 f.
## - hitYesNoButton: al pulsar, el elegido baja a 0,95 y vuelve a 1,13 en 6 f.
## - outWindow/outBG: la ventana espera 10 f y desaparece encogiendo en otros 10.
## Sin usar: P_shadow_* de hitYesNoButton (destello del botón) y N_save_00 (globo de guardar).
const WII_ARC := "Layout/yesnoWindow/yesnoWindow.arc"
const WII_FONT := "US/EngUS/Font/mj2d00_MessageFont_32_I4.brfnt"
## Iconos de botones del Wii: el carácter 0x22 es el botón A (comprobado dibujando la fuente).
const WII_PICT := "US/EngUS/Font/mj2d00_PictureFont_32_RGBA8.brfnt"
## Claves (fotograma, valor, pendiente) copiadas de los .brlan de yesnoWindow.arc.
const WII_IN := [[0.0, 0.0, 0.0], [10.0, 0.997, 0.0]]
const WII_OUT := [[10.0, 0.997, 0.0], [20.0, 0.0, 0.0]]
const WII_BG_IN := [[0.0, 0.0, 0.0], [10.0, 1.0, 0.0]]
const WII_BG_OUT := [[0.0, 1.0, 0.0], [10.0, 0.0, 0.0]]
const WII_ON := [[0.0, 1.0, 0.2], [3.0, 1.17, -0.023], [5.0, 1.13, 0.0]]
const WII_OFF := [[0.0, 1.13, 0.0], [3.0, 1.0, 0.0]]
const WII_GLOW_ON := [[0.0, 0.0, 0.0], [5.0, 80.0, 0.0]]
const WII_GLOW_OFF := [[0.0, 80.0, 0.0], [5.0, 0.0, 0.0]]
const WII_HIT := [[0.0, 1.13, 0.0], [2.0, 0.95, -0.105], [2.0, 0.95, 0.056], [6.0, 1.13, 0.0]]
var _btns: Array = []        # [{node, glow, x, on, t}]
var _hit := -1


## Curva hermite de NW4R (pendientes por fotograma); dos claves en el mismo fotograma = salto.
static func hermite(keys: Array, f: float) -> float:
	if f <= keys[0][0]:
		return keys[0][1]
	for i in range(keys.size() - 1):
		var a: Array = keys[i]
		var b: Array = keys[i + 1]
		if f < b[0] and b[0] > a[0]:
			var d: float = b[0] - a[0]
			var t: float = (f - a[0]) / d
			var t2 := t * t
			var t3 := t2 * t
			return (2 * t3 - 3 * t2 + 1) * a[1] + (-2 * t3 + 3 * t2) * b[1] \
				+ ((t3 - 2 * t2 + t) * a[2] + (t3 - t2) * b[2]) * d
	return keys[keys.size() - 1][1]
var wii := false
var _wii_base: Image
var _dim: ColorRect


func _ready() -> void:
	z_index = 50
	if wii:
		_ready_wii()
		return
	var ncg := RomStore.get_file(NCG)
	ncg = NdsRom.lz77(ncg)
	_frame = Sprite2D.new()
	_frame.centered = true
	_frame.texture = ImageTexture.create_from_image(_box_image(ncg))
	_frame.position = Vector2(BOX.position) + Vector2(BOX.size) / 2.0
	add_child(_frame)
	var ar := Image.create(8, 16, false, Image.FORMAT_RGBA8)
	_tile(ar, ncg, 0, 0, 0, false, false)
	_tile(ar, ncg, 1, 0, 8, false, false)
	_arrow_r = ImageTexture.create_from_image(ar)
	ar.flip_x()
	_arrow_l = ImageTexture.create_from_image(ar)
	var ai := Image.create(16, 16, false, Image.FORMAT_RGBA8)
	for k in 4:
		_tile(ai, ncg, 68 + k, 8 * (k % 2), 8 * (k / 2), false, false)
	_a_tex = ai
	_text = Sprite2D.new()
	_text.centered = false
	_text.visible = false
	add_child(_text)
	_redraw()
	_frame.scale = Vector2.ONE * SCALES[0]
	PortSound.se("SE_SYS_WINDOW_OPEN")


func _tile(img: Image, ncg: PackedByteArray, t: int, x0: int, y0: int, fx: bool, fy: bool) -> void:
	for y in 8:
		for x in 8:
			var v := (ncg[t * 32 + y * 4 + x / 2] >> (4 * (x & 1))) & 15
			if v == 0:
				continue
			var c := Color(0, 0, 0, 0.6) if v == 1 else Color(1, 1, 1, 0.6)
			if t <= 1:
				c = Color.WHITE
			elif t >= 68:   # botón A: blanco con la letra negra, opaco
				c = Color.WHITE if v == 15 else Color.BLACK
			img.set_pixel(x0 + (7 - x if fx else x), y0 + (7 - y if fy else y), c)


func _box_image(ncg: PackedByteArray) -> Image:
	var w := BOX.size.x
	var h := BOX.size.y
	var img := Image.create(w, h, false, Image.FORMAT_RGBA8)
	# las esquinas (20) y los bordes (21 arriba, 24 izquierda) se reflejan; el resto es relleno (25)
	for ty in range(0, h, 8):
		for tx in range(0, w, 8):
			var top := ty == 0
			var bot := ty + 8 >= h
			var lef := tx == 0
			var rig := tx + 8 >= w
			var t := 25
			if (top or bot) and (lef or rig):
				t = 20
			elif top or bot:
				t = 21
			elif lef or rig:
				t = 24
			var x0 := mini(tx, w - 8)
			var y0 := mini(ty, h - 8)
			_tile(img, ncg, t, x0, y0, rig, bot)
	return img


func _wii_img(tpl: String) -> Image:
	var t := PortWiiAssets.texture(WII_ARC, "arc/timg/" + tpl)
	if t == null:
		return Image.create(8, 8, false, Image.FORMAT_RGBA8)
	var im := t.get_image()
	im.convert(Image.FORMAT_RGBA8)
	return im


static func _grad(img: Image, r: Rect2i, top: Color, bot: Color) -> void:
	for y in r.size.y:
		var c := top.lerp(bot, float(y) / maxf(1.0, r.size.y - 1))
		img.fill_rect(Rect2i(r.position.x, r.position.y + y, r.size.x, 1), c)


## Pinta `src` (intensidad del canal r, alfa a) estirada en `r` con color lerp(c0, c1, intensidad).
static func _paint(img: Image, src: Image, r: Rect2i, c0: Color, c1: Color, fx := false, fy := false, alpha := 1.0) -> void:
	if r.size.x <= 0 or r.size.y <= 0:
		return
	var sw := src.get_width()
	var sh := src.get_height()
	for y in r.size.y:
		for x in r.size.x:
			var sx := int(float(x) * sw / r.size.x)
			var sy := int(float(y) * sh / r.size.y)
			if fx:
				sx = sw - 1 - sx
			if fy:
				sy = sh - 1 - sy
			var t := src.get_pixel(sx, sy)
			if t.a <= 0.0:
				continue
			var c := c0.lerp(c1, t.r)
			c.a = t.a * alpha
			var px := r.position + Vector2i(x, y)
			if px.x < 0 or px.y < 0 or px.x >= img.get_width() or px.y >= img.get_height():
				continue
			img.set_pixelv(px, img.get_pixelv(px).blend(c))


func _wii_text(img: Image, text: String, cx: int, y: int, c0: Color, c1: Color, alpha := 1.0) -> void:
	var w := 0
	var gl := []
	for i in text.length():
		var g := PortWiiAssets.font_glyph(WII_FONT, text.unicode_at(i))
		gl.append(g)
		w += int(g.get("adv", 16))
	var x := cx - w / 2
	for g in gl:
		if g.has("img"):
			var im: Image = g.img
			im.convert(Image.FORMAT_RGBA8)
			_paint(img, im, Rect2i(x + int(g.left), y, im.get_width(), im.get_height()), c0, c1, false, false, alpha)
		x += int(g.get("adv", 16))


func _ready_wii() -> void:
	position = Vector2.ZERO
	_dim = ColorRect.new()   # P_BG_00: negro al 50 %
	_dim.color = Color(0, 0, 0, 128.0 / 255.0)
	_dim.size = Vector2(384, 216)
	add_child(_dim)
	var img := Image.create(608, 456, false, Image.FORMAT_RGBA8)
	var c := Vector2i(304, 228)
	_grad(img, Rect2i(c - Vector2i(264, 161), Vector2i(528, 322)), Color.WHITE, Color8(220, 200, 100))
	var strip := _wii_img("im_strip00.tpl")
	var sr := Rect2i(c - Vector2i(265, 161), Vector2i(530, 322))
	for y in sr.size.y:   # alfa de vértice 255 → 128 de arriba abajo
		_paint(img, strip, Rect2i(sr.position.x, sr.position.y + y, sr.size.x, 1), Color.WHITE, Color.WHITE, false, false, lerpf(1.0, 0.5, float(y) / sr.size.y))
	var fr := _wii_img("im_kadomaruFlame_00.tpl")
	var fw := fr.get_width()
	var fh := fr.get_height()
	var wr := Rect2i(c - Vector2i(271, 165), Vector2i(542, 330))
	var tint := Color8(220, 220, 115)
	for k in 4:
		var fx := k % 2 == 1
		var fy := k >= 2
		var p := wr.position + Vector2i(wr.size.x - fw if fx else 0, wr.size.y - fh if fy else 0)
		_paint(img, fr, Rect2i(p, Vector2i(fw, fh)), Color.BLACK, tint, fx, fy)
	var edge_h := fr.get_region(Rect2i(fw - 1, 0, 1, fh))
	var edge_v := fr.get_region(Rect2i(0, fh - 1, fw, 1))
	_paint(img, edge_h, Rect2i(wr.position.x + fw, wr.position.y, wr.size.x - 2 * fw, fh), Color.BLACK, tint)
	_paint(img, edge_h, Rect2i(wr.position.x + fw, wr.end.y - fh, wr.size.x - 2 * fw, fh), Color.BLACK, tint, false, true)
	_paint(img, edge_v, Rect2i(wr.position.x, wr.position.y + fh, fw, wr.size.y - 2 * fh), Color.BLACK, tint)
	_paint(img, edge_v, Rect2i(wr.end.x - fw, wr.position.y + fh, fw, wr.size.y - 2 * fh), Color.BLACK, tint, true)
	_wii_base = img
	_frame = Sprite2D.new()
	_frame.centered = true
	_frame.position = Vector2(192, 108)
	_frame.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	add_child(_frame)
	_text = Sprite2D.new()   # sin uso en el Wii (todo va en _frame)
	_text.visible = false
	add_child(_text)
	_a_tex = Image.create(16, 16, false, Image.FORMAT_RGBA8)
	_redraw_wii()
	_dim.modulate.a = 0.0
	_wii_anim()
	PortSound.se("SE_SYS_WINDOW_OPEN")


## Botón P_yesBase_00/P_noBase_00 como nodo propio (para escalarlo con los .brlan): degradado,
## texto brillante T_yes_00 (alfa animado), texto T_yes_01 y marco W_button_00.
func _wii_button(cx: int, label: String) -> Dictionary:
	var n := Node2D.new()
	n.position = Vector2(cx, 118)
	var bg := Image.create(240, 66, false, Image.FORMAT_RGBA8)
	var c := Vector2i(120, 33)
	_grad(bg, Rect2i(c - Vector2i(116, 26), Vector2i(232, 53)), Color8(140, 220, 93), Color8(255, 250, 128))
	var glow := Image.create(240, 66, false, Image.FORMAT_RGBA8)
	_wii_text(glow, label, c.x + 4, c.y - 16 + 3, Color8(0, 100, 0), Color8(0, 100, 0))
	var fg := Image.create(240, 66, false, Image.FORMAT_RGBA8)
	_wii_text(fg, label, c.x, c.y - 16, Color8(17, 45, 17), Color.WHITE)
	var up := _wii_img("im_graButton_up_24_00.tpl")
	var upr := _wii_img("im_graButton_upRight_24_00.tpl")
	var und := _wii_img("im_graButton_under_24_00.tpl")
	var r := Rect2i(c - Vector2i(118, 31), Vector2i(237, 63))
	# 4 marcos (NW4R): LT arriba e izq., RT derecha, RB abajo (volteado), LB izquierda abajo
	_paint(fg, up, Rect2i(r.position, Vector2i(r.size.x - 24, 24)), Color.BLACK, Color.WHITE)
	_paint(fg, upr, Rect2i(Vector2i(r.end.x - 24, r.position.y), Vector2i(24, r.size.y - 24)), Color.BLACK, Color.WHITE)
	_paint(fg, und, Rect2i(Vector2i(r.position.x + 24, r.end.y - 24), Vector2i(r.size.x - 24, 24)), Color.BLACK, Color.WHITE, true)
	_paint(fg, und, Rect2i(Vector2i(r.position.x, r.position.y + 24), Vector2i(24, r.size.y - 24)), Color.BLACK, Color.WHITE)
	var gs := Sprite2D.new()
	for im: Image in [bg, glow, fg]:
		var sp := Sprite2D.new()
		sp.texture = ImageTexture.create_from_image(im)
		sp.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
		n.add_child(sp)
		if im == glow:
			gs = sp
	_frame.add_child(n)
	return {"node": n, "glow": gs, "on": false, "t": 99}


func _redraw_wii() -> void:
	var img: Image = _wii_base.duplicate()
	var n := _lines.size()
	var y0 := 193 - n * 32 / 2
	for i in n:
		_wii_text(img, _lines[i], 304 + 4, y0 + 32 * i - 2, Color8(185, 180, 150), Color8(185, 180, 150), 225.0 / 255.0)
		_wii_text(img, _lines[i], 304, y0 + 32 * i, Color.BLACK, Color.WHITE, 225.0 / 255.0)
	if _options.size() > 1 and _btns.is_empty():
		# en el .brlyt el «sí» está a la derecha (x +126) y el «no» a la izquierda
		_btns = [_wii_button(126, _options[0]), _wii_button(-126, _options[1])]
	elif _options.size() <= 1 and not _btns.is_empty():
		for bt in _btns:
			bt.node.queue_free()
		_btns = []
	for i in _btns.size():
		var on := i == _sel
		if _btns[i].on != on:
			_btns[i].on = on
			_btns[i].t = 0 if _t > 0 else 99   # al abrir ya está en su sitio
	if _a_icon:
		# Mismo sitio que en la DS (207, 127 de 256×192), pasado al lienzo de 608×456.
		var g := PortWiiAssets.font_glyph(WII_PICT, 0x22)
		if g.has("img"):
			var im: Image = g.img
			im.convert(Image.FORMAT_RGBA8)
			var c := Vector2i(Vector2(215, 135) * 608.0 / 256.0)
			img.blend_rect(im, Rect2i(Vector2i.ZERO, im.get_size()), c - im.get_size() / 2)
	_frame.texture = ImageTexture.create_from_image(img)


func _redraw() -> void:
	if wii:
		_redraw_wii()
		return
	var img := Image.create(256, 192, false, Image.FORMAT_RGBA8)
	var f := NitroFont.shared()
	if f:
		var y0 := 59 if not _options.is_empty() else 88 - (_lines.size() - 1) * NitroFont.LINE / 2
		for i in _lines.size():
			var ln := _lines[i]
			f.draw(img, ln, (256 - f.width(ln)) / 2, y0 + NitroFont.LINE * i)
		if _a_icon:
			img.blend_rect(_a_tex, Rect2i(0, 0, 16, 16), Vector2i(207, 127))
		var cx := [80, 175]
		for k in _options.size():
			var o: String = _options[k]
			var w := f.width(o)
			var x0: int = cx[k] - w / 2
			f.draw(img, o, x0, 126)
			if k == _sel:
				img.blend_rect(_arrow_r.get_image(), Rect2i(0, 0, 8, 16), Vector2i(x0 - 12, 125))
				img.blend_rect(_arrow_l.get_image(), Rect2i(0, 0, 8, 16), Vector2i(x0 + w + 4, 125))
	_text.texture = ImageTexture.create_from_image(img)


## Entrada (la pasa el mapa): izquierda/derecha cambian, A acepta, B = No.
func input(action: String) -> void:
	if _t < (10 if wii else SCALES.size()) or _closing >= 0 or _saving >= 0:
		return
	if _a_icon:
		if action == "ui_accept":
			PortSound.se("SE_SYS_DECIDE")
			_sel = 0
			_close()
		return
	if save_mode and action == "ui_accept" and _sel == 0:
		PortSound.se("SE_SYS_DECIDE")
		_lines = PackedStringArray([message(11)])
		_options = []
		_saving = 130
		_redraw()
		saving.emit()
		return
	if action in ["ui_left", "ui_right"] and _options.size() > 1:
		var n := (0 if action == "ui_left" else 1) if not wii else (1 if action == "ui_left" else 0)
		if n != _sel:
			_sel = n
			PortSound.se("SE_SYS_CURSOR")
			_redraw()
	elif action == "ui_accept":
		PortSound.se("SE_SYS_DECIDE")
		_close()
	elif action == "ui_cancel":
		_sel = _options.size() - 1 if _options.size() > 1 else 0
		PortSound.se("SE_SYS_BACK")
		_close()


func _wii_process() -> void:
	if _hit >= 0:
		_hit += 1
	if _closing >= 0:
		_closing += 1
		_wii_anim()
		if _closing >= 20:
			closed.emit(0 if _a_icon else (_sel if _options.size() > 1 else 1))
			queue_free()
		return
	if _saving > 0:
		_saving -= 1
		if _saving == 0:
			_saving = -1
			_lines = PackedStringArray([message(12)])
			_a_icon = true
			_redraw()
	_t += 1
	_wii_anim()


func _close() -> void:
	if wii:
		_hit = 0 if _options.size() > 1 else -1
	_closing = 0
	_text.visible = false
	PortSound.se("SE_SYS_WINDOW_CLOSE")


## Aplica las curvas de los .brlan a la ventana, el fondo y los botones (Wii).
func _wii_anim() -> void:
	var k := 216.0 / 456.0
	if _closing >= 0:
		var sc := hermite(WII_OUT, _closing)
		_frame.scale = Vector2.ONE * sc * k
		_frame.modulate.a = sc / 0.997
		_dim.modulate.a = hermite(WII_BG_OUT, maxf(0.0, _closing - 10.0))
	else:
		var sc := hermite(WII_IN, _t)
		_frame.scale = Vector2.ONE * sc * k
		_frame.modulate.a = sc / 0.997
		_dim.modulate.a = hermite(WII_BG_IN, _t)
	for i in _btns.size():
		var bt: Dictionary = _btns[i]
		var t := float(bt.t)
		var s := hermite(WII_ON if bt.on else WII_OFF, t)
		if bt.on and _hit >= 0:
			s = hermite(WII_HIT, _hit)
		bt.node.scale = Vector2.ONE * s
		bt.glow.modulate.a = hermite(WII_GLOW_ON if bt.on else WII_GLOW_OFF, t) / 255.0
		bt.t += 1


func _physics_process(_d: float) -> void:
	if wii:
		_wii_process()
		return
	if _closing >= 0:
		_closing += 1
		var k: int = SCALES.size() - 1 - _closing
		if k < 0:
			closed.emit(0 if _a_icon else (_sel if _options.size() > 1 else 1))
			queue_free()
			return
		_frame.scale = Vector2.ONE * SCALES[k] * (216.0 / 456.0 if wii else 1.0)
		if wii and k == SCALES.size() - 2:
			_frame.texture = ImageTexture.create_from_image(_wii_base)   # sin texto al cerrar
		return
	if _saving > 0:
		_saving -= 1
		if _saving == 0:
			_saving = -1
			_lines = PackedStringArray([message(12)])
			_a_icon = true
			_redraw()
		return
	_t += 1
	if _t < SCALES.size():
		_frame.scale = Vector2.ONE * SCALES[_t] * (216.0 / 456.0 if wii else 1.0)
	elif _t == SCALES.size():
		_text.visible = not wii
		if wii:
			_redraw()
