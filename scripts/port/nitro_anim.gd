class_name NitroAnim
extends RefCounted
## Animaciones de huesos de Nintendo DS (NSBCA / JNT0) leídas del ROM del jugador.

var anims := {}   # nombre -> {frames, objs, piv, bas}
var _d: PackedByteArray


func parse(d: PackedByteArray) -> bool:
	if d.size() < 0x20 or d.slice(0, 4).get_string_from_ascii() != "BCA0":
		return false
	_d = d
	var j := NdsRom.u32(d, 16)
	for e in NitroModel.namelist(d, j + 8):
		var o: int = j + NdsRom.u32(d, e[1])
		var frames := NdsRom.u16(d, o + 4)
		var nobj := NdsRom.u16(d, o + 6)
		var objs := []
		for k in nobj:
			var q := o + NdsRom.u16(d, o + 20 + 2 * k)
			var flags := NdsRom.u16(d, q)
			q += 4
			if flags & 1:
				objs.append(null)
				continue
			var ent := {}
			if not (flags & 2):
				var tr := []
				for ax in 3:
					if flags & (8 << ax):
						tr.append([0, NitroModel.fx(NitroModel.s32(d, q))])
						q += 4
					else:
						tr.append([1, NdsRom.u32(d, q), o + NdsRom.u32(d, q + 4)])
						q += 8
				ent.t = tr
			if not (flags & 0x40):
				if flags & 0x100:
					ent.r = [0, NdsRom.u16(d, q)]
					q += 4
				else:
					ent.r = [1, NdsRom.u32(d, q), o + NdsRom.u32(d, q + 4)]
					q += 8
			if not (flags & 0x200):
				var sc := []
				for ax in 3:
					if flags & (0x800 << ax):
						sc.append([0, NitroModel.fx(NitroModel.s32(d, q))])
					else:
						sc.append([1, NdsRom.u32(d, q), o + NdsRom.u32(d, q + 4)])
					q += 8
				ent.s = sc
			objs.append(ent)
		anims[e[0]] = {"frames": frames, "objs": objs, "piv": o + NdsRom.u32(d, o + 12), "bas": o + NdsRom.u32(d, o + 16)}
	return true


func has(name: String) -> bool:
	return anims.has(name)


func frames(name: String) -> int:
	return anims[name].frames if anims.has(name) else 1


static func _index(info: int, frame: int) -> int:
	var start := info & 0xFFFF
	var end := (info >> 16) & 0xFFF
	var rate := (info >> 30) & 3
	var f := clampi(frame, start, maxi(start, end - 1)) - start
	return f >> rate if rate < 3 else 0


## Posición fraccionaria en los datos de una pista: [muestra, siguiente, fracción]. Las pistas a
## media o cuarta velocidad guardan una muestra cada 2 o 4 fotogramas: entre ellas se interpola
## (si no, la pose se queda quieta 4–8 fotogramas de juego y el movimiento sale a saltos).
static func _pos(info: int, frame: float) -> Array:
	var start := info & 0xFFFF
	var end := (info >> 16) & 0xFFF
	var rate := (info >> 30) & 3
	if rate == 3:
		return [0, 0, 0.0]
	var ff := clampf(frame, start, maxi(start, end - 1)) - start
	var x := ff / float(1 << rate)
	var i0 := int(floorf(x))
	var count := ((maxi(start, end - 1) - start) >> rate) + 1
	var i1 := mini(i0 + 1, count - 1)
	return [i0, i1, x - i0]


func _scalar_at(tr: Array, i: int, is_scale: bool) -> float:
	if (tr[1] >> 29) & 1:
		# La escala guarda pares (escala, 1/escala): en 16 bits son 4 bytes por fotograma.
		return NitroModel.fx(NitroModel.s16(_d, tr[2] + (4 if is_scale else 2) * i))
	return NitroModel.fx(NitroModel.s32(_d, tr[2] + (8 if is_scale else 4) * i))


func _scalar(tr: Array, frame: float, is_scale := false) -> float:
	if tr[0] == 0:
		return tr[1]
	var p := _pos(tr[1], frame)
	var v0 := _scalar_at(tr, p[0], is_scale)
	if p[1] == p[0] or p[2] == 0.0:
		return v0
	return lerpf(v0, _scalar_at(tr, p[1], is_scale), p[2])


func _rot(a: Dictionary, v: int) -> Basis:
	if v & 0x8000:
		var o: int = a.piv + (v & 0x7FFF) * 6
		var inf := NdsRom.u16(_d, o)
		return NitroModel.pivot_basis(inf & 15, (inf >> 4) & 15, NitroModel.fx(NitroModel.s16(_d, o + 2)), NitroModel.fx(NitroModel.s16(_d, o + 4)))
	var o: int = a.bas + v * 10
	var xs := []
	for k in 5:
		xs.append(NitroModel.s16(_d, o + 2 * k))
	var ra := Vector3(xs[0] >> 3, xs[1] >> 3, xs[2] >> 3) / 4096.0
	var b0: float = (xs[3] >> 3) / 4096.0
	var b1: float = (xs[4] >> 3) / 4096.0
	var r := sqrt(maxf(0.0, 1.0 - b0 * b0 - b1 * b1))
	# El bit bajo del quinto valor es el signo de la tercera componente de b
	# (comprobado: coincide en todos los casos no ambiguos de las animaciones del juego).
	var rb := Vector3(b0, b1, -r if (xs[4] & 1) else r)
	var rc := ra.cross(rb)
	# Filas a, b, c -> transpuesta (columnas a, b, c)
	return Basis(ra, rb, rc)


## Transform local de cada hueso en el fotograma dado (usa el reposo si no hay curva).
## `refs`/`ratio`: reposo del modelo para el que se creó la animación; las traslaciones se
## adaptan a las proporciones del modelo actual (Mario pequeño usa las animaciones del grande).
func sample(name: String, frame: float, rests: Array, refs: Array = [], ratio := 1.0) -> Array:
	var out := []
	var a: Dictionary = anims.get(name, {})
	for k in rests.size():
		var rest: Transform3D = rests[k]
		var e = a.objs[k] if not a.is_empty() and k < a.objs.size() else null
		if e == null:
			out.append(rest)
			continue
		var t := rest.origin
		var b := rest.basis
		var s := Vector3.ONE
		if e.has("t"):
			var at := Vector3(_scalar(e.t[0], frame), _scalar(e.t[1], frame), _scalar(e.t[2], frame))
			if refs.is_empty():
				t = at
			else:
				var ref: Transform3D = refs[k]
				t = rest.origin + (at - ref.origin) * ratio
		if e.has("r"):
			if e.r[0] == 0:
				b = _rot(a, e.r[1])
			else:
				var rp := _pos(e.r[1], frame)
				b = _rot(a, NdsRom.u16(_d, e.r[2] + 2 * int(rp[0])))
				if rp[1] != rp[0] and rp[2] > 0.0:
					var b2 := _rot(a, NdsRom.u16(_d, e.r[2] + 2 * int(rp[1])))
					var sc0 := b.get_scale()
					b = Basis(b.get_rotation_quaternion().slerp(b2.get_rotation_quaternion(), rp[2])).scaled(sc0)
		if e.has("s"):
			s = Vector3(_scalar(e.s[0], frame, true), _scalar(e.s[1], frame, true), _scalar(e.s[2], frame, true))
			b = b * Basis.from_scale(s)
		out.append(Transform3D(b, t))
	return out
