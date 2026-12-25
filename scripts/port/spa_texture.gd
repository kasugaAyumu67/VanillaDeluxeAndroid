class_name SpaTexture
## Texturas de partículas del original (/particle/*.spa, bloques " TPS"), leídas de la ROM.
## Cabecera de cada bloque: magia, parámetro (formato bits 0-2, ancho 8<<bits 4-7, alto 8<<bits 8-11,
## color 0 transparente bit 16), tamaño de datos, posición y tamaño de la paleta, ..., tamaño total.
## Datos desde +32. Formatos usados: 1 A3I5, 2 4 colores, 3 16 colores, 4 256 colores, 6 A5I3.
static var _cache := {}


static func get_tex(path: String, index: int, tint := Color.WHITE) -> ImageTexture:
	var key := "%s#%d#%s" % [path, index, tint.to_html()]
	if _cache.has(key):
		return _cache[key]
	var d := RomStore.get_file(path)
	if d.size() < 64:   # caché vieja sin /particle/: sin efecto hasta volver a cargar la ROM
		return null
	var i := _find(d)
	var k := 0
	while i >= 0 and i + 32 <= d.size() and k < index:
		i += NdsRom.u32(d, i + 28)
		k += 1
	if i < 0 or i + 32 > d.size():
		return null
	var p := NdsRom.u32(d, i + 4)
	var fmt := p & 7
	var w := 8 << ((p >> 4) & 15)
	var h := 8 << ((p >> 8) & 15)
	var c0 := (p >> 16) & 1
	var po := NdsRom.u32(d, i + 12)
	var ps := NdsRom.u32(d, i + 16)
	var cols := []
	for j in range(0, ps, 2):
		var v := NdsRom.u16(d, i + po + j)
		cols.append(Color((v & 31) / 31.0, ((v >> 5) & 31) / 31.0, ((v >> 10) & 31) / 31.0))
	var img := Image.create(w, h, false, Image.FORMAT_RGBA8)
	var t := i + 32
	for y in h:
		for x in w:
			var n := y * w + x
			var ci := 0
			var a := 1.0
			match fmt:
				1:
					var v := d[t + n]
					ci = v & 31
					a = (v >> 5) / 7.0
				6:
					var v := d[t + n]
					ci = v & 7
					a = (v >> 3) / 31.0
				2:
					ci = (d[t + n / 4] >> (2 * (n & 3))) & 3
					a = 0.0 if c0 and ci == 0 else 1.0
				3:
					ci = (d[t + n / 2] >> (4 * (n & 1))) & 15
					a = 0.0 if c0 and ci == 0 else 1.0
				4:
					ci = d[t + n]
					a = 0.0 if c0 and ci == 0 else 1.0
			var c: Color = cols[ci] if ci < cols.size() else Color.BLACK
			img.set_pixel(x, y, Color(c.r * tint.r, c.g * tint.g, c.b * tint.b, minf(1.0, a * tint.a)))
	var tex := ImageTexture.create_from_image(img)
	_cache[key] = tex
	return tex


## Cuarto de círculo reflejado en las 4 esquinas (como lo pinta el emisor del original).
static func get_quad(path: String, index: int) -> ImageTexture:
	var key := "%s#%d#quad" % [path, index]
	if _cache.has(key):
		return _cache[key]
	var t := get_tex(path, index)
	if t == null:
		return null
	var q := t.get_image()
	var w := q.get_width()
	var h := q.get_height()
	var img := Image.create(w * 2, h * 2, false, Image.FORMAT_RGBA8)
	for y in h:
		for x in w:
			var c := q.get_pixel(x, y)
			img.set_pixel(x, y, c)
			img.set_pixel(2 * w - 1 - x, y, c)
			img.set_pixel(x, 2 * h - 1 - y, c)
			img.set_pixel(2 * w - 1 - x, 2 * h - 1 - y, c)
	var tex := ImageTexture.create_from_image(img)
	_cache[key] = tex
	return tex


static func _find(d: PackedByteArray) -> int:
	for i in range(NdsRom.u32(d, 16) & ~3, d.size() - 4, 4):
		if d[i] == 0x20 and d[i + 1] == 0x54 and d[i + 2] == 0x50 and d[i + 3] == 0x53:
			return i
	return -1
