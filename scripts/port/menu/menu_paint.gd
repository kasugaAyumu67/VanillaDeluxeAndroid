extends RefCounted
## Dibujo 2D sobre Image con las mismas operaciones con las que se hizo el concepto aprobado (v17):
## componer con alfa, redimensionar (Lanczos con alfa premultiplicado, vecino más cercano), teñir
## con la luminancia, desenfoque gaussiano (tres pasadas de caja), rectángulos redondeados,
## elipses y sombras. Todo en RGBA8 y en tiempo de ejecución.

const FMT := Image.FORMAT_RGBA8


static func img(w: int, h: int, c := Color(0, 0, 0, 0)) -> Image:
	var i := Image.create_empty(maxi(w, 1), maxi(h, 1), false, FMT)
	if c != Color(0, 0, 0, 0):
		i.fill(c)
	return i


static func c8(r: int, g: int, b: int, a := 255) -> Color:
	return Color8(r, g, b, a)


## Pone src encima de dst (mezcla por alfa), recortando lo que salga.
static func comp(dst: Image, src: Image, x: int, y: int) -> void:
	if src == null:
		return
	dst.blend_rect(src, Rect2i(Vector2i.ZERO, src.get_size()), Vector2i(x, y))


## Copia src sobre dst sin mezclar (sustituye los píxeles, alfa incluido).
static func paste(dst: Image, src: Image, x: int, y: int) -> void:
	dst.blit_rect(src, Rect2i(Vector2i.ZERO, src.get_size()), Vector2i(x, y))


static func crop(src: Image, x0: int, y0: int, x1: int, y1: int) -> Image:
	var o := img(x1 - x0, y1 - y0)
	o.blit_rect(src, Rect2i(x0, y0, x1 - x0, y1 - y0), Vector2i.ZERO)
	return o


## Caja de los píxeles con alfa > 0 (como getbbox): [x0, y0, x1, y1] o vacío.
static func bbox(i: Image) -> Rect2i:
	return i.get_used_rect()


static func trim(i: Image) -> Image:
	var r := i.get_used_rect()
	return i.get_region(r) if r.size.x > 0 else i


## Lanczos con alfa premultiplicado.
static func lanczos(src: Image, w: int, h: int) -> Image:
	var i := src.duplicate()
	if i.get_format() != FMT:
		i.convert(FMT)
	if i.get_size() == Vector2i(w, h):
		return i
	_premul(i)
	i.resize(maxi(w, 1), maxi(h, 1), Image.INTERPOLATE_LANCZOS)
	_unpremul(i)
	return i


static func scale(src: Image, k: float) -> Image:
	return lanczos(src, int(src.get_width() * k), int(src.get_height() * k))


## Vecino más cercano con el centro del píxel (igual para ampliar y reducir).
static func nearest(src: Image, w: int, h: int) -> Image:
	var sw := src.get_width()
	var sh := src.get_height()
	var s := src.get_data()
	var d := PackedByteArray()
	d.resize(w * h * 4)
	var xs := PackedInt32Array()
	xs.resize(w)
	for x in w:
		xs[x] = mini(int((x + 0.5) * sw / w), sw - 1) * 4
	for y in h:
		var sy := mini(int((y + 0.5) * sh / h), sh - 1) * sw * 4
		var o := y * w * 4
		for x in w:
			var p := sy + xs[x]
			d[o] = s[p]
			d[o + 1] = s[p + 1]
			d[o + 2] = s[p + 2]
			d[o + 3] = s[p + 3]
			o += 4
	return Image.create_from_data(w, h, false, FMT, d)


## Ampliación entera por bloques (vecino más cercano).
static func blocks(src: Image, k: int) -> Image:
	var i := src.duplicate()
	i.resize(src.get_width() * k, src.get_height() * k, Image.INTERPOLATE_NEAREST)
	return i


static func _premul(i: Image) -> void:
	var d := i.get_data()
	for p in range(0, d.size(), 4):
		var a := d[p + 3]
		if a == 255:
			continue
		if a == 0:
			d[p] = 0
			d[p + 1] = 0
			d[p + 2] = 0
			continue
		for k in 3:
			var t := d[p + k] * a + 128
			d[p + k] = ((t >> 8) + t) >> 8
	i.set_data(i.get_width(), i.get_height(), false, FMT, d)


static func _unpremul(i: Image) -> void:
	var d := i.get_data()
	for p in range(0, d.size(), 4):
		var a := d[p + 3]
		if a == 255 or a == 0:
			continue
		for k in 3:
			d[p + k] = mini(255, (255 * d[p + k]) / a)
	i.set_data(i.get_width(), i.get_height(), false, FMT, d)


## Tiñe con la luminancia (L de PIL) por un color, y multiplica el alfa.
static func tint(src: Image, col: Color, alpha := 255) -> Image:
	var d := src.get_data()
	var r := col.r8
	var g := col.g8
	var b := col.b8
	for p in range(0, d.size(), 4):
		var l := (d[p] * 19595 + d[p + 1] * 38470 + d[p + 2] * 7471 + 0x8000) >> 16
		d[p] = l * r / 255
		d[p + 1] = l * g / 255
		d[p + 2] = l * b / 255
		d[p + 3] = d[p + 3] * alpha / 255
	return Image.create_from_data(src.get_width(), src.get_height(), false, FMT, d)


## Sustituye el alfa por alfa·k/255 y el color por negro (base de una sombra).
static func shadow(src: Image, off := 6, a := 110) -> Image:
	var d := src.get_data()
	for p in range(0, d.size(), 4):
		d[p] = 0
		d[p + 1] = 0
		d[p + 2] = 0
		d[p + 3] = d[p + 3] * a / 255
	var s := Image.create_from_data(src.get_width(), src.get_height(), false, FMT, d)
	var o := img(src.get_width() + off, src.get_height() + off)
	comp(o, s, off, off)
	comp(o, src, 0, 0)
	return o


## Multiplica el alfa de i por una máscara (0..255 por píxel, mismo tamaño).
static func mul_alpha(i: Image, mask: PackedByteArray) -> void:
	var d := i.get_data()
	for k in mask.size():
		var t := d[k * 4 + 3] * mask[k] + 128
		d[k * 4 + 3] = ((t >> 8) + t) >> 8
	i.set_data(i.get_width(), i.get_height(), false, FMT, d)


static func alpha_of(i: Image) -> PackedByteArray:
	var d := i.get_data()
	var m := PackedByteArray()
	m.resize(d.size() / 4)
	for k in m.size():
		m[k] = d[k * 4 + 3]
	return m


## Pone el alfa (sustituye).
static func put_alpha(i: Image, mask: PackedByteArray) -> void:
	var d := i.get_data()
	for k in mask.size():
		d[k * 4 + 3] = mask[k]
	i.set_data(i.get_width(), i.get_height(), false, FMT, d)


## Máscara de rectángulo redondeado [x0,y0,x1,y1] (incluidos) en una imagen w×h.
static func rr_mask(w: int, h: int, x0: int, y0: int, x1: int, y1: int, r: float) -> PackedByteArray:
	var m := PackedByteArray()
	m.resize(w * h)
	var rr := (r + 0.5) * (r + 0.5)
	for y in range(maxi(y0, 0), mini(y1 + 1, h)):
		var cy := clampf(y, y0 + r, y1 - r)
		var dy := y - cy
		for x in range(maxi(x0, 0), mini(x1 + 1, w)):
			var cx := clampf(x, x0 + r, x1 - r)
			var dx := x - cx
			if dx * dx + dy * dy <= rr:
				m[y * w + x] = 255
	return m


## Rellena (sin mezclar) un rectángulo redondeado, como ImageDraw.rounded_rectangle.
static func rrect(i: Image, x0: int, y0: int, x1: int, y1: int, r: float, col: Color) -> void:
	var w := i.get_width()
	var m := rr_mask(w, i.get_height(), x0, y0, x1, y1, r)
	var d := i.get_data()
	var c := [col.r8, col.g8, col.b8, col.a8]
	for k in m.size():
		if m[k]:
			d[k * 4] = c[0]
			d[k * 4 + 1] = c[1]
			d[k * 4 + 2] = c[2]
			d[k * 4 + 3] = c[3]
	i.set_data(w, i.get_height(), false, FMT, d)


## Rellena (sin mezclar) un rectángulo [x0,y0,x1,y1] incluidos.
static func rect(i: Image, x0: int, y0: int, x1: int, y1: int, col: Color) -> void:
	var r := Rect2i(x0, y0, x1 - x0 + 1, y1 - y0 + 1).intersection(Rect2i(Vector2i.ZERO, i.get_size()))
	if r.size.x > 0 and r.size.y > 0:
		i.fill_rect(r, col)


## Elipse rellena (sin mezclar) en la caja [x0,y0,x1,y1].
static func ellipse(i: Image, x0: int, y0: int, x1: int, y1: int, col: Color) -> void:
	var cx := (x0 + x1) / 2.0
	var cy := (y0 + y1) / 2.0
	var ax := (x1 - x0 + 1) / 2.0
	var ay := (y1 - y0 + 1) / 2.0
	for y in range(maxi(y0, 0), mini(y1 + 1, i.get_height())):
		for x in range(maxi(x0, 0), mini(x1 + 1, i.get_width())):
			var dx := (x - cx) / ax
			var dy := (y - cy) / ay
			if dx * dx + dy * dy <= 1.0:
				i.set_pixel(x, y, col)


## Polígono relleno (sin mezclar), con borde opcional.
static func polygon(i: Image, pts: Array, col: Color, outline = null) -> void:
	var poly := PackedVector2Array(pts)
	var lo := Vector2(1e9, 1e9)
	var hi := Vector2(-1e9, -1e9)
	for p in pts:
		lo = lo.min(p)
		hi = hi.max(p)
	for y in range(int(lo.y), int(hi.y) + 1):
		for x in range(int(lo.x), int(hi.x) + 1):
			if x < 0 or y < 0 or x >= i.get_width() or y >= i.get_height():
				continue
			if Geometry2D.is_point_in_polygon(Vector2(x, y), poly) or _on_edge(Vector2(x, y), pts):
				i.set_pixel(x, y, col)
	if outline != null:
		for k in pts.size():
			_line(i, pts[k], pts[(k + 1) % pts.size()], outline)


static func _on_edge(p: Vector2, pts: Array) -> bool:
	for k in pts.size():
		var a: Vector2 = pts[k]
		var b: Vector2 = pts[(k + 1) % pts.size()]
		if Geometry2D.get_closest_point_to_segment(p, a, b).distance_to(p) < 0.5:
			return true
	return false


static func _line(i: Image, a: Vector2, b: Vector2, col: Color) -> void:
	var n := int(maxf(absf(b.x - a.x), absf(b.y - a.y)))
	for k in n + 1:
		var p := a.lerp(b, float(k) / maxf(n, 1))
		var q := Vector2i(roundi(p.x), roundi(p.y))
		if Rect2i(Vector2i.ZERO, i.get_size()).has_point(q):
			i.set_pixel(q.x, q.y, col)


# --- Desenfoque gaussiano (como Pillow: 3 pasadas de caja con radio fraccionario) -----------------

static func _box_radius(radius: float, passes := 3) -> float:
	var s2 := radius * radius / passes
	var L := sqrt(12.0 * s2 + 1.0)
	var l := floorf((L - 1.0) / 2.0)
	var a := (2 * l + 1) * (l * (l + 1) - 3 * s2)
	a /= 6 * (s2 - (l + 1) * (l + 1))
	return l + a


static func blur(src: Image, radius: float, channels := 4) -> Image:
	if radius <= 0:
		return src.duplicate()
	var w := src.get_width()
	var h := src.get_height()
	var d := src.get_data()
	var fr := _box_radius(radius)
	var r := int(fr)
	var ww := int(float(1 << 24) / (fr * 2 + 1))
	var fw := ((1 << 24) - (r * 2 + 1) * ww) / 2
	var ext := PackedInt32Array()
	var line := PackedInt32Array()
	# horizontal: 3 pasadas por fila; luego vertical: 3 pasadas por columna (como Pillow)
	for dir in 2:
		var n := w if dir == 0 else h
		var lines := h if dir == 0 else w
		var step := 4 if dir == 0 else w * 4
		var lstep := w * 4 if dir == 0 else 4
		line.resize(n)
		ext.resize(n + 2 * r + 2)
		for li in lines:
			for ch in channels:
				var base := li * lstep + ch
				for x in n:
					line[x] = d[base + x * step]
				for _p in 3:
					_box_line(line, ext, n, r, ww, fw)
				for x in n:
					d[base + x * step] = line[x]
	return Image.create_from_data(w, h, false, FMT, d)


## Una pasada de caja sobre line (en el sitio). ext: búfer de trabajo de tamaño n + 2r + 2.
static func _box_line(line: PackedInt32Array, ext: PackedInt32Array, n: int, r: int, ww: int, fw: int) -> void:
	var first := line[0]
	var last := line[n - 1]
	for i in r + 1:
		ext[i] = first
		ext[n + r + 1 + i] = last
	for i in n:
		ext[r + 1 + i] = line[i]
	var acc := 0
	for i in range(1, 2 * r + 2):
		acc += ext[i]
	var span := 2 * r + 2
	for x in n:
		line[x] = (acc * ww + (ext[x] + ext[x + span]) * fw + (1 << 23)) >> 24
		acc += ext[x + span] - ext[x + 1]


## Oscurece como ImageEnhance.Brightness (mezcla con negro; el alfa se conserva).
static func brightness(src: Image, k: float) -> Image:
	var d := src.get_data()
	for p in range(0, d.size(), 4):
		d[p] = int(d[p] * k)
		d[p + 1] = int(d[p + 1] * k)
		d[p + 2] = int(d[p + 2] * k)
	return Image.create_from_data(src.get_width(), src.get_height(), false, FMT, d)
