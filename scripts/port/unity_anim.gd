class_name PortUnityAnim
extends RefCounted
## Animaciones del Mario de Mario vs Luigi (importadas por tools/import_mod_assets.py) sobre el esqueleto
## de la DS. Cada fotograma trae, por hueso, el cambio respecto a la pose de enlace en el espacio del
## modelo; aquí se pasa a poses locales del esqueleto. Mismo uso que NitroAnim (has/frames/sample).

var _src := {}        # nombre -> [ {hueso: [12 floats]} ]
var _cache := {}      # nombre -> [ [Transform3D local por hueso] ]
var _names: Array = []
var _parents: Array = []
var _grest: Array = []
## Duración en fotogramas de la DS de cada animación (la de la ROM): el clip de MvL se estira a esa
## duración para que los cambios medidos en melonDS (finales de animación) sigan cayendo igual.
var rom_frames := {}


func setup(src: Dictionary, skel: Skeleton3D) -> void:
	_src = src
	for b in skel.get_bone_count():
		_names.append(skel.get_bone_name(b))
		_parents.append(skel.get_bone_parent(b))
		_grest.append(skel.get_bone_global_rest(b))


## Clips del MMIM: también se registran con su nombre corto de la ROM ("mmim:mario_model_mg|run_mario_model_mg"
## → "run"), para que el selector de animaciones del DS use directamente las animaciones del MMIM.
static func short_name(full: String) -> String:
	var n := full.trim_prefix("mmim:")
	if "|" in n:
		n = n.get_slice("|", n.get_slice_count("|") - 1)
	for suf in ["_mario_model_mg.001", "_mario_model_mg", "_mario_model_m", "_small_model", ".001"]:
		n = n.trim_suffix(suf)
	return n


func add_short_names() -> void:
	for full in _src.keys():
		var sn := short_name(full)
		if sn != "" and not _src.has(sn):
			_src[sn] = _src[full]


func has(name: String) -> bool:
	return _src.has(name)


func frames(name: String) -> int:
	if not _src.has(name):
		return 1
	return int(rom_frames.get(name, _src[name].size()))


func _locals(name: String, i: int) -> Array:
	if not _cache.has(name):
		_cache[name] = []
		_cache[name].resize(_src[name].size())
	var c: Array = _cache[name]
	if c[i] == null:
		var fr: Dictionary = _src[name][i]
		var fixd := _flail_fix(name, i) if name.ends_with("propellerflail") else _arm_fix(name, i)
		var g := []
		var out := []
		for b in _names.size():
			var gt: Transform3D = _grest[b]
			if fixd.has(_names[b]):
				gt = fixd[_names[b]] * gt
			elif fr.has(_names[b]):
				var m: Array = fr[_names[b]]
				var d := Transform3D(Basis(Vector3(m[0], m[4], m[8]), Vector3(m[1], m[5], m[9]), Vector3(m[2], m[6], m[10])), Vector3(m[3], m[7], m[11]))
				gt = d * gt
			g.append(gt)
			var p: int = _parents[b]
			out.append(g[p].affine_inverse() * gt if p >= 0 else gt)
		c[i] = out
		# Cizalla: los huesos de Godot (posición/rotación/escala) no pueden guardar la deformación que dejan
		# las escalas desiguales del clip (estirar/aplastar de la DS). K = global exacta · global TRS⁻¹,
		# para aplicarla en la piel (ver PortMarioView._apply_shear).
		var trs := []
		var ks := []
		for b in out.size():
			var l: Transform3D = out[b]
			var lt := Transform3D(Basis(l.basis.get_rotation_quaternion()).scaled(l.basis.get_scale()), l.origin)
			var p2: int = _parents[b]
			var gtr: Transform3D = (trs[p2] as Transform3D) * lt if p2 >= 0 else lt
			trs.append(gtr)
			ks.append((g[b] as Transform3D) * gtr.affine_inverse())
		if not _kcache.has(name):
			_kcache[name] = []
			_kcache[name].resize(_src[name].size())
		_kcache[name][i] = ks
	return c[i]


var _kcache := {}


## Corrección de cizalla por hueso (matrices K) del clip en el fotograma `frame` (tiempo propio, como
## sample_native), interpolada linealmente entre fotogramas.
func shear_native(name: String, frame: float) -> Array:
	if not _src.has(name):
		return []
	var saved = rom_frames.get(name)
	rom_frames.erase(name)
	var n: int = _src[name].size()
	var total := frames(name)
	if saved != null:
		rom_frames[name] = saved
	var f := clampf(frame * float(n - 1) / float(maxi(total - 1, 1)), 0.0, float(n - 1))
	var i0 := int(floor(f))
	var i1 := mini(i0 + 1, n - 1)
	var t := f - i0
	_locals(name, i0)
	_locals(name, i1)
	var a: Array = _kcache[name][i0]
	var b: Array = _kcache[name][i1]
	if t <= 0.0001 or i0 == i1:
		return a
	return lerp_k(a, b, t)


static func lerp_k(a: Array, b: Array, t: float) -> Array:
	if a.is_empty() or b.is_empty() or a.size() != b.size():
		return b if t >= 0.5 else a
	var out := []
	for k in a.size():
		var x: Transform3D = a[k]
		var y: Transform3D = b[k]
		out.append(Transform3D(Basis(x.basis.x.lerp(y.basis.x, t), x.basis.y.lerp(y.basis.y, t), x.basis.z.lerp(y.basis.z, t)), x.origin.lerp(y.origin, t)))
	return out


## Matriz de cambio (12 floats del clip) → Transform3D.
static func _d(fr: Dictionary, bone: String) -> Transform3D:
	if not fr.has(bone):
		return Transform3D.IDENTITY
	var m: Array = fr[bone]
	return Transform3D(Basis(Vector3(m[0], m[4], m[8]), Vector3(m[1], m[5], m[9]), Vector3(m[2], m[6], m[10])), Vector3(m[3], m[7], m[11]))


## `propellerflail` (MMIM, igual en MvL): en el clip original la mano y el antebrazo izquierdos se
## meten dentro del torso (fotogramas 7–58) y la derecha roza al final. Corrección, medida contra la
## malla del cuerpo del MMIM (ningún vértice del brazo dentro del torso en ningún fotograma):
## 1) el brazo derecho se abre desde el hombro un poco al final (FLAIL_R_DEG, en grados, por fotograma);
## 2) el izquierdo es el derecho en espejo y desfasado medio ciclo (aleteo alterno).
const FLAIL_R_DEG := [12.0, 10.0, 8.0, 6.0, 4.0, 2.0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3.0, 4.0, 5.7, 7.5, 9.3, 11.3, 13.7, 16.0, 18.0, 16.0, 13.7, 12.0]
const FLAIL_SHIFT := 29
const _ARM := [["arm_r1", "arm_l1"], ["arm_r2", "arm_l2"], ["wrist_r1", "wrist_l1"]]
const _MIR := Transform3D(Basis(Vector3(-1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, 1)), Vector3.ZERO)


## Correcciones generales de brazos (res://data/anim_fixes.json, generado por tools/anim_fix.py midiendo
## contra la malla del MMIM): por clip y lado, giro del brazo desde el hombro (eje del cuerpo f/u/s, signo,
## grados por fotograma y pivote del hombro en reposo) para que mano y antebrazo no se hundan en el torso.
static var _fixes = null
const _AX := {"f": Vector3(0, 0, 1), "u": Vector3(0, 1, 0), "s": Vector3(1, 0, 0)}


static func _fix_table() -> Dictionary:
	if _fixes == null:
		_fixes = {}
		if OS.get_environment("NOARMFIX") == "" and FileAccess.file_exists("res://data/anim_fixes.json"):
			var j = JSON.parse_string(FileAccess.get_file_as_string("res://data/anim_fixes.json"))
			if j is Dictionary:
				_fixes = j
	return _fixes


func _arm_fix(name: String, i: int) -> Dictionary:
	var t := _fix_table()
	if not t.has(name):
		return {}
	var fr: Dictionary = _src[name][i]
	var out := {}
	for side in t[name]:
		var e: Dictionary = t[name][side]
		var ang: float = e.ang[i] if i < e.ang.size() else 0.0
		if ang <= 0.0:
			continue
		var a1 := "arm_%s1" % side
		var axis := (_d(fr, "spin").basis * (_AX[e.axis] as Vector3)).normalized()
		var piv := _d(fr, a1) * Vector3(e.piv[0], e.piv[1], e.piv[2])
		var rb := Basis(axis, deg_to_rad(float(e.sign) * ang))
		var r := Transform3D(rb, piv - rb * piv)
		for b in [a1, "arm_%s2" % side, "wrist_%s1" % side]:
			out[b] = r * _d(fr, b)
	return out


func _flail_right(name: String, i: int) -> Dictionary:
	var fr: Dictionary = _src[name][i]
	var out := {}
	var ang: float = FLAIL_R_DEG[i] if i < FLAIL_R_DEG.size() else 0.0
	var r := Transform3D.IDENTITY
	if ang > 0.0:
		var ds := _d(fr, "spin")
		var axis := (ds.basis * Vector3(0, 0, 1)).normalized()
		var bi := _names.find("arm_r1")
		var piv: Vector3 = (_d(fr, "arm_r1") * (_grest[bi] as Transform3D)).origin  # articulación del hombro
		var rb := Basis(axis, deg_to_rad(-ang))
		r = Transform3D(rb, piv - rb * piv)
	for pr in _ARM:
		out[pr[0]] = r * _d(fr, pr[0])
	return out


func _flail_fix(name: String, i: int) -> Dictionary:
	var n: int = _src[name].size()
	var out := _flail_right(name, i)
	var j := (i + FLAIL_SHIFT) % n
	var rj := _flail_right(name, j)
	var rel := _d(_src[name][i], "spin") * _MIR * _d(_src[name][j], "spin").affine_inverse()
	for pr in _ARM:
		out[pr[1]] = rel * rj[pr[0]] * _MIR
	return out


func sample(name: String, frame: float, rests: Array, _refs: Array = [], _ratio := 1.0) -> Array:
	if not _src.has(name):
		return rests
	var n: int = _src[name].size()
	var total := frames(name)
	var f := clampf(frame * float(n - 1) / float(maxi(total - 1, 1)), 0.0, float(n - 1))
	var i0 := int(floor(f))
	var i1 := mini(i0 + 1, n - 1)
	var t := f - i0
	var a := _locals(name, i0)
	if t <= 0.0001 or i0 == i1:
		return a
	var b := _locals(name, i1)
	var out := []
	for k in a.size():
		var x: Transform3D = a[k]
		var y: Transform3D = b[k]
		var q := x.basis.get_rotation_quaternion().slerp(y.basis.get_rotation_quaternion(), t)
		var s := x.basis.get_scale().lerp(y.basis.get_scale(), t)
		out.append(Transform3D(Basis(q).scaled(s), x.origin.lerp(y.origin, t)))
	return out


## Muestra el clip en su propio tiempo (fotograma = segundos × 60), sin estirarlo a la duración de la DS.
func sample_native(name: String, frame: float) -> Array:
	var saved = rom_frames.get(name)
	rom_frames.erase(name)
	var out := sample(name, frame, [])
	if saved != null:
		rom_frames[name] = saved
	return out
