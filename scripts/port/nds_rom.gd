class_name NdsRom
extends RefCounted
## Lector mínimo de ROM de Nintendo DS: cabecera, FNT (nombres) y FAT (posiciones).
## No guarda nada del ROM por sí mismo; solo devuelve los archivos que se le pidan.

var data: PackedByteArray
var game_code := ""
var _paths := {}  # "/course/A01_1.bin" -> id de archivo
var _fat_offset := 0
var _ids := {}


static func u16(b: PackedByteArray, o: int) -> int:
	return b[o] | (b[o + 1] << 8)


static func u32(b: PackedByteArray, o: int) -> int:
	return b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (b[o + 3] << 24)


func open(bytes: PackedByteArray) -> String:
	data = bytes
	if data.size() < 0x200:
		return "El archivo es demasiado pequeño para ser un ROM de DS."
	game_code = data.slice(0x0C, 0x10).get_string_from_ascii()
	var fnt := u32(data, 0x40)
	_fat_offset = u32(data, 0x48)
	if fnt <= 0 or fnt >= data.size() or _fat_offset <= 0 or _fat_offset >= data.size():
		return "La cabecera del ROM no es válida."
	_walk_dir(fnt, 0xF000, "")
	return ""


func _walk_dir(fnt: int, dir_id: int, prefix: String) -> void:
	var entry := fnt + (dir_id & 0xFFF) * 8
	var pos := fnt + u32(data, entry)
	var file_id := u16(data, entry + 4)
	while pos < data.size():
		var len_byte := data[pos]
		pos += 1
		if len_byte == 0:
			return
		var name_len := len_byte & 0x7F
		var name := data.slice(pos, pos + name_len).get_string_from_ascii()
		pos += name_len
		if len_byte & 0x80:
			var sub := u16(data, pos)
			pos += 2
			_walk_dir(fnt, sub, prefix + "/" + name)
		else:
			_paths[prefix + "/" + name] = file_id
			file_id += 1


func has_file(path: String) -> bool:
	return _paths.has(path)


func get_file(path: String) -> PackedByteArray:
	if not _paths.has(path):
		return PackedByteArray()
	var id: int = _paths[path]
	var start := u32(data, _fat_offset + id * 8)
	var end := u32(data, _fat_offset + id * 8 + 4)
	return data.slice(start, end)


## Descompresión LZ77 (tipo 0x10) usada por los gráficos de NSMB DS.
static func lz77(src: PackedByteArray) -> PackedByteArray:
	if src.size() > 8 and src.slice(0, 4).get_string_from_ascii() == "LZ77":
		src = src.slice(4)
	if src.size() < 4 or src[0] != 0x10:
		return src
	var size := src[1] | (src[2] << 8) | (src[3] << 16)
	var out := PackedByteArray()
	out.resize(size)
	var o := 0
	var i := 4
	while o < size:
		if i >= src.size():
			return src
		var flags := src[i]
		i += 1
		for b in 8:
			if o >= size:
				break
			if flags & (0x80 >> b):
				if i + 1 >= src.size():
					return src
				var x := (src[i] << 8) | src[i + 1]
				i += 2
				var n := (x >> 12) + 3
				var disp := (x & 0xFFF) + 1
				if disp > o:
					return src  # no era un archivo comprimido (coincidencia en el primer byte)
				for _k in n:
					if o >= size:
						break
					out[o] = out[o - disp]
					o += 1
			else:
				if i >= src.size():
					return src
				out[o] = src[i]
				i += 1
				o += 1
	return out


## Overlay del ARM9 (descomprimido si viene con BLZ, como en NSMB).
func get_overlay(id: int) -> PackedByteArray:
	var ovt := u32(data, 0x50)
	var n := u32(data, 0x54) / 32
	for i in n:
		var e := ovt + i * 32
		if u32(data, e) != id:
			continue
		var fid := u32(data, e + 24)
		var flag := u32(data, e + 28)
		var start := u32(data, _fat_offset + fid * 8)
		var end := u32(data, _fat_offset + fid * 8 + 4)
		var d := data.slice(start, end)
		return blz(d) if flag & 0x01000000 else d
	return PackedByteArray()


## Fuente de los textos (NFTR, guardada con LZ77 dentro del ARM9). El ARM9 viene con BLZ hasta el
## final que marcan sus parámetros de módulo (justo antes de la firma 0x2106C0DE).
func get_font() -> PackedByteArray:
	var a9 := data.slice(u32(data, 0x20), u32(data, 0x20) + u32(data, 0x2C))
	var ram := u32(data, 0x28)
	var k := -1
	for i in range(0, mini(a9.size(), 0x8000) - 4, 4):
		if u32(a9, i) == 0x2106C0DE:
			k = i
			break
	if k < 0:
		return PackedByteArray()
	var end := u32(a9, k - 0x1C + 16) - ram
	if end <= 0 or end > a9.size():
		return PackedByteArray()
	var d := blz(a9.slice(0, end))
	for i in range(0, d.size() - 13, 4):
		if d[i] == 0x4C and d[i + 1] == 0x5A and d[i + 2] == 0x37 and d[i + 3] == 0x37 \
				and d[i + 9] == 0x52 and d[i + 10] == 0x54 and d[i + 11] == 0x46 and d[i + 12] == 0x4E:
			return lz77(d.slice(i + 4, i + 4 + 0x8000))
	return PackedByteArray()


## Descompresión "backward LZ" de los binarios de DS (overlays/ARM9).
static func blz(d: PackedByteArray) -> PackedByteArray:
	if d.size() < 8:
		return d
	var hdr := u32(d, d.size() - 8)
	var add := u32(d, d.size() - 4)
	var enc_len := hdr & 0xFFFFFF
	var hdr_len := hdr >> 24
	var o := d.duplicate()
	o.resize(d.size() + add)
	var src := d.size() - hdr_len
	var dst := o.size()
	var stop := d.size() - enc_len
	while src > stop:
		src -= 1
		var flags := d[src]
		for _b in 8:
			if src <= stop:
				break
			if flags & 0x80:
				var b1 := d[src - 1]
				var b2 := d[src - 2]
				src -= 2
				var ln := (b1 >> 4) + 3
				var disp := (((b1 & 15) << 8) | b2) + 3
				for _k in ln:
					dst -= 1
					o[dst] = o[dst + disp]
			else:
				src -= 1
				dst -= 1
				o[dst] = d[src]
			flags = (flags << 1) & 0xFF
	return o


## Nombre de un archivo a partir de su id (para las tablas del juego, que guardan id − 131).
func path_of(file_id: int) -> String:
	if _ids.is_empty():
		for p in _paths:
			_ids[_paths[p]] = p
	return _ids.get(file_id, "")


func list_dir(prefix: String) -> PackedStringArray:
	var r := PackedStringArray()
	for p in _paths:
		if p.begins_with(prefix):
			r.append(p)
	return r
