class_name PortWiiAssets
## Lee recursos de la copia del jugador de New Super Mario Bros. Wii (carpeta extraída con Dolphin:
## .../DATA/files). Nada de esto va en el proyecto: se carga en tiempo de ejecución, igual que la ROM.
## Ruta: variable de entorno WII_DIR, el archivo user://wii_dir.txt (una línea con la ruta), o la carpeta wii_files/ junto al proyecto.
## Formatos: U8 (.arc), TPL (I4, I8, IA4, IA8, RGB565, RGB5A3, RGBA8, CMPR) y BRFNT (hojas IA4).

static var _arcs := {}
static var _tex := {}
static var _font := {}


static func root() -> String:
	var d := OS.get_environment("WII_DIR")
	if d == "" and FileAccess.file_exists("user://wii_dir.txt"):
		d = FileAccess.get_file_as_string("user://wii_dir.txt").strip_edges()
	if d == "":
		# Carpeta local del proyecto: copia aquí Layout/ y US/ (o todo DATA/files) y se usa sola.
		for c in ["res://wii_files", "res://../wii_files", "res://../Archivos nsmbwii/DATA/files",
				"res://../../New Super Mario Bros. Wii (USA) (En,Fr,Es) (Rev 2)/Archivos nsmbwii/DATA/files"]:
			var a := ProjectSettings.globalize_path(c)
			if FileAccess.file_exists(a.path_join("Layout/gameScene/gameScene.arc")):
				return a
	return d


static func available() -> bool:
	var r := root()
	return r != "" and FileAccess.file_exists(r.path_join("Layout/gameScene/gameScene.arc"))


static func _u32(d: PackedByteArray, o: int) -> int:
	return (d[o] << 24) | (d[o + 1] << 16) | (d[o + 2] << 8) | d[o + 3]


static func _u16(d: PackedByteArray, o: int) -> int:
	return (d[o] << 8) | d[o + 1]


## Archivos de un .arc (U8): nombre -> bytes.
static func arc(rel: String) -> Dictionary:
	if _arcs.has(rel):
		return _arcs[rel]
	var out := {}
	var d := FileAccess.get_file_as_bytes(root().path_join(rel))
	if d.size() > 32 and _u32(d, 0) == 0x55AA382D:
		var r := _u32(d, 4)
		var n := _u32(d, r + 8)
		var st := r + n * 12
		for i in range(1, n):
			var o := r + i * 12
			if d[o] != 0:
				continue
			var no := (d[o + 1] << 16) | (d[o + 2] << 8) | d[o + 3]
			var e := st + no
			while d[e] != 0:
				e += 1
			out[d.slice(st + no, e).get_string_from_ascii()] = d.slice(_u32(d, o + 4), _u32(d, o + 4) + _u32(d, o + 8))
	_arcs[rel] = out
	return out


## Textura de un .tpl dentro de un .arc (primera imagen).
static func texture(arc_rel: String, tpl: String) -> Texture2D:
	var key := arc_rel + ":" + tpl
	if _tex.has(key):
		return _tex[key]
	var files := arc(arc_rel)
	var t: Texture2D = null
	if files.has(tpl):
		var d: PackedByteArray = files[tpl]
		var to := _u32(d, 8)
		var io := _u32(d, to)
		var h := _u16(d, io)
		var w := _u16(d, io + 2)
		t = ImageTexture.create_from_image(decode(d, _u32(d, io + 8), w, h, _u32(d, io + 4)))
	_tex[key] = t
	return t


static func _c565(v: int) -> Color:
	return Color8((v >> 11 & 31) * 255 / 31, (v >> 5 & 63) * 255 / 63, (v & 31) * 255 / 31)


static func decode(d: PackedByteArray, off: int, w: int, h: int, fmt: int) -> Image:
	var bw: int = {0: 8, 1: 8, 2: 8, 3: 4, 4: 4, 5: 4, 6: 4, 14: 8}[fmt]
	var bh: int = {0: 8, 1: 4, 2: 4, 3: 4, 4: 4, 5: 4, 6: 4, 14: 8}[fmt]
	var bpp: int = {0: 4, 1: 8, 2: 8, 3: 16, 4: 16, 5: 16, 6: 32, 14: 4}[fmt]
	var img := Image.create_empty(w, h, false, Image.FORMAT_RGBA8)
	var p := off
	for by in range(0, h, bh):
		for bx in range(0, w, bw):
			if fmt == 6:
				for i in 16:
					var x := bx + i % 4
					var y := by + i / 4
					if x < w and y < h:
						img.set_pixel(x, y, Color8(d[p + 2 * i + 1], d[p + 32 + 2 * i], d[p + 33 + 2 * i], d[p + 2 * i]))
				p += 64
				continue
			if fmt == 14:
				for sb in 4:
					var c0 := (d[p] << 8) | d[p + 1]
					var c1 := (d[p + 2] << 8) | d[p + 3]
					var bits := _u32(d, p + 4)
					p += 8
					var a := _c565(c0)
					var b := _c565(c1)
					var pal := [a, b, a.lerp(b, 1.0 / 3.0), a.lerp(b, 2.0 / 3.0)] if c0 > c1 \
						else [a, b, a.lerp(b, 0.5), Color(0, 0, 0, 0)]
					for i in 16:
						var x := bx + (sb % 2) * 4 + i % 4
						var y := by + (sb / 2) * 4 + i / 4
						if x < w and y < h:
							img.set_pixel(x, y, pal[(bits >> (30 - 2 * i)) & 3])
				continue
			for yy in bh:
				for xx in bw:
					var x := bx + xx
					var y := by + yy
					var k := yy * bw + xx
					var c := Color(0, 0, 0, 0)
					match fmt:
						0:
							var v := (d[p + k / 2] >> (4 if k % 2 == 0 else 0)) & 15
							c = Color8(v * 17, v * 17, v * 17, v * 17)
						1:
							c = Color8(d[p + k], d[p + k], d[p + k], d[p + k])
						2:
							var v := d[p + k]
							c = Color8((v & 15) * 17, (v & 15) * 17, (v & 15) * 17, (v >> 4) * 17)
						3:
							c = Color8(d[p + 2 * k + 1], d[p + 2 * k + 1], d[p + 2 * k + 1], d[p + 2 * k])
						4:
							c = _c565((d[p + 2 * k] << 8) | d[p + 2 * k + 1])
						5:
							var v := (d[p + 2 * k] << 8) | d[p + 2 * k + 1]
							if v & 0x8000:
								c = Color8((v >> 10 & 31) * 255 / 31, (v >> 5 & 31) * 255 / 31, (v & 31) * 255 / 31)
							else:
								c = Color8((v >> 8 & 15) * 17, (v >> 4 & 15) * 17, (v & 15) * 17, (v >> 12 & 7) * 255 / 7)
					if x < w and y < h:
						img.set_pixel(x, y, c)
			p += bw * bh * bpp / 8
	return img


## Glifo de la fuente de números/letras del HUD (mj2d01_marioFont_64_IA4.brfnt).
static func glyph(ch: String) -> Texture2D:
	if _font.has(ch):
		return _font[ch]
	if not _font.has("_d"):
		_font["_d"] = FileAccess.get_file_as_bytes(root().path_join("US/EngUS/Font/mj2d01_marioFont_64_IA4.brfnt"))
	var d: PackedByteArray = _font["_d"]
	var t: Texture2D = null
	var i := _find(d, "TGLP")
	if i >= 0:
		var cw := d[i + 8]
		var chh := d[i + 9]
		var sheet_size := _u32(d, i + 12)
		var fmt := _u16(d, i + 18)
		var cols := _u16(d, i + 20)
		var rows := _u16(d, i + 22)
		var sw := _u16(d, i + 24)
		var sh := _u16(d, i + 26)
		var off := _u32(d, i + 28)
		var g := _cmap(d, ch.unicode_at(0))
		if g >= 0:
			var per := cols * rows
			var s := g / per
			var k := g % per
			var key := "_sheet%d" % s
			if not _font.has(key):
				_font[key] = decode(d, off + s * sheet_size, sw, sh, fmt)
			var img: Image = _font[key]
			t = ImageTexture.create_from_image(img.get_region(Rect2i((k % cols) * (cw + 1), (k / cols) * (chh + 1), cw, chh)))
	_font[ch] = t
	return t


## Textura de un .breft (efectos del Wii, p. ej. Effect/effect_wnmario_map.breft): cabecera de
## 0x20 bytes (ancho y alto en +4, formato GX en +12) y luego los datos.
static func breft_tex(rel: String, tex_name: String) -> Texture2D:
	var key := rel + "#" + tex_name
	if _tex.has(key):
		return _tex[key]
	var d := FileAccess.get_file_as_bytes(root().path_join(rel))
	var t: Texture2D = null
	if d.size() > 0x40:
		var base := 0x18
		var tb := base + _u32(d, base)
		var cnt := _u16(d, tb + 4)
		var p := tb + 8
		for i in cnt:
			var nl := _u16(d, p)
			var nm := d.slice(p + 2, p + 2 + nl).get_string_from_ascii()
			p += 2 + nl
			var off := _u32(d, p)
			p += 8
			if nm == tex_name:
				var hd := tb + off
				t = ImageTexture.create_from_image(decode(d, hd + 0x20, _u16(d, hd + 4), _u16(d, hd + 6), d[hd + 12]))
				break
	_tex[key] = t
	return t


## Glifo de cualquier fuente BRFNT (ruta relativa a la carpeta del Wii): {tex, left, adv, w, h}.
static var _fonts := {}
static func font_glyph(rel: String, code: int) -> Dictionary:
	if not _fonts.has(rel):
		var fd := FileAccess.get_file_as_bytes(root().path_join(rel))
		var f := {"d": fd, "cm": {}, "w": {}, "sheets": {}, "g": {}}
		var j := 0
		while fd.size() > 0:
			j = _find_from(fd, "CMAP", j)
			if j < 0:
				break
			var a := _u16(fd, j + 8)
			var b := _u16(fd, j + 10)
			var meth := _u16(fd, j + 12)
			if meth == 0:
				for c in range(a, b + 1):
					f.cm[c] = _u16(fd, j + 20) + c - a
			elif meth == 1:
				for c in range(a, b + 1):
					var g := _u16(fd, j + 20 + 2 * (c - a))
					if g != 0xFFFF:
						f.cm[c] = g
			elif meth == 2:
				for k in _u16(fd, j + 20):
					f.cm[_u16(fd, j + 22 + 4 * k)] = _u16(fd, j + 24 + 4 * k)
			j += 4
		j = 0
		while fd.size() > 0:
			j = _find_from(fd, "CWDH", j)
			if j < 0:
				break
			var a2 := _u16(fd, j + 8)
			var b2 := _u16(fd, j + 10)
			for g in range(a2, b2 + 1):
				var e := j + 16 + 3 * (g - a2)
				var l: int = fd[e]
				f.w[g] = [l - 256 if l > 127 else l, fd[e + 1], fd[e + 2]]
			j += 4
		_fonts[rel] = f
	var F: Dictionary = _fonts[rel]
	if F.g.has(code):
		return F.g[code]
	var d: PackedByteArray = F.d
	var out := {}
	var i := _find(d, "TGLP")
	var g := int(F.cm.get(code, -1))
	if i >= 0 and g >= 0:
		var cw := d[i + 8]
		var chh := d[i + 9]
		var sheet_size := _u32(d, i + 12)
		var fmt := _u16(d, i + 18)
		var cols := _u16(d, i + 20)
		var rows := _u16(d, i + 22)
		var sw := _u16(d, i + 24)
		var sh := _u16(d, i + 26)
		var off := _u32(d, i + 28)
		var per := cols * rows
		var s := g / per
		var k := g % per
		if not F.sheets.has(s):
			F.sheets[s] = decode(d, off + s * sheet_size, sw, sh, fmt)
		var img: Image = F.sheets[s]
		var wd: Array = F.w.get(g, [0, cw, cw])
		out = {"img": img.get_region(Rect2i((k % cols) * (cw + 1), (k / cols) * (chh + 1), cw, chh)),
			"left": wd[0], "w": wd[1], "adv": wd[2], "h": chh}
	F.g[code] = out
	return out


static func _find(d: PackedByteArray, tag: String) -> int:
	var b := tag.to_ascii_buffer()
	for i in range(0, d.size() - 4):
		if d[i] == b[0] and d[i + 1] == b[1] and d[i + 2] == b[2] and d[i + 3] == b[3]:
			return i
	return -1


static func _cmap(d: PackedByteArray, code: int) -> int:
	if not _font.has("_cm"):
		var cm := {}
		var j := 0
		while true:
			j = _find_from(d, "CMAP", j)
			if j < 0:
				break
			var a := _u16(d, j + 8)
			var b := _u16(d, j + 10)
			var meth := _u16(d, j + 12)
			if meth == 0:
				for c in range(a, b + 1):
					cm[c] = _u16(d, j + 20) + c - a
			elif meth == 1:
				for c in range(a, b + 1):
					var g := _u16(d, j + 20 + 2 * (c - a))
					if g != 0xFFFF:
						cm[c] = g
			elif meth == 2:
				for k in _u16(d, j + 20):
					cm[_u16(d, j + 22 + 4 * k)] = _u16(d, j + 24 + 4 * k)
			j += 4
		_font["_cm"] = cm
	return _font["_cm"].get(code, -1)


static func _find_from(d: PackedByteArray, tag: String, from: int) -> int:
	var b := tag.to_ascii_buffer()
	for i in range(from, d.size() - 4):
		if d[i] == b[0] and d[i + 1] == b[1] and d[i + 2] == b[2] and d[i + 3] == b[3]:
			return i
	return -1
