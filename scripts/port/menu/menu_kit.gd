extends RefCounted
## Piezas del menú (concepto aprobado v17, estilo New Super Mario Bros. Wii) dibujadas en Image con
## los archivos del jugador: letra y texturas del Wii (PortWiiAssets) y gráficos de la ROM (RomStore).
## Mismas medidas y operaciones que el concepto. Nada de esto se guarda en el proyecto.

const P := preload("res://scripts/port/menu/menu_paint.gd")

const W := 1280
const H := 720
const TOP := 150            # fin de la franja de arriba
const MID0 := 170           # franja central
const MID1 := 590
const M := 48               # margen izquierdo/derecho
const BAND_T := MID0 + 21 + 24
const GS := "Layout/gameScene/gameScene.arc"
const SI := "Layout/stockItem/stockItem.arc"
const ORANGE := [Color8(255, 236, 60), Color8(255, 150, 0)]    # colores por defecto de text()
const GOLD := [Color8(255, 240, 60), Color8(255, 165, 0)]
const WHITE2 := [Color8(255, 255, 255), Color8(232, 232, 232)]
const DARK := Color8(20, 24, 40)
const BLACK := Color8(0, 0, 0)

static var _cache := {}


static func wii() -> bool:
	return PortWiiAssets.available()


# --- Texturas del Wii --------------------------------------------------------------------------

## Imagen de una textura del Wii por nombre (busca en gameScene y stockItem).
static func tex(name: String) -> Image:
	var key := "tex|" + name
	if _cache.has(key):
		return _cache[key]
	var out: Image = null
	for a in [GS, SI]:
		var t := PortWiiAssets.texture(a, name + ".tpl")
		if t != null:
			out = t.get_image()
			out.convert(P.FMT)
			break
	if out == null:
		out = P.img(8, 8)
	_cache[key] = out
	return out


static func wtex(name: String, s: float) -> Image:
	var t := tex(name)
	return P.lanczos(t, int(t.get_width() * s), int(t.get_height() * s))


# --- Letra del Wii (mj2d01_marioFont) ----------------------------------------------------------

static func _widths() -> Dictionary:
	if _cache.has("cwdh"):
		return _cache.cwdh
	var out := {}
	PortWiiAssets.glyph("A")
	var d: PackedByteArray = PortWiiAssets._font.get("_d", PackedByteArray())
	var j := 0
	while d.size() > 0:
		j = PortWiiAssets._find_from(d, "CWDH", j)
		if j < 0:
			break
		var a := PortWiiAssets._u16(d, j + 8)
		var b := PortWiiAssets._u16(d, j + 10)
		for i in range(b - a + 1):
			var o := j + 16 + i * 3
			out[a + i] = [d[o] if d[o] < 128 else d[o] - 256, d[o + 1], d[o + 2]]
		j += 4
	_cache.cwdh = out
	return out


## Texto: relleno con degradado (arriba→abajo), borde oscuro según la intensidad del glifo; se
## recorta a lo pintado y se escala con Lanczos.
static func text(s: String, scale := 1.0, top: Color = ORANGE[0], bot: Color = ORANGE[1], outline: Color = BLACK) -> Image:
	var key := "t|%s|%s|%s|%s|%s" % [s, scale, top, bot, outline]
	if _cache.has(key):
		return _cache[key]
	var wd := _widths()
	var glyphs := []
	var wsum := 0
	for ch in s:
		var gi := PortWiiAssets._cmap(PortWiiAssets._font["_d"], ch.unicode_at(0))
		var g: Texture2D = PortWiiAssets.glyph(ch) if gi >= 0 else null
		var w3: Array = wd.get(gi, [0, 60, 60])
		glyphs.append([g, w3])
		wsum += int(w3[2])
	var gh := 63
	var im := P.img(wsum + 60, gh)
	var x := 0
	for e in glyphs:
		if e[0] != null:
			var gimg: Image = e[0].get_image()
			gimg.convert(P.FMT)
			P.comp(im, gimg, x + int(e[1][0]), 0)
		x += int(e[1][2])
	var d := im.get_data()
	var iw := im.get_width()
	for y in gh:
		var t := float(y) / gh
		var fr := int(top.r8 * (1 - t) + bot.r8 * t)
		var fg := int(top.g8 * (1 - t) + bot.g8 * t)
		var fb := int(top.b8 * (1 - t) + bot.b8 * t)
		for xx in iw:
			var p := (y * iw + xx) * 4
			if d[p + 3] == 0:
				continue
			var k := d[p] / 255.0
			d[p] = int(outline.r8 * (1 - k) + fr * k)
			d[p + 1] = int(outline.g8 * (1 - k) + fg * k)
			d[p + 2] = int(outline.b8 * (1 - k) + fb * k)
	im.set_data(iw, gh, false, P.FMT, d)
	im = P.trim(im)
	if scale != 1.0:
		im = P.lanczos(im, int(im.get_width() * scale), int(im.get_height() * scale))
	_cache[key] = im
	return im


static func textc(s: String, scale: float, cols: Array, outline: Color = BLACK) -> Image:
	return text(s, scale, cols[0], cols[1], outline)


# --- Barras y botones del Wii ------------------------------------------------------------------

## Barra blanca redondeada del Wii (im_miniWindowBar) estirada por el centro y teñida.
static func bar(w: int, h: int, col: Color, alpha := 255) -> Image:
	var key := "bar|%d|%d|%s|%d" % [w, h, col, alpha]
	if _cache.has(key):
		return _cache[key].duplicate()
	var b := tex("im_miniWindowBar_32_400_00")
	var e := 14
	var sc := float(h) / b.get_height()
	var L := P.lanczos(P.crop(b, 0, 0, e, b.get_height()), int(e * sc), h)
	var R := P.lanczos(P.crop(b, b.get_width() - e, 0, b.get_width(), b.get_height()), int(e * sc), h)
	var Mi := P.lanczos(P.crop(b, e, 0, b.get_width() - e, b.get_height()), w - L.get_width() - R.get_width(), h)
	var o := P.img(w, h)
	P.comp(o, L, 0, 0)
	P.comp(o, Mi, L.get_width(), 0)
	P.comp(o, R, w - R.get_width(), 0)
	o = P.tint(o, col, alpha)
	_cache[key] = o
	return o.duplicate()


## Brillo de arriba de los botones del Wii.
static func gloss(b: Image) -> Image:
	var w := b.get_width()
	var h := b.get_height()
	var g := P.img(w, h)
	var hh := int(h * 0.48)
	for y in hh:
		g.fill_rect(Rect2i(0, y, w, 1), Color8(255, 255, 255, int(70 * (1 - float(y) / hh))))
	P.mul_alpha(g, P.alpha_of(b))
	P.comp(b, g, 0, 0)
	return b


static func shadow(im: Image, off := 6, a := 110) -> Image:
	return P.shadow(im, off, a)


## Halo: copia del contorno en un color, desenfocada, con la imagen encima.
static func glow(im: Image, col := Color8(255, 255, 200), r := 14, a := 160) -> Image:
	var g := P.img(im.get_width() + 4 * r, im.get_height() + 4 * r)
	var m := P.alpha_of(im)
	for k in m.size():
		m[k] = a if m[k] > 0 else 0
	var gg := P.img(im.get_width(), im.get_height(), Color(col, 0.0))
	gg.fill(Color8(col.r8, col.g8, col.b8, 0))
	P.put_alpha(gg, m)
	P.comp(g, gg, 2 * r, 2 * r)
	g = P.blur(g, r)
	P.comp(g, im, 2 * r, 2 * r)
	return g


## Botón ovalado con texto centrado (y opcionalmente un icono).
static func pill(label: String, col: Color, w := -1, h := 72, sc := 0.62, tc: Array = WHITE2, icon: Image = null) -> Image:
	var t := textc(label, sc, tc)
	var iw := 0 if icon == null else icon.get_width() + 14
	if w < 0:
		w = t.get_width() + iw + 70
	var b := bar(w, h, col, 240)
	if icon != null:
		P.comp(b, icon, 18, (h - icon.get_height()) / 2)
	P.comp(b, t, iw + (w - iw - t.get_width()) / 2, (h - t.get_height()) / 2)
	return b


## Recorta (o encaja) una imagen en w×h y la enmarca con esquinas redondeadas.
static func frame_img(src: Image, w: int, h: int, r := 16, pad := 10, fill := Color8(255, 255, 255), contain := false, smooth := false) -> Image:
	var k: float = minf(float(w) / src.get_width(), float(h) / src.get_height()) if contain else maxf(float(w) / src.get_width(), float(h) / src.get_height())
	var nw := int(src.get_width() * k + 0.5)
	var nh := int(src.get_height() * k + 0.5)
	var im := P.lanczos(src, nw, nh) if smooth else P.nearest(src, nw, nh)
	if contain:
		var bg := P.img(w, h, Color8(255, 255, 255))
		P.comp(bg, im, (w - nw) / 2, (h - nh) / 2)
		im = bg
	else:
		im = P.crop(im, (nw - w) / 2, (nh - h) / 2, (nw - w) / 2 + w, (nh - h) / 2 + h)
	P.put_alpha(im, P.rr_mask(w, h, 0, 0, w - 1, h - 1, r))
	var fr := P.img(w + 2 * pad, h + 2 * pad)
	P.rrect(fr, 0, 0, w + 2 * pad - 1, h + 2 * pad - 1, r + pad, fill)
	P.comp(fr, im, pad, pad)
	return fr


# --- Fondos de la ROM (pantalla de título del DS) ------------------------------------------------

## Capas d_2d_I_M_{back,free,tikei}_demo_castle (512 de ancho, se repiten).
static func _layers() -> Dictionary:
	if _cache.has("layers"):
		return _cache.layers
	var bld := NsmbLevelBuilder.new(RomStore.get_file)
	var out := {}
	for L in [["back", 576, 10], ["free", 256, 8], ["tikei", 192, 2]]:
		var im: Image = bld._render_background({"ncg": "/BG_ncg/d_2d_I_M_%s_demo_castle_ncg.bin" % L[0],
			"ncl": "/BG_ncl/d_2d_I_M_%s_demo_castle_ncl.bin" % L[0],
			"nsc": "/BG_nsc/d_2d_I_M_%s_demo_castle_nsc.bin" % L[0], "tile_offset": L[1], "palette_base": L[2]})
		if im != null:
			im.convert(P.FMT)
		out[L[0]] = im
	_cache.layers = out
	return out


## Pinta las capas en una imagen w×192. back: desplazamiento de cada franja de nubes
## [filas 0-63, 64-103, 104-191] para cada columna (función x -> [a, b, c]).
static func _scene(w: int, x0: int, back_offs: Callable, free_off: int, tikei_off: int) -> Image:
	var Ls := _layers()
	var out := P.img(w, 192)
	var back: Image = Ls.back
	if back != null:
		for x in w:
			var o: Array = back_offs.call(x)
			for band in [[0, 64, o[0]], [64, 104, o[1]], [104, 192, o[2]]]:
				var sx := posmod(x0 + x + int(band[2]), back.get_width())
				out.blit_rect(back, Rect2i(sx, 288 + band[0], 1, band[1] - band[0]), Vector2i(x, band[0]))
	for n in [["free", free_off], ["tikei", tikei_off]]:
		var L: Image = Ls[n[0]]
		if L == null:
			continue
		for x in w:
			var sx := posmod(x0 + x + int(n[1]), L.get_width())
			out.blend_rect(L, Rect2i(sx, 288, 1, 192), Vector2i(x, 0))
	return out


## Flores 3D (s_hana1/2) ya renderizadas a 64×64 (1 px por unidad): opacas donde alfa > 128.
static func _flower(dst: Image, f: Image, ox: int, oy: int) -> void:
	if f == null:
		return
	for y in f.get_height():
		for x in f.get_width():
			var c := f.get_pixel(x, y)
			if c.a8 > 128:
				var X := ox - 32 + x
				var Y := oy - 32 + y
				if X >= 0 and Y >= 0 and X < dst.get_width() and Y < dst.get_height():
					dst.set_pixel(X, Y, Color(c, 1.0))


## Objetos (OBJ) del título medidos en melonDS: [x, y, ancho, alto, tile (32 bytes), paleta, prioridad].
const TITLE_OBJS := [
	[121, 120, 8, 8, 388, 0, 0], [40, 168, 32, 16, 348, 0, 0], [72, 168, 32, 16, 356, 0, 0],
	[104, 168, 32, 16, 364, 0, 0], [136, 168, 32, 16, 372, 0, 0], [168, 168, 32, 16, 380, 0, 0],
	[235, 88, 32, 32, 392, 2, 0], [19, 24, 64, 64, 408, 2, 0], [83, 24, 64, 64, 472, 2, 0],
	[147, 24, 64, 64, 536, 2, 0], [211, 56, 16, 32, 600, 2, 0], [19, 88, 64, 32, 608, 2, 0],
	[83, 88, 64, 32, 640, 2, 0], [147, 88, 64, 32, 672, 2, 0], [211, 88, 16, 32, 704, 2, 0],
	[227, 88, 8, 32, 712, 2, 0], [31, 10, 64, 64, 0, 1, 1], [95, 10, 8, 32, 64, 1, 1],
	[95, 42, 8, 32, 68, 1, 1], [96, 28, 64, 32, 72, 0, 1], [160, 28, 32, 32, 104, 0, 1],
	[192, 28, 8, 32, 120, 0, 1], [26, 60, 64, 64, 124, 0, 1], [90, 60, 64, 64, 188, 0, 1],
	[154, 60, 64, 64, 252, 0, 1], [218, 60, 32, 64, 316, 0, 1],
]


## Logo y "©2006 Nintendo" (OBJ 4 bpp de UI_O_menu_title_logo), en una imagen 256×192.
static func title_objs() -> Image:
	if not _cache.has("objs"):
		_cache.objs = _objs_image(range(TITLE_OBJS.size()))
	return _cache.objs


static func _objs_image(which: Array) -> Image:
	var img := P.img(256, 192)
	var g := NdsRom.lz77(RomStore.get_file("/uiStudio/UI_O_menu_title_logo_o_u_ncg.bin"))
	var p := NdsRom.lz77(RomStore.get_file("/uiStudio/d_2d_UI_O_menu_title_logo_o_u_ncl.bin"))
	if g.size() == 0 or p.size() == 0:
		return img
	var pal: Array[Color] = []
	for i in p.size() / 2:
		var v := p[i * 2] | (p[i * 2 + 1] << 8)
		pal.append(Color8(((v & 31) << 3) | ((v & 31) >> 2), (((v >> 5) & 31) << 3) | (((v >> 5) & 31) >> 2),
			(((v >> 10) & 31) << 3) | (((v >> 10) & 31) >> 2)))
	# prioridad 1 primero; dentro de cada prioridad, el índice más alto primero (el 0 queda encima)
	var order := []
	for i in which:
		order.append(i)
	order.sort_custom(func(a, b):
		var A: Array = TITLE_OBJS[a]
		var B: Array = TITLE_OBJS[b]
		return A[6] > B[6] if A[6] != B[6] else a > b)
	for i in order:
		var o: Array = TITLE_OBJS[i]
		var tw: int = o[2] / 8
		for k in tw * (o[3] / 8):
			var t: int = o[4] + k
			var X: int = o[0] + (k % tw) * 8
			var Y: int = o[1] + (k / tw) * 8
			for yy in 8:
				for xx in 8:
					var b := g[t * 32 + yy * 4 + xx / 2]
					var c := (b >> 4) if (xx & 1) else (b & 15)
					if c == 0:
						continue
					var px := X + xx
					var py := Y + yy
					if px >= 0 and px < 256 and py >= 0 and py < 192:
						img.set_pixel(px, py, pal[o[5] * 16 + c])
	return img


const T_SIDE := 43                    # columnas DS a cada lado del título (342 = 256 + 2·43)
const T_KX := 1280.0 / 342.0          # escala del título: ×4 por bloques y Lanczos a 1280×720
const T_KY := 720.0 / 192.0
const T_OFFS := [39, 28, 17]          # nubes (franjas 0-63, 64-103, 104-191) en el fotograma 400 del DS
const T_SPEED := [0.25, 0.125, 0.0]   # px del DS por fotograma (60 por segundo), medidos en melonDS
const T_FLOWERS := [["s_hana1", 89], ["s_hana2", 216]]   # flores del título: modelo y x del DS (pie en y=160)


## Escala una imagen del título (resolución DS) como la v17: ×4 por bloques y Lanczos.
static func t_scale(im: Image) -> Image:
	var big := P.blocks(im, 4)
	return P.lanczos(big, roundi(im.get_width() * T_KX), roundi(im.get_height() * T_KY))


## Partes del título para animarlo: franjas de nubes que se desplazan (tiras más anchas que la
## pantalla), delante (cerros, castillo, suelo, © y destello), logo aparte y posiciones de las flores.
static func title_parts() -> Dictionary:
	if _cache.has("tparts"):
		return _cache.tparts
	var Ls := _layers()
	var back: Image = Ls.back
	var out := {}
	var strips := []
	for k in 2:
		var y0: int = [0, 64][k]
		var y1: int = [64, 104][k]
		var w := 342 + 256
		var st := P.img(w, y1 - y0)
		if back != null:
			for x in w:
				st.blit_rect(back, Rect2i(posmod(-T_SIDE + x + int(T_OFFS[k]), back.get_width()), 288 + y0, 1, y1 - y0), Vector2i(x, 0))
		strips.append({"img": t_scale(st), "y": roundi(y0 * T_KY), "speed": T_SPEED[k]})
	out.strips = strips
	var fr := _scene(342, -T_SIDE, func(_x): return T_OFFS, 0, 0)
	# lo de arriba de la franja de abajo es de las tiras: se deja transparente donde solo hay cielo de back
	var Lf := P.img(342, 192)
	P.paste(Lf, P.crop(fr, 0, 104, 342, 192), 0, 104)
	for n in ["free", "tikei"]:
		var L: Image = Ls[n]
		if L == null:
			continue
		for x in 342:
			Lf.blend_rect(L, Rect2i(posmod(-T_SIDE + x, L.get_width()), 288, 1, 104), Vector2i(x, 0))
	var objs := title_objs()
	var small := P.img(342, 192)
	var logo := P.img(342, 192)
	P.comp(small, _objs_image([0, 1, 2, 3, 4, 5]), T_SIDE, 0)
	P.comp(logo, _objs_image(range(6, TITLE_OBJS.size())), T_SIDE, 0)
	out.front = t_scale(Lf)
	out.small = t_scale(small)
	out.logo = t_scale(logo)
	out.flowers = []
	for f in T_FLOWERS:
		out.flowers.append({"model": f[0], "x": roundi((T_SIDE + f[1] - 32) * T_KX), "y": roundi((160 - 32) * T_KY)})
	_cache.tparts = out
	return out


## Fotograma de una flor (64×64, 1 px por unidad) escalado como el título.
static func t_flower(f64: Image) -> Image:
	var o := P.img(64, 64)
	_flower(o, f64, 32, 32)
	return t_scale(o)


## Fondo de las demás pantallas (la pantalla de arriba del DS en el menú, ampliada ×5).
static func ds_top(flowers: Dictionary) -> Image:
	if _cache.has("ds_top"):
		return _cache.ds_top
	var sc := _scene(256, 0, func(_x): return [9, 4, 0], 477, 425)
	_flower(sc, flowers.get("b1"), 175, 160)
	_cache.ds_top = sc
	return sc


## Base común: cielo arriba, nivel desenfocado y oscurecido con rayas en medio, suelo abajo y las
## dos líneas separadoras. Se guarda en user:// (se hace una vez; el desenfoque tarda).
static func base(flowers: Dictionary) -> Image:
	if _cache.has("base"):
		return _cache.base.duplicate()
	var path := "user://menu_cache/base_v1.png"
	var C: Image = null
	if FileAccess.file_exists(path):
		C = Image.load_from_file(path)
		if C != null:
			C.convert(P.FMT)
	if C == null:
		var bg := P.crop(P.blocks(ds_top(flowers), 5), 0, 200, 1280, 920)
		C = bg.duplicate()
		for y in TOP:
			var t := float(y) / TOP
			C.fill_rect(Rect2i(0, y, W, 1), Color8(int(150 + 40 * t), int(226 + 16 * t), 248))
		# el desenfoque solo alcanza ~31 filas: basta con una franja con margen
		var mid := P.crop(P.blur(P.crop(bg, 0, MID0 - 40, W, MID1 + 40), 10, 3), 0, 40, W, 40 + MID1 - MID0)
		mid = P.brightness(mid, 0.55)
		for y in range(0, mid.get_height(), 4):
			mid.fill_rect(Rect2i(0, y, W, 1), Color8(0, 0, 0, 40))
		P.paste(C, mid, 0, MID0)
		var low := P.blur(P.crop(bg, 0, MID1, W, H), 2, 3)
		P.paste(C, low, 0, MID1)
		for y0 in [TOP, MID1]:
			P.rect(C, 0, y0, W, y0 + 20, Color8(120, 116, 60))
			P.rect(C, 0, y0 + 3, W, y0 + 17, Color8(214, 206, 96))
			P.rect(C, 0, y0 + 8, W, y0 + 12, Color8(236, 230, 140))
		DirAccess.make_dir_recursive_absolute("user://menu_cache")
		C.save_png(path)
	_cache.base = C
	return C.duplicate()


## Halo amarillo detrás del personaje elegido (solo dentro de la franja central).
static func glow_image(r := 150, col := Color8(255, 240, 140, 150)) -> Image:
	var key := "glow|%d" % r
	var gl: Image = _cache.get(key)
	if gl == null:
		var path := "user://menu_cache/glow_%d.png" % r
		if FileAccess.file_exists(path):
			gl = Image.load_from_file(path)
			gl.convert(P.FMT)
		else:
			gl = P.img(4 * r, 4 * r)
			P.ellipse(gl, r, r, 3 * r, 3 * r, col)
			gl = P.blur(gl, r * 0.3)
			DirAccess.make_dir_recursive_absolute("user://menu_cache")
			gl.save_png(path)
		_cache[key] = gl
	return gl


static func glow_at(C: Image, cx: int, cy: int, r := 150) -> void:
	var gl := glow_image(r)
	var L := P.img(W, H)
	P.comp(L, gl, cx - 2 * r, cy - 2 * r)
	var band := PackedByteArray()
	band.resize(W * H)
	for y in range(MID0 + 21, MID1):
		for x in W:
			band[y * W + x] = 255
	P.mul_alpha(L, band)
	P.comp(C, L, 0, 0)
