class_name NitroModel
extends RefCounted
## Lector de modelos 3D de Nintendo DS (NSBMD: MDL0 + TEX0) leídos del ROM del jugador.
## Crea un Skeleton3D con huesos y una malla con texturas lista para animar con NitroAnim.

var bones := []        # [{name, parent, rest: Transform3D}]
var surfaces := []     # [{verts, normals, uvs, colors, bones, image}]
var up_scale := 1.0
var _d: PackedByteArray


static func fx(v: int) -> float:
	return v / 4096.0


static func s16(d: PackedByteArray, o: int) -> int:
	var v := d[o] | (d[o + 1] << 8)
	return v - 0x10000 if v & 0x8000 else v


static func s32(d: PackedByteArray, o: int) -> int:
	var v := NdsRom.u32(d, o)
	return v - 0x100000000 if v & 0x80000000 else v


static func sx(v: int, bits: int) -> int:
	v &= (1 << bits) - 1
	return v - (1 << bits) if v & (1 << (bits - 1)) else v


## Lista de nombres de Nitro: devuelve [[nombre, offset_de_datos]].
static func namelist(d: PackedByteArray, o: int) -> Array:
	var count := d[o + 1]
	var p := o + 4 + 8 + 4 * count
	var esize := NdsRom.u16(d, p)
	var dsize := NdsRom.u16(d, p + 2)
	var names_off := p + dsize
	var out := []
	for i in count:
		var nm := d.slice(names_off + 16 * i, names_off + 16 * i + 16).get_string_from_ascii()
		out.append([nm, p + 4 + i * esize])
	return out


static func basis_from_rows(r: Array) -> Basis:
	return Basis(Vector3(r[0][0], r[1][0], r[2][0]), Vector3(r[0][1], r[1][1], r[2][1]), Vector3(r[0][2], r[1][2], r[2][2]))


## Matriz "pivote" comprimida (ya transpuesta a la convención correcta).
static func pivot_basis(sel: int, neg: int, a: float, b: float) -> Basis:
	var o := -1.0 if neg & 1 else 1.0
	var c := -b if neg & 2 else b
	var dd := -a if neg & 4 else a
	var rows := {
		0: [[o, 0, 0], [0, a, b], [0, c, dd]],
		1: [[0, o, 0], [a, 0, b], [c, 0, dd]],
		2: [[0, 0, o], [a, b, 0], [c, dd, 0]],
		3: [[0, a, b], [o, 0, 0], [0, c, dd]],
		4: [[a, 0, b], [0, o, 0], [c, 0, dd]],
		5: [[a, b, 0], [0, 0, o], [c, dd, 0]],
		6: [[0, a, b], [0, c, dd], [o, 0, 0]],
		7: [[a, 0, b], [c, 0, dd], [0, o, 0]],
		8: [[a, b, 0], [c, dd, 0], [0, 0, o]],
	}
	var r: Array = rows.get(sel, [[1, 0, 0], [0, 1, 0], [0, 0, 1]])
	return basis_from_rows(r).transposed()


## Sustituye nombres de textura/paleta de los materiales (se fija antes de parse()).
var name_override := {}
## Respetar las caras visibles del material (POLYGON_ATTR). Solo donde se ha comprobado (bandera).
var cull_faces := false
var cull_swap := OS.get_environment("CULLSWAP") != ""


func parse(d: PackedByteArray, model_index := 0) -> bool:
	_d = d
	if d.size() < 0x20 or d.slice(0, 4).get_string_from_ascii() != "BMD0":
		return false
	var secs := {}
	for i in NdsRom.u16(d, 14):
		var so := NdsRom.u32(d, 16 + 4 * i)
		secs[d.slice(so, so + 4).get_string_from_ascii()] = so
	var mdl: int = secs["MDL0"]
	var models := namelist(d, mdl + 8)
	var mo: int = mdl + NdsRom.u32(d, models[mini(model_index, models.size() - 1)][1])
	var sbc := mo + NdsRom.u32(d, mo + 4)
	var mat_off := mo + NdsRom.u32(d, mo + 8)
	var mesh_off := mo + NdsRom.u32(d, mo + 12)
	up_scale = fx(s32(d, mo + 28))

	# Huesos
	var locals := []
	for e in namelist(d, mo + 0x40):
		var oo: int = mo + 0x40 + NdsRom.u32(d, e[1])
		locals.append(_parse_object(oo))
		bones.append({"name": e[0], "parent": -1, "rest": locals[-1]})

	# Mallas
	var meshes := []
	for e in namelist(d, mesh_off):
		var oo: int = mesh_off + NdsRom.u32(d, e[1])
		var dl_off := oo + NdsRom.u32(d, oo + 8)
		meshes.append(d.slice(dl_off, dl_off + NdsRom.u32(d, oo + 12)))

	# Materiales -> textura/paleta
	var mats := []
	for e in namelist(d, mat_off + 4):
		var oo: int = mat_off + NdsRom.u32(d, e[1])
		# Matriz de textura del material (flag en +30: bit 0 usarla, 1 escala = 1, 2 sin giro, 3 sin traslación).
		var fl := NdsRom.u16(d, oo + 30)
		var q := oo + 44
		var tsc := Vector2.ONE
		var ttr := Vector2.ZERO
		if fl & 1:
			if not fl & 2:
				tsc = Vector2(fx(s32(d, q)), fx(s32(d, q + 4)))
				q += 8
			if not fl & 4:
				q += 4
			if not fl & 8:
				ttr = Vector2(fx(s32(d, q)), fx(s32(d, q + 4)))
		mats.append({"teximg": NdsRom.u32(d, oo + 20), "polyattr": NdsRom.u32(d, oo + 12), "tex": "", "pal": "", "tsc": tsc, "ttr": ttr})
	for e in namelist(d, mat_off + NdsRom.u16(d, mat_off)):
		var lo := mat_off + NdsRom.u16(d, e[1])
		for k in d[e[1] + 2]:
			mats[d[lo + k]].tex = e[0]
	for e in namelist(d, mat_off + NdsRom.u16(d, mat_off + 2)):
		var lo := mat_off + NdsRom.u16(d, e[1])
		for k in d[e[1] + 2]:
			mats[d[lo + k]].pal = e[0]
	for m in mats:  # variantes fijas de textura/paleta (p. ej. el color del anillo rojo, de su .nsbtp)
		if name_override.get(m.tex) is String:
			m.tex = name_override[m.tex]
		if name_override.get("pal:" + m.pal) is String:   # paleta con nombre distinto al de la textura
			m.pal = name_override["pal:" + m.pal]
		elif name_override.get(m.pal) is String:
			m.pal = name_override[m.pal]
	if OS.get_environment("NITRO_TEXDBG") != "":
		print("TEXDBG ", mats.map(func(m): return [m.tex, m.pal]))
	var tex := _parse_tex(secs.get("TEX0", -1))
	for k in name_override:  # "@paleta": desplazamiento en bytes (p. ej. la paleta de fuego de Mario)
		if String(k).begins_with("@") and tex.pals.has(String(k).substr(1)):
			tex.pals[String(k).substr(1)] += int(name_override[k])

	# Comandos de render: jerarquía de huesos, pila de matrices y llamadas de dibujo
	var stack_bone := {}
	# Ranuras de la pila guardadas con 0x09 (envolventes): su matriz es Σ peso·(mundo·inversa de bind),
	# que en reposo es la identidad; los vértices que usan esas ranuras ya están en espacio de modelo.
	var env_slots := {}
	var cur_env := false
	var cur_bone := 0
	var cur_scale := 1.0
	var down_scale := fx(s32(d, mo + 32))
	var mat := -1
	var draws := []
	var p := sbc
	while p < d.size():
		var op := d[p]
		p += 1
		if op == 0x01:
			break
		match op:
			0x00:
				pass
			0x0B:
				cur_scale *= up_scale
			0x2B:
				cur_scale *= down_scale
			0x02:
				p += 2
			0x03:
				cur_bone = stack_bone.get(d[p], 0)
				cur_env = env_slots.has(d[p])
				cur_scale = 1.0
				p += 1
			0x04, 0x24, 0x44:
				mat = d[p]
				p += 1
			0x05:
				draws.append([d[p], mat, cur_bone, cur_scale, cur_env])
				p += 1
			0x06, 0x26, 0x46, 0x66:
				var obj := d[p]
				var parent := d[p + 1]
				p += 3
				var store := -1
				if op == 0x26:
					store = d[p]
					p += 1
				elif op == 0x46:
					p += 1
				elif op == 0x66:
					store = d[p]
					p += 2
				if obj != parent and obj < bones.size():
					bones[obj].parent = parent
				cur_bone = obj
				cur_env = false
				cur_scale = 1.0
				if store >= 0:
					stack_bone[store] = obj
					env_slots.erase(store)
			0x07, 0x47, 0x08:
				p += 1
			0x09:
				var dest := d[p]
				var n := d[p + 1]
				p += 2
				var best := -1.0
				env_slots[dest] = true
				for k in n:
					if d[p + 2] > best:
						best = d[p + 2]
						stack_bone[dest] = stack_bone.get(d[p], 0)
					p += 3
			0x0C, 0x0D:
				p += 2
			_:
				push_warning("NSBMD: comando %x desconocido" % op)
				break

	var world := _rest_world()
	var hide: Array = name_override.get("~hide_bones", [])   # nodos que no se dibujan (p. ej. caminos del mapa sin abrir)
	var hide_tex: Array = name_override.get("~hide_tex", [])   # dibujos que no se pintan por textura
	var only: Array = name_override.get("~only_bones", [])   # solo estos nodos (p. ej. un camino que aparece)
	for dr in draws:
		if not only.is_empty() and (dr[2] >= bones.size() or not bones[dr[2]].name in only):
			continue
		if not hide.is_empty() and dr[2] < bones.size() and bones[dr[2]].name in hide:
			continue
		if not hide_tex.is_empty() and dr[1] >= 0 and dr[1] < mats.size() and String(mats[dr[1]].tex) in hide_tex:
			continue
		if name_override.has("@alpha") and dr[1] >= 0 and dr[1] < mats.size() and ((int(mats[dr[1]].polyattr) >> 4) & 3) == 3:
			continue   # polígonos de sombra (volumen de sombra de la DS): no se dibujan como superficie
		var m = mats[dr[1]] if dr[1] >= 0 and dr[1] < mats.size() else null
		var info := {"image": null, "w": 1, "h": 1, "mirror_s": false, "mirror_t": false, "texgen": 0, "faces": 3, "repeat": true, "tsc": Vector2.ONE, "ttr": Vector2.ZERO}
		if m and name_override.has("@texmtx"):  # matriz de textura y clamp: solo donde se ha comprobado (bandera)
			info.tsc = m.tsc
			info.ttr = m.ttr
		if m:
			info.faces = (m.polyattr >> 6) & 3  # bit 0: caras traseras, bit 1: delanteras (POLYGON_ATTR)
			if name_override.has("@alpha"):   # alfa del polígono (bits 16-20; 0 = alambre, se deja opaco)
				var al: int = (int(m.polyattr) >> 16) & 31
				info["alpha"] = 1.0 if al == 0 else al / 31.0
		if m and tex.texs.has(m.tex):
			var t: Dictionary = tex.texs[m.tex]
			info.image = _decode_texture(t, tex.pals.get(m.pal, -1))
			if name_override.get("~recolor") in ["ice", "tanooki"]:
				info.image = ice_skin(info.image, name_override["~recolor"])
			info.w = t.w
			info.h = t.h
			if name_override.has("@alpha") and int(t.fmt) in [1, 6]:   # A3I5 / A5I3: alfa por píxel (sombras)
				info["alpha"] = minf(float(info.get("alpha", 1.0)), 0.999)
			info.mirror_s = (m.teximg >> 18) & 1 == 1
			info.mirror_t = (m.teximg >> 19) & 1 == 1
			info.texgen = (m.teximg >> 30) & 3
			info.repeat = ((m.teximg >> 16) & 3) != 0 or not name_override.has("@texmtx")  # clamp como la DS
			if info.mirror_s or info.mirror_t:
				info.image = _mirror_image(info.image, info.mirror_s, info.mirror_t)
		surfaces.append(_run_dl(meshes[dr[0]], dr[2], dr[3], stack_bone, world, info, env_slots, dr[4]))
	return true


## Texturas de un archivo NSBTX (BTX0): nombre -> Image (primera paleta disponible o la indicada).
func parse_btx(d: PackedByteArray, palette := "") -> Dictionary:
	_d = d
	var out := {}
	if d.size() < 0x14 or d.slice(0, 4).get_string_from_ascii() != "BTX0":
		return out
	var tex := _parse_tex(NdsRom.u32(d, 16))
	var palo: int = tex.pals.get(palette, tex.pals.values()[0] if not tex.pals.is_empty() else -1)
	for n in tex.texs:
		out[n] = _decode_texture(tex.texs[n], palo)
	return out


func _parse_object(o: int) -> Transform3D:
	var d := _d
	var flags := NdsRom.u16(d, o)
	var m0 := s16(d, o + 2)
	var p := o + 4
	var t := Vector3.ZERO
	var b := Basis.IDENTITY
	var s := Vector3.ONE
	if not (flags & 1):
		t = Vector3(fx(s32(d, p)), fx(s32(d, p + 4)), fx(s32(d, p + 8)))
		p += 12
	if flags & 8:
		b = pivot_basis((flags >> 4) & 15, (flags >> 8) & 15, fx(s16(d, p)), fx(s16(d, p + 2)))
		p += 4
	elif not (flags & 2):
		var v := [fx(m0)]
		for k in 8:
			v.append(fx(s16(d, p + 2 * k)))
		p += 16
		b = basis_from_rows([[v[0], v[1], v[2]], [v[3], v[4], v[5]], [v[6], v[7], v[8]]])
	if not (flags & 4):
		s = Vector3(fx(s32(d, p)), fx(s32(d, p + 4)), fx(s32(d, p + 8)))
	return Transform3D(b * Basis.from_scale(s), t)


func _rest_world() -> Array:
	var world := []
	for i in bones.size():
		var par: int = bones[i].parent
		world.append((world[par] if par >= 0 and par < i else Transform3D.IDENTITY) * bones[i].rest)
	return world


const ARGC := {0x00: 0, 0x10: 1, 0x11: 0, 0x12: 1, 0x13: 1, 0x14: 1, 0x15: 0, 0x16: 16, 0x17: 12, 0x18: 16,
	0x19: 12, 0x1A: 9, 0x1B: 3, 0x1C: 3, 0x20: 1, 0x21: 1, 0x22: 1, 0x23: 2, 0x24: 1, 0x25: 1, 0x26: 1,
	0x27: 1, 0x28: 1, 0x29: 1, 0x2A: 1, 0x2B: 1, 0x30: 1, 0x31: 1, 0x32: 1, 0x33: 1, 0x34: 32, 0x40: 1,
	0x41: 0, 0x50: 1, 0x60: 1, 0x70: 3, 0x71: 2, 0x72: 1}


func _run_dl(dl: PackedByteArray, start_bone: int, start_scale: float, stack_bone: Dictionary, world: Array, info: Dictionary, env_slots: Dictionary = {}, start_env := false) -> Dictionary:
	var out := {"verts": PackedVector3Array(), "normals": PackedVector3Array(), "uvs": PackedVector2Array(),
		"colors": PackedColorArray(), "bones": PackedInt32Array(), "image": info.image, "texgen": info.texgen, "faces": info.faces, "repeat": info.repeat, "alpha": info.get("alpha", 1.0)}
	var bone := start_bone
	var env := start_env
	var vscale := start_scale
	var v := Vector3.ZERO
	var n := Vector3.UP
	var uv := Vector2.ZERO
	var col := Color.WHITE
	var prim := 0
	var buf := []
	var sw := float(info.w) * (2.0 if info.mirror_s else 1.0)
	var sh := float(info.h) * (2.0 if info.mirror_t else 1.0)
	var i := 0
	while i + 4 <= dl.size():
		var cmds := [dl[i], dl[i + 1], dl[i + 2], dl[i + 3]]
		i += 4
		for c in cmds:
			var argc: int = ARGC.get(c, 0)
			var a0 := NdsRom.u32(dl, i) if argc > 0 and i + 4 <= dl.size() else 0
			var a1 := NdsRom.u32(dl, i + 4) if argc > 1 and i + 8 <= dl.size() else 0
			i += 4 * argc
			var emit := false
			match c:
				0x14:
					bone = stack_bone.get(a0 & 31, bone)
					env = env_slots.has(a0 & 31)
					vscale = 1.0
				0x1B:
					vscale *= fx(sx(a0, 32))
				0x20:
					col = Color((a0 & 31) / 31.0, ((a0 >> 5) & 31) / 31.0, ((a0 >> 10) & 31) / 31.0)
				0x21:
					n = Vector3(sx(a0, 10), sx(a0 >> 10, 10), sx(a0 >> 20, 10)) / 512.0
				0x22:
					uv = Vector2(sx(a0, 16) / 16.0, sx(a0 >> 16, 16) / 16.0)
				0x23:
					v = Vector3(sx(a0, 16), sx(a0 >> 16, 16), sx(a1, 16)) / 4096.0
					emit = true
				0x24:
					v = Vector3(sx(a0, 10), sx(a0 >> 10, 10), sx(a0 >> 20, 10)) / 64.0
					emit = true
				0x25:
					v = Vector3(sx(a0, 16) / 4096.0, sx(a0 >> 16, 16) / 4096.0, v.z)
					emit = true
				0x26:
					v = Vector3(sx(a0, 16) / 4096.0, v.y, sx(a0 >> 16, 16) / 4096.0)
					emit = true
				0x27:
					v = Vector3(v.x, sx(a0, 16) / 4096.0, sx(a0 >> 16, 16) / 4096.0)
					emit = true
				0x28:
					v += Vector3(sx(a0, 10), sx(a0 >> 10, 10), sx(a0 >> 20, 10)) / 4096.0
					emit = true
				0x40:
					prim = a0 & 3
					buf.clear()
				0x41:
					buf.clear()
			if emit:
				var w: Transform3D = Transform3D.IDENTITY if env else (world[bone] if bone < world.size() else Transform3D.IDENTITY)
				buf.append([w * (v * vscale), (w.basis * n).normalized(), Vector2((uv.x * info.tsc.x + info.ttr.x) / sw, (uv.y * info.tsc.y + info.ttr.y) / sh), col, bone])
				var tri := []
				var k := buf.size()
				if prim == 0 and k == 3:
					tri = [buf[0], buf[1], buf[2]]
					buf.clear()
				elif prim == 1 and k == 4:
					tri = [buf[0], buf[1], buf[2], buf[0], buf[2], buf[3]]
					buf.clear()
				elif prim == 2 and k >= 3:
					tri = [buf[k - 3], buf[k - 2], buf[k - 1]] if k % 2 == 1 else [buf[k - 2], buf[k - 3], buf[k - 1]]
				elif prim == 3 and k >= 4 and k % 2 == 0:
					tri = [buf[k - 4], buf[k - 3], buf[k - 1], buf[k - 4], buf[k - 1], buf[k - 2]]
				for vert in tri:
					out.verts.append(vert[0])
					out.normals.append(vert[1])
					out.uvs.append(vert[2])
					out.colors.append(vert[3])
					out.bones.append(vert[4])
	return out


# --- Texturas ------------------------------------------------------------------

func _parse_tex(t: int) -> Dictionary:
	var out := {"texs": {}, "pals": {}}
	if t < 0:
		return out
	var d := _d
	var tex_info := t + NdsRom.u16(d, t + 14)
	var tex_data := t + NdsRom.u32(d, t + 20)
	var comp_data := t + NdsRom.u32(d, t + 36)
	var comp_idx := t + NdsRom.u32(d, t + 40)
	var pal_info := t + NdsRom.u32(d, t + 52)
	var pal_data := t + NdsRom.u32(d, t + 56)
	for e in namelist(d, tex_info):
		var off := NdsRom.u16(d, e[1]) << 3
		var prm := NdsRom.u16(d, e[1] + 2)
		out.texs[e[0]] = {"off": off, "fmt": (prm >> 10) & 7, "w": 8 << ((prm >> 4) & 7), "h": 8 << ((prm >> 7) & 7),
			"c0": (prm >> 13) & 1, "base": tex_data, "comp": comp_data, "cidx": comp_idx}
	for e in namelist(d, pal_info):
		out.pals[e[0]] = pal_data + (NdsRom.u16(d, e[1]) << 3)
	return out


func _pal(palo: int, i: int) -> Color:
	if palo < 0 or palo + 2 * i + 1 >= _d.size():
		return Color.MAGENTA
	var v := NdsRom.u16(_d, palo + 2 * i)
	return Color8((v & 31) * 255 / 31, ((v >> 5) & 31) * 255 / 31, ((v >> 10) & 31) * 255 / 31)


## Mario de hielo (Mario vs Luigi) y traje de tanuki (MMIM): sus texturas juntan las de la DS en una de
## 128×64 (cuerpo 64×64 en x=64; gorra y cara, mitad de arriba de la textura de cabeza, en x=0; gorra
## suelta 32×32 aparte). Esas partes se copian tal cual sobre las texturas de la DS.
static func ice_skin(img: Image, kind := "ice") -> Image:
	var w := img.get_width()
	var h := img.get_height()
	var cap := w == 32 and h == 32
	var n := PortModAssets.tex("mvl_cap.png" if cap else "mvl_all.png")
	var ic := PortModAssets.tex("mvl_cap_iceflower.png" if cap else "mvl_all_iceflower.png")
	if kind == "tanooki":
		if cap:
			return img
		n = PortModAssets.tex("mmim_mario_big.png")
		ic = PortModAssets.tex("mmim_tanooki.png")
	if n == null or ic == null:
		return img
	var ni := n.get_image()
	var ii := ic.get_image()
	var ox := 0
	var rows := h
	if w == 64 and h == 64:
		ox = 64
	elif w == 32 and h == 64:
		# Solo la textura de gorra y cara (la de los ojos no está en esa parte): se reconoce comparando.
		var diff := 0.0
		for y in 32:
			for x in 32:
				diff += _cd(img.get_pixel(x, y), ni.get_pixel(x, y))
		if diff / 1024.0 > 0.35:
			return img
		rows = 32
	elif not cap:
		return img
	var out := img.duplicate() as Image
	for y in rows:
		for x in w:
			var c := img.get_pixel(x, y)
			if c.a > 0.5:
				var b := ii.get_pixel(ox + x, y)
				out.set_pixel(x, y, Color(b.r, b.g, b.b, c.a))
	return out


static func _cd(a: Color, b: Color) -> float:
	return absf(a.r - b.r) + absf(a.g - b.g) + absf(a.b - b.b)


func _decode_texture(t: Dictionary, palo: int) -> Image:
	var d := _d
	var w: int = t.w
	var h: int = t.h
	var img := Image.create_empty(w, h, false, Image.FORMAT_RGBA8)
	var o: int = t.base + t.off
	match int(t.fmt):
		7:
			for i in w * h:
				var v := NdsRom.u16(d, o + 2 * i)
				var c := Color8((v & 31) * 255 / 31, ((v >> 5) & 31) * 255 / 31, ((v >> 10) & 31) * 255 / 31, 255 if v & 0x8000 else 0)
				img.set_pixel(i % w, i / w, c)
		2, 3, 4:
			var bpp: int = {2: 2, 3: 4, 4: 8}[int(t.fmt)]
			var cache := {}
			for i in w * h:
				var bit := i * bpp
				var idx := (d[o + bit / 8] >> (bit % 8)) & ((1 << bpp) - 1)
				if t.c0 and idx == 0:
					continue
				if not cache.has(idx):
					cache[idx] = _pal(palo, idx)
				img.set_pixel(i % w, i / w, cache[idx])
		1, 6:
			for i in w * h:
				var b := d[o + i]
				var idx: int
				var a: float
				if int(t.fmt) == 1:
					idx = b & 31
					a = (b >> 5) / 7.0
				else:
					idx = b & 7
					a = (b >> 3) / 31.0
				var c := _pal(palo, idx)
				c.a = a
				img.set_pixel(i % w, i / w, c)
		5:
			var co: int = t.comp + t.off
			var io: int = t.cidx + t.off / 2
			for by in h / 4:
				for bx in w / 4:
					var bi: int = by * (w / 4) + bx
					var texels := NdsRom.u32(d, co + bi * 4)
					var inf := NdsRom.u16(d, io + bi * 2)
					var poff := (inf & 0x3FFF) * 2
					var mode := inf >> 14
					var c0 := _pal(palo, poff)
					var c1 := _pal(palo, poff + 1)
					var cs := [c0, c1, Color(0, 0, 0, 0), Color(0, 0, 0, 0)]
					match mode:
						0: cs[2] = _pal(palo, poff + 2)
						1: cs[2] = c0.lerp(c1, 0.5)
						2:
							cs[2] = _pal(palo, poff + 2)
							cs[3] = _pal(palo, poff + 3)
						3:
							cs[2] = c0.lerp(c1, 3.0 / 8.0)
							cs[3] = c0.lerp(c1, 5.0 / 8.0)
					for k in 16:
						img.set_pixel(bx * 4 + k % 4, by * 4 + k / 4, cs[(texels >> (2 * k)) & 3])
	return img


static func _mirror_image(img: Image, ms: bool, mt: bool) -> Image:
	var w := img.get_width()
	var h := img.get_height()
	var out := Image.create_empty(w * (2 if ms else 1), h * (2 if mt else 1), false, Image.FORMAT_RGBA8)
	out.blit_rect(img, Rect2i(0, 0, w, h), Vector2i.ZERO)
	if ms:
		var f := img.duplicate()
		f.flip_x()
		out.blit_rect(f, Rect2i(0, 0, w, h), Vector2i(w, 0))
	if mt:
		var top := out.get_region(Rect2i(0, 0, out.get_width(), h))
		top.flip_y()
		out.blit_rect(top, Rect2i(0, 0, out.get_width(), h), Vector2i(0, h))
	return out


# --- Construcción en Godot -----------------------------------------------------

static var _sphere: Shader

static func _sphere_shader() -> Shader:
	if _sphere == null:
		_sphere = Shader.new()
		_sphere.code = """shader_type spatial;
render_mode unshaded, cull_disabled;
uniform sampler2D tex : filter_nearest, repeat_enable;
varying vec2 suv;
void vertex() {
	vec3 n = normalize((MODELVIEW_MATRIX * vec4(NORMAL, 0.0)).xyz);
	suv = n.xy * vec2(0.5, -0.5) + vec2(0.5);
}
void fragment() {
	ALBEDO = texture(tex, suv).rgb * COLOR.rgb;
}
"""
	return _sphere

## Caja que ocupa el modelo con una pose (transformaciones locales por hueso), para colocar
## en el suelo modelos cuyo reposo no es la pose de juego (p. ej. el Koopa).
func posed_bounds(poses: Array) -> AABB:
	var rest_w := _rest_world()
	var pw := []
	for i in bones.size():
		var par: int = bones[i].parent
		pw.append((pw[par] if par >= 0 and par < i else Transform3D.IDENTITY) * poses[i])
	var box := AABB()
	var first := true
	for su in surfaces:
		var vs: PackedVector3Array = su.verts
		var bs: PackedInt32Array = su.bones
		for k in vs.size():
			var b := bs[k]
			var q: Vector3 = vs[k]
			if b < pw.size():
				q = pw[b] * (rest_w[b].affine_inverse() * q)
			if first:
				box = AABB(q, Vector3.ZERO)
				first = false
			else:
				box = box.expand(q)
	return box


func build(lit := true) -> Skeleton3D:
	var skel := Skeleton3D.new()
	for b in bones:
		skel.add_bone(b.name)
	for i in bones.size():
		if bones[i].parent >= 0:
			skel.set_bone_parent(i, bones[i].parent)
		skel.set_bone_rest(i, bones[i].rest)
	skel.reset_bone_poses()
	var world := _rest_world()
	var skin := Skin.new()
	for i in bones.size():
		skin.add_named_bind(bones[i].name, world[i].affine_inverse())
	var mesh := ArrayMesh.new()
	for s in surfaces:
		if s.verts.is_empty():
			continue
		var arr := []
		arr.resize(Mesh.ARRAY_MAX)
		arr[Mesh.ARRAY_VERTEX] = s.verts
		arr[Mesh.ARRAY_NORMAL] = s.normals
		arr[Mesh.ARRAY_TEX_UV] = s.uvs
		arr[Mesh.ARRAY_COLOR] = s.colors
		var bw := PackedInt32Array()
		var ww := PackedFloat32Array()
		for b in s.bones:
			bw.append_array([b, 0, 0, 0])
			ww.append_array([1.0, 0.0, 0.0, 0.0])
		arr[Mesh.ARRAY_BONES] = bw
		arr[Mesh.ARRAY_WEIGHTS] = ww
		mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES, arr)
		if s.get("texgen", 0) == 2 and s.image:
			# Mapeo por normales (reflejo), como el modo "normal" de generación de coordenadas de la DS.
			var sm := ShaderMaterial.new()
			sm.shader = _sphere_shader()
			sm.set_shader_parameter("tex", ImageTexture.create_from_image(s.image))
			mesh.surface_set_material(mesh.get_surface_count() - 1, sm)
			continue
		var mat := StandardMaterial3D.new()
		mat.cull_mode = BaseMaterial3D.CULL_DISABLED
		if cull_faces:
			match s.get("faces", 3):
				1: mat.cull_mode = BaseMaterial3D.CULL_FRONT if not cull_swap else BaseMaterial3D.CULL_BACK
				2: mat.cull_mode = BaseMaterial3D.CULL_BACK if not cull_swap else BaseMaterial3D.CULL_FRONT
		mat.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
		mat.vertex_color_use_as_albedo = true
		mat.shading_mode = BaseMaterial3D.SHADING_MODE_PER_VERTEX if lit else BaseMaterial3D.SHADING_MODE_UNSHADED
		if s.image:
			mat.albedo_texture = ImageTexture.create_from_image(s.image)
			mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA_SCISSOR
			mat.texture_repeat = s.get("repeat", true)
		if s.get("alpha", 1.0) < 1.0:
			mat.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA
			mat.albedo_color.a = s.alpha
		mesh.surface_set_material(mesh.get_surface_count() - 1, mat)
	var mi := MeshInstance3D.new()
	mi.mesh = mesh
	mi.skin = skin
	skel.add_child(mi)
	mi.skeleton = NodePath("..")
	return skel
