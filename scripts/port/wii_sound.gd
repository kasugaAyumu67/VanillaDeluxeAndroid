class_name PortWiiSound
## Efectos de sonido "modernizados" con New Super Mario Bros. Wii, leídos de la copia del jugador
## (Sound/wii_mj2d_sound.brsar). Las secuencias RSEQ del Wii usan casi los mismos comandos que las
## SSEQ de DS: se traducen (orden de bytes y unos pocos códigos) y las toca el mismo motor de
## PortSound, con un banco sintético hecho a partir del RBNK/RWAR del Wii.
## Opcional: variable de entorno WII_SFX=1 o archivo user://wii_sfx.txt con "1"; F6 lo alterna.

## Efecto de DS -> efecto del Wii (mismo nombre si no aparece aquí).
## Tamaños del Wii: sin sufijo = grande, _S = pequeño, _SS = mini (como CHANGE_MAME/SPLASH_MAME).
const MAP := {"SE_PLY_JUMP": "SE_PLY_JUMP_S", "SE_PLY_JUMP_2": "SE_PLY_JUMP", "SE_PLY_JUMP_3": "SE_PLY_JUMP_SS",
	"SE_PLY_LAND_WATER": "SE_PLY_SPLASH", "SE_PLY_LAND_WATER_M": "SE_PLY_SPLASH_MAME", "SE_VOC_MA_THROW_1": "SE_VOC_MA_JUMP_2ND",
	"SE_VOC_MA_JUMP_03": "SE_VOC_MA_JUMP_3RD", "SE_VOC_MA_WIN": "SE_VOC_MA_CLEAR_NORMAL"}
## Efectos que se cambian (los que suenan en el 1-1 y existen en el Wii).
const USE := ["SE_PLY_JUMP", "SE_PLY_JUMP_2", "SE_VOC_MA_THROW_1", "SE_VOC_MA_JUMP_03", "SE_OBJ_GET_COIN",
	"SE_EMY_KURIBO_FUMU", "SE_EMY_KAME_FUMU", "SE_EMY_KAME_KERU", "SE_EMY_KAME_HIT_1", "SE_PLY_HIT_BLOCK",
	"SE_OBJ_BLOCK_BREAK", "SE_OBJ_ITEM_APPEAR", "SE_PLY_CHANGE_BIG", "SE_PLY_CHANGE_SMALL",
	"SE_PLY_THROW_FIRE", "SE_OBJ_FIREBALL_DISAPP", "SE_SYS_ONE_UP", "SE_OBJ_GET_DRAGON_COIN",
	"SE_PLY_DOKAN_IN_OUT", "SE_SYS_STOCK_ITEM", "SE_SYS_STOCK_ITEM_USE",
	"SE_PLY_JUMP_3", "SE_PLY_QUAT", "SE_PLY_SLIP", "SE_PLY_ROLLING", "SE_PLY_HIP_ATTACK", "SE_PLY_HIP_ATTACK_M",
	"SE_PLY_FOOTNOTE_F", "SE_PLY_LAND_WATER", "SE_PLY_LAND_WATER_M", "SE_PLY_CHANGE_MAME"]

## Por defecto activados si el jugador tiene sus archivos del Wii (WII_SFX=0 o user://wii_sfx.txt
## con "0" los desactiva; F6 cambia en juego).
static var enabled := _default_enabled()


static func _default_enabled() -> bool:
	var e := OS.get_environment("WII_SFX")
	if e != "":
		return e != "0"
	if FileAccess.file_exists("user://wii_sfx.txt"):
		return FileAccess.get_file_as_string("user://wii_sfx.txt").strip_edges() != "0"
	# Activados por defecto si están los archivos del Wii (el usuario quiere los sonidos actualizados);
	# F6 o WII_SFX=0 vuelven a los de la DS.
	return PortWiiAssets.available()
static var _d := PackedByteArray()
static var _ok := -1
static var _names := []
static var _snd_index := {}
static var _info := 0
static var _tables := []
## Las muestras del Wii suenan ~10 dB más bajas que las de la DS con los mismos volúmenes
## (medido en la mezcla: salto, moneda, bloque).
const GAIN := 3
static var _seq_cache := {}    # nombre -> {bytes, start, bank, vol} o {} si no se puede
static var _bank_cache := {}
static var _wars := {}
static var _wave_cache := {}


static func _u32(o: int) -> int:
	return (_d[o] << 24) | (_d[o + 1] << 16) | (_d[o + 2] << 8) | _d[o + 3]


static func _u16(o: int) -> int:
	return (_d[o] << 8) | _d[o + 1]


static func _ref(o: int) -> int:
	return _u32(o + 4)


static func available() -> bool:
	if _ok >= 0:
		return _ok == 1
	_ok = 0
	var path := PortWiiAssets.root().path_join("Sound/wii_mj2d_sound.brsar")
	if PortWiiAssets.root() == "" or not FileAccess.file_exists(path):
		return false
	_d = FileAccess.get_file_as_bytes(path)
	if _d.size() < 64 or _d.slice(0, 4).get_string_from_ascii() != "RSAR":
		return false
	var symb := _u32(16)
	_info = _u32(24) + 8
	var b := symb + 8
	var st := b + _u32(b)
	for i in _u32(st):
		var o := b + _u32(st + 4 + i * 4)
		var e := o
		while _d[e] != 0:
			e += 1
		_names.append(_d.slice(o, e).get_string_from_ascii())
	for t in 5:
		_tables.append(_ref(_info + t * 8))
	var snd: int = _tables[0]
	for i in _u32(_info + snd):
		var so := _info + _ref(_info + snd + 4 + i * 8)
		_snd_index[_names[_u32(so)]] = so
	_ok = 1
	return true


## Sustitución puntual (catálogo: sonido que solo existe en el Wii, tocado con la prioridad/reproductor
## de un efecto de DS "portador"). La pone PortSound.wii_se() solo durante esa llamada.
static var override := {}


static func wants(ds_name: String) -> bool:
	if override.has(ds_name) and available() and _snd_index.has(override[ds_name]):
		return true
	return enabled and USE.has(ds_name) and available() and _snd_index.has(MAP.get(ds_name, ds_name))


## Bytes de un archivo del BRSAR: [datos, ondas] (primer grupo que lo contiene).
static func _file(fid: int) -> Array:
	var fo := _info + _ref(_info + _tables[3] + 4 + fid * 8)
	var pt := _ref(fo + 20)
	if _u32(_info + pt) == 0:
		return []
	var p := _info + _ref(_info + pt + 4)
	var gid := _u32(p)
	var item := _u32(p + 4)
	var go := _info + _ref(_info + _tables[4] + 4 + gid * 8)
	var it := _ref(go + 32)
	var ip := _info + _ref(_info + it + 4 + item * 8)
	var off := _u32(go + 16) + _u32(ip + 4)
	var woff := _u32(go + 24) + _u32(ip + 12)
	return [_d.slice(off, off + _u32(ip + 8)), _d.slice(woff, woff + _u32(ip + 16))]


## Secuencia traducida a SSEQ (little-endian) para el motor de DS.
static func seq(ds_name: String) -> Dictionary:
	var name: String = override.get(ds_name, MAP.get(ds_name, ds_name))
	if _seq_cache.has(name):
		return _seq_cache[name]
	var res := {}
	var so: int = _snd_index[name]
	if _d[so + 22] == 1:  # secuencia
		var det := _info + _ref(so + 24)
		var f := _file(_u32(so + 4))
		if not f.is_empty():
			var rs: PackedByteArray = f[0]
			var data := ((rs[16] << 24) | (rs[17] << 16) | (rs[18] << 8) | rs[19]) + 12
			var bytes := _convert(rs.slice(data))
			if not bytes.is_empty():
				res = {"bytes": bytes, "start": _u32(det), "bank": _u32(det + 4), "vol": _d[so + 20]}
	_seq_cache[name] = res
	return res


static func _convert(s: PackedByteArray) -> PackedByteArray:
	var o := s.duplicate()
	var i := 0
	var n := s.size() - 6
	while i < n:
		var c := s[i]
		if c == 0xA0 or c == 0xA1:
			# Prefijo aleatorio (s16 mín., s16 máx.) o variable (u8): sustituye el último argumento.
			var c2 := s[i + 1]
			var j := i + 2
			if c2 < 0x80:
				j += 1  # velocidad de la nota
			elif c2 >= 0xB0 and c2 <= 0xB5 or c2 >= 0xD7 and c2 <= 0xDF:
				o[i + 1] = 0xD6
			if c == 0xA0:
				o[j] = s[j + 1]
				o[j + 1] = s[j]
				o[j + 2] = s[j + 3]
				o[j + 3] = s[j + 2]
				i = j + 4
			else:
				i = j + 1
			continue
		if c == 0xA2:
			i += 1
			continue
		if c < 0x80:  # nota: tecla, velocidad, duración variable
			i += 3
			while i - 1 < s.size() and s[i - 1] & 0x80:
				i += 1
			continue
		match c:
			0x80, 0x81:
				i += 2
				while i - 1 < s.size() and s[i - 1] & 0x80:
					i += 1
			0x88:
				o[i] = 0x93
				_swap24(s, o, i + 2)
				i += 5
			0x89, 0x8A:
				o[i] = 0x94 if c == 0x89 else 0x95
				_swap24(s, o, i + 1)
				i += 4
			0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF:
				o[i] = 0xD6  # sin equivalente en DS: comando inofensivo con 1 byte de argumento
				i += 2
			0xE0, 0xE1, 0xE3, 0xFE:
				o[i + 1] = s[i + 2]
				o[i + 2] = s[i + 1]
				i += 3
			0xF0:
				# Operaciones con variables (F0 op var s16): se neutralizan (D6 00 + E0 00 00).
				o[i] = 0xD6
				o[i + 1] = 0
				o[i + 2] = 0xE0
				o[i + 3] = 0
				o[i + 4] = 0
				i += 5
			0xFC, 0xFD, 0xFF:
				i += 1
			_:
				i += 2 if (c >= 0xC0 and c <= 0xD6) else 1
	return o


static func _swap24(s: PackedByteArray, o: PackedByteArray, p: int) -> void:
	o[p] = s[p + 2]
	o[p + 1] = s[p + 1]
	o[p + 2] = s[p]


## Banco sintético con el formato de PortSound: {"instr": {n: {...}}, "wars": []}.
static func bank(bid: int) -> Dictionary:
	if _bank_cache.has(bid):
		return _bank_cache[bid]
	var bo := _info + _ref(_info + _tables[1] + 4 + bid * 8)
	var f := _file(_u32(bo + 4))
	var res := {"instr": {}, "wars": []}
	if not f.is_empty():
		var bk: PackedByteArray = f[0]
		var war: PackedByteArray = f[1]
		_wars[bid] = war
		var data := _be32(bk, 16) + 8
		for k in _be32(bk, data):
			var typ := bk[data + 4 + k * 8 + 1]
			var off := _be32(bk, data + 4 + k * 8 + 4)
			var ins := _inst(bk, war, data, typ, off)
			if not ins.is_empty():
				res.instr[k] = ins
	_bank_cache[bid] = res
	return res


static func _be32(b: PackedByteArray, o: int) -> int:
	return (b[o] << 24) | (b[o + 1] << 16) | (b[o + 2] << 8) | b[o + 3]


static func _region(bk: PackedByteArray, war: PackedByteArray, base: int, off: int) -> Dictionary:
	var o := base + off
	var wi := _be32(bk, o)
	# La onda se decodifica al usarse por primera vez (lazy_wave).
	return {"type": 1, "note": bk[o + 13], "a": bk[o + 4], "d": bk[o + 5], "s": bk[o + 6], "r": bk[o + 7],
		"pan": bk[o + 15], "wave": {}, "wii": [war, wi]}


static func lazy_wave(ref: Array) -> Dictionary:
	var key := "%d:%d" % [ref[0].size(), ref[1]]
	if not _wave_cache.has(key):
		_wave_cache[key] = wave(ref[0], ref[1])
	return _wave_cache[key]


static func _inst(bk: PackedByteArray, war: PackedByteArray, base: int, typ: int, off: int) -> Dictionary:
	match typ:
		1:
			return {"kind": "single", "r": _region(bk, war, base, off)}
		2:
			var n := bk[base + off]
			var p := (base + off + 1 + n + 3) & ~3
			var parts := []
			for j in n:
				var sub := _sub(bk, war, base, p + j * 8)
				if not sub.is_empty():
					parts.append([bk[base + off + 1 + j], sub])
			return {"kind": "split", "parts": parts}
		3:
			var lo := bk[base + off]
			var hi := bk[base + off + 1]
			var regs := {}
			for j in hi - lo + 1:
				var sub := _sub(bk, war, base, base + off + 4 + j * 8)
				if not sub.is_empty():
					regs[lo + j] = sub
			return {"kind": "drum", "regs": regs}
	return {}


static func _sub(bk: PackedByteArray, war: PackedByteArray, base: int, p: int) -> Dictionary:
	if bk[p + 1] != 1:
		return {}
	return _region(bk, war, base, _be32(bk, p + 4))


## Onda de un RWAR (PCM8, PCM16 o DSP-ADPCM) como AudioStreamWAV.
static func wave(war: PackedByteArray, wi: int) -> Dictionary:
	if war.size() < 32:
		return {}
	var tabl := _be32(war, 16)
	var dsec := _be32(war, 24)
	if wi < 0 or wi >= _be32(war, tabl + 8):
		return {}
	var off := _be32(war, tabl + 12 + wi * 12 + 4)
	var v := -1
	for b in [dsec + 8, dsec, 0]:
		if war.slice(b + off, b + off + 4).get_string_from_ascii() == "RWAV":
			v = b + off
			break
	if v < 0:
		return {}
	var info := v + _be32(war, v + 16) + 8
	var fmt := war[info]
	var loop := war[info + 1]
	var rate := (war[info + 4] << 8) | war[info + 5]
	var ls := _be32(war, info + 8)
	var le := _be32(war, info + 12)
	var ci := info + _be32(war, info + 16)
	var cinfo := info + _be32(war, ci)
	var cdo := _be32(war, cinfo)
	var aio := _be32(war, cinfo + 4)
	var raw := v + _be32(war, v + 24) + 8 + cdo
	if fmt == 2:  # en DSP-ADPCM los bucles van en nibbles (16 por trama de 14 muestras)
		ls = (ls / 16) * 14 + maxi(0, ls % 16 - 2)
		le = (le / 16) * 14 + maxi(0, le % 16 - 2)
	var n := le + 1
	var pcm := PackedByteArray()
	pcm.resize(n * 2)
	match fmt:
		0:
			for k in n:
				var x := war[raw + k]
				pcm.encode_s16(k * 2, clampi(((x - 256 if x >= 128 else x) << 8) * GAIN, -32768, 32767))
		1:
			for k in n:
				var x := (war[raw + 2 * k] << 8) | war[raw + 2 * k + 1]
				pcm.encode_s16(k * 2, clampi((x - 65536 if x >= 32768 else x) * GAIN, -32768, 32767))
		_:
			var coef := []
			for k in 16:
				var x := (war[info + aio + 2 * k] << 8) | war[info + aio + 2 * k + 1]
				coef.append(x - 65536 if x >= 32768 else x)
			var h1 := 0
			var h2 := 0
			for k in n:
				var fr := k / 14
				var ps := war[raw + fr * 8]
				var c1: int = coef[(ps >> 4) * 2]
				var c2: int = coef[(ps >> 4) * 2 + 1]
				var j := k % 14
				var bt := war[raw + fr * 8 + 1 + j / 2]
				var nib := (bt >> 4) if j % 2 == 0 else bt & 15
				if nib >= 8:
					nib -= 16
				var smp := (((nib * (1 << (ps & 15))) << 11) + c1 * h1 + c2 * h2 + 1024) >> 11
				smp = clampi(smp, -32768, 32767)
				h2 = h1
				h1 = smp
				pcm.encode_s16(k * 2, clampi(smp * GAIN, -32768, 32767))
	var st := AudioStreamWAV.new()
	st.format = AudioStreamWAV.FORMAT_16_BITS
	st.mix_rate = rate
	st.data = pcm
	if loop and n > ls + 1:
		st.loop_mode = AudioStreamWAV.LOOP_FORWARD
		st.loop_begin = ls
		st.loop_end = n
	return {"stream": st, "rate": float(rate)}
