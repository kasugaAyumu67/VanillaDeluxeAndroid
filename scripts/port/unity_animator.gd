class_name PortUnityAnimator
extends RefCounted
## Intérprete del Animator `LargeMario` de Mario vs Luigi, leído tal cual de la copia del jugador
## (`mvl_animator.json`, lo genera tools/import_mod_assets.py): parámetros, estados, transiciones
## (Any State primero, luego las del estado), condiciones, tiempo de salida, duración fija o
## normalizada, desplazamiento, fuentes de interrupción y multiplicador de velocidad por parámetro.
## Solo la capa base (la de movimiento) y la capa sincronizada "Additional Object Toggles".
## La pose sale de PortUnityAnim (clips de MvL a 60 muestras por segundo, sin estirar).

const IF := 1
const IFNOT := 2
const GREATER := 3
const LESS := 4
const EQUALS := 6
const NOTEQUAL := 7

var params := {}
## Multiplicador de velocidad por estado (nombre → factor), para ajustar al port lo que el MMIM
## reproduce con su propia física (p. ej. la voltereta del triple salto).
var speed_mul := {}
var _types := {}
var _layer: Dictionary
var _toggle_layer: Dictionary
var _clips: Dictionary          # nombre completo -> {key, loop, length} (del tamaño en uso)
var _all_clips: Dictionary      # {"large": ..., "small": ...}
var _toggles: Dictionary
var toggle_defaults: Dictionary

var state := -1
var time := 0.0                 # segundos dentro del estado actual (sin envolver)
var _prev_nt := 0.0
## Transición en curso: {to, t, dur, src_state, src_time, frozen (Array de poses o null), def}
var _tr := {}


func setup(d: Dictionary) -> void:
	var c: Dictionary = d.controller
	for p in c.params:
		params[p.name] = p.default
		_types[p.name] = p.type
	_layer = c.layers[0]
	for l in c.layers:
		if l.name == "Additional Object Toggles":
			_toggle_layer = l
	_all_clips = d.clips
	_clips = _all_clips.large
	_toggles = d.get("toggles", {})
	toggle_defaults = d.get("toggle_defaults", {})
	state = int(_layer.default)
	time = 0.0


func use_size(small: bool) -> void:
	_clips = _all_clips.small if small else _all_clips.large


## Animator.Play(nombre): salta al estado sin fundido (HandleDeathAnimation: Play("deadstart")).
func play(n: String) -> void:
	for i in _layer.states.size():
		if String(_layer.states[i].name) == n:
			state = i
			time = 0.0
			_tr = {}
			return


func set_trigger(n: String) -> void:
	params[n] = true


func state_name(i := -1) -> String:
	var k := state if i < 0 else i
	return String(_layer.states[k].name) if k >= 0 else ""


## Clip (clave corta) y si repite, del estado `i`.
func _clip_of(i: int) -> Dictionary:
	var tree: Array = _layer.states[i].tree
	for n in tree:
		if n.clip != null:
			return _clips.get(n.clip, {})
	return {}


## Duración del estado en segundos (Unity: un clip de longitud 0 o un estado vacío cuenta como 1 s).
func _length(i: int) -> float:
	var c := _clip_of(i)
	var l: float = c.get("length", 0.0)
	return l if l > 0.0 else 1.0


func _speed(i: int) -> float:
	var s: Dictionary = _layer.states[i]
	var v: float = s.speed
	if s.speed_param != null and params.has(s.speed_param):
		v *= float(params[s.speed_param])
	if speed_mul.has(s.name):
		v *= float(speed_mul[s.name])
	return v


func _cond_ok(c: Dictionary) -> bool:
	var v = params.get(c.p)
	if v == null:
		return false
	match int(c.mode):
		IF: return bool(v)
		IFNOT: return not bool(v)
		GREATER: return float(v) > float(c.th)
		LESS: return float(v) < float(c.th)
		EQUALS: return float(v) == float(c.th)
		NOTEQUAL: return float(v) != float(c.th)
	return false


func _exit_ok(t: Dictionary, prev_nt: float, nt: float, looping: bool) -> bool:
	if not t.has_exit:
		return true
	var e: float = t.exit
	if e < 1.0:
		# Como Unity: por debajo de 1 cuenta la parte fraccionaria, en cada vuelta del clip
		# (tiempo de salida 0 = al terminar la vuelta, no al entrar; `crouch start` → `crouch`).
		return floor(nt - e) > floor(prev_nt - e) or (e > 0.0 and prev_nt <= e and nt >= e)
	return prev_nt < e and nt >= e


func _has_trigger(t: Dictionary) -> bool:
	for c in t.conds:
		if _types.get(c.p, "") == "trigger":
			return true
	return false


func _check(list: Array, from_state: int, prev_nt: float, nt: float, any: bool, limit := -1) -> Dictionary:
	var looping: bool = _clip_of(from_state).get("loop", false) if from_state >= 0 else false
	for k in list.size():
		if limit >= 0 and k >= limit:
			break
		var t: Dictionary = list[k]
		if any and not t.self and int(t.to) == state and _tr.is_empty():
			continue
		if any and not _tr.is_empty() and int(t.to) == int(_tr.to) and not t.self:
			continue
		if t.conds.is_empty() and not t.has_exit:
			continue
		if any and int(t.to) == state and not _has_trigger(t):
			continue  # Any State → estado actual con condiciones booleanas: no se reinicia cada fotograma (Underwater tapaba a Paddle)
		if any and t.has_exit and float(t.exit) <= 0.0 and String(_layer.states[state].name) == "Paddle" and nt < 1.0:
			continue  # Any State → Underwater espera a que acabe la brazada (si no, la pisa al fotograma siguiente)
		var ok := true
		for c in t.conds:
			if not _cond_ok(c):
				ok = false
				break
		if ok and not any and not _exit_ok(t, prev_nt, nt, looping):
			ok = false
		if ok:
			for c in t.conds:
				if _types.get(c.p, "") == "trigger":
					params[c.p] = false
			return t
	return {}


## Avanza `dt` segundos. `pose_now` devuelve la pose mezclada actual (para congelarla si una
## transición interrumpe a otra).
func update(dt: float, pose_now: Callable) -> void:
	if state < 0:
		return
	var prev_nt := time / _length(state)
	time += dt * _speed(state)
	var nt := time / _length(state)
	if not _tr.is_empty():
		_tr.t += dt
		if _tr.frozen == null:
			_tr.src_time += dt * _speed(_tr.src_state)
		if _tr.t >= _tr.dur:
			_tr = {}
	# Candidatas: Any State siempre; con transición en curso, las de su fuente de interrupción.
	var t := _check(_layer.any, state, prev_nt, nt, true)
	if t.is_empty():
		if _tr.is_empty():
			t = _check(_layer.states[state].trans, state, prev_nt, nt, false)
		else:
			var src: int = _tr.src_state
			var src_nt: float = _tr.src_time / _length(src)
			var lim: int = _tr.def_index if _tr.def.ordered and _tr.def_index >= 0 else -1
			match int(_tr.def.interrupt):
				1: t = _check(_layer.states[src].trans, src, src_nt, src_nt, false, lim)
				2: t = _check(_layer.states[state].trans, state, prev_nt, nt, false)
				3:
					t = _check(_layer.states[src].trans, src, src_nt, src_nt, false, lim)
					if t.is_empty():
						t = _check(_layer.states[state].trans, state, prev_nt, nt, false)
				4:
					t = _check(_layer.states[state].trans, state, prev_nt, nt, false)
					if t.is_empty():
						t = _check(_layer.states[src].trans, src, src_nt, src_nt, false, lim)
	if t.is_empty():
		return
	var dest := _resolve(int(t.to))
	if dest < 0:
		return
	var dur: float = t.dur if t.fixed else t.dur * _length(state)
	var frozen = null
	if not _tr.is_empty():
		frozen = pose_now.call()  # interrumpida: se parte de la pose que se ve
	var def_index := -1
	var lst: Array = _layer.states[state].trans
	for k in lst.size():
		if lst[k] == t:
			def_index = k
	_tr = {"to": dest, "t": 0.0, "dur": dur, "src_state": state, "src_time": time, "frozen": frozen, "def": t, "def_index": def_index}
	state = dest
	time = float(t.offset) * _length(state)
	if dur <= 0.0:
		_tr = {}


## Lo que hay que dibujar: [{key, frame (60/s), loop}] del destino, el origen (o pose congelada) y el peso.
func layers_to_draw() -> Dictionary:
	var out := {"cur": _sample_info(state, time), "w": 1.0}
	if not _tr.is_empty() and _tr.dur > 0.0:
		out.w = clampf(_tr.t / _tr.dur, 0.0, 1.0)
		out.src = _tr.frozen if _tr.frozen != null else _sample_info(_tr.src_state, _tr.src_time)
	return out


func _sample_info(i: int, t: float) -> Dictionary:
	var c := _clip_of(i)
	if c.is_empty():
		return {}
	var l: float = c.length
	var tt := t
	if c.loop and l > 0.0:
		tt = fmod(t, l)
		if tt < 0.0:
			tt += l
	else:
		tt = clampf(t, 0.0, l)
	return {"key": c.key, "frame": tt * 60.0, "loop": c.loop}


## Valores de m_IsActive de la capa de objetos para el estado actual (nombre de objeto -> bool).
func toggles() -> Dictionary:
	# Fuera de los estados con clip en esta capa, cada objeto queda como al empezar el clip que lo anima
	# (primer fotograma de crouch_hammersuit_timings: casco y caparazón puestos, caparazón recogido no).
	var out := {}
	var base: Dictionary = _toggles.get("crouch_hammersuit_timings", {})
	for obj in base:
		out[obj] = float(base[obj][0]) > 0.5
	if _toggle_layer.is_empty() or state < 0:
		return out
	var tree: Array = _toggle_layer.states[state].tree
	for n in tree:
		if n.clip != null and _toggles.has(n.clip):
			var tracks: Dictionary = _toggles[n.clip]
			var l: float = _all_clips.large.get(n.clip, {}).get("length", 0.0)
			for obj in tracks:
				var arr: Array = tracks[obj]
				var fi := clampi(int(clampf(time, 0.0, l) * 60.0), 0, arr.size() - 1)
				out[obj] = float(arr[fi]) > 0.5
	return out


## Destinos >= 30000 son nodos de entrada/salida de submáquinas (selectores): su primera transición
## que cumple las condiciones da el estado (Unity).
func _resolve(to: int, depth := 0) -> int:
	if to < 30000:
		return to
	var sels: Array = _layer.get("selectors", [])
	var i := to - 30000
	if i >= sels.size() or depth > 8:
		return -1
	for tr in sels[i].trans:
		var ok := true
		for c in tr.conds:
			if not _cond_ok(c):
				ok = false
				break
		if ok:
			return _resolve(int(tr.to), depth + 1)
	return -1


## Nombre corto de un clip (sin prefijos del FBX ni "mmim:"), para casar con los nombres de la vista.
static func short_name(n: String) -> String:
	var s := n.trim_prefix("mmim:")
	s = s.get_slice("|", s.get_slice_count("|") - 1)
	return s.replace("_mario_model_mg", "").replace("_small_model", "").replace(".001", "")


## Duración en segundos del fundido que el Animator usa al pasar de un estado cuyo clip es `from` a uno
## cuyo clip es `to` (transición directa o desde Any State); 0 si no hay transición entre ellos.
func xfade(from: String, to: String) -> float:
	var f := short_name(from)
	var t := short_name(to)
	var src := -1
	var dst := []
	for i in _layer.states.size():
		for n in _layer.states[i].tree:
			if n.clip == null:
				continue
			var sn := short_name(String(n.clip))
			if sn == f and src < 0:
				src = i
			if sn == t:
				dst.append(i)
	if dst.is_empty():
		return 0.0
	var lists := []
	if src >= 0:
		lists.append([_layer.states[src].trans, src])
	lists.append([_layer.any, src])
	for pair in lists:
		for tr in pair[0]:
			if int(tr.to) in dst:
				var d: float = tr.dur
				if not tr.fixed:
					d *= _length(pair[1]) if pair[1] >= 0 else 1.0
				return d
	return 0.0
