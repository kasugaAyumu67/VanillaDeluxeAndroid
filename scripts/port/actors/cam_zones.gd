class_name PortCamZones
extends Node
## Controladores de cámara del nivel (sprites invisibles). Los sprites se apuntan aquí al crearse y,
## en el primer fotograma (ya con la cámara y Mario), se emparejan y se instalan en PortCamera.
##   198/199  parada del scroll vertical en el aire (izquierda/derecha; tipo, ID y margen)
##   195/196  límite pegado al fondo (izquierda/derecha; tipo, margen, muerte bajo el límite)
##   276      tope lateral de cámara y Mario (dirección y altura en casillas hacia arriba)
##   280      desplazamiento horizontal de la cámara
##   218      autoscroll por un camino del nivel
## Formato de datos: los nybbles son los de la Sprite DB de NSMBHD (PortActors.nybble).

var marks: Array = []   # {type, cell, data}
var _done := false
var _scroll: Dictionary = {}   # autoscroll activo: {nodes, i, x}


static func of(world: Node) -> PortCamZones:
	var z = world.get_meta("cam_zones") if world.has_meta("cam_zones") else null
	if z == null:
		z = PortCamZones.new()
		z.name = "CamZones"
		world.add_child(z)
		world.set_meta("cam_zones", z)
	return z


func _physics_process(_d: float) -> void:
	var w := get_parent()
	if not _done:
		if w.get("camera") == null or w.get("mario") == null or not w.camera.is_inside_tree():
			return
		_done = true
		_install(w.camera, w)
	if not _scroll.is_empty():
		_step_scroll(w)


func _install(cam: PortCamera, w: Node) -> void:
	var T := 16.0
	for s in marks:
		var x: float = s.cell.x * T
		var y: float = s.cell.y * T
		match int(s.type):
			198, 195:
				# Pareja: el 199/196 más cercano a la derecha con el mismo tipo (e ID en 198/199).
				var right_type := 199 if s.type == 198 else 196
				var best = null
				for r in marks:
					if r.type != right_type or r.cell.x < s.cell.x:
						continue
					if PortActors.nybble(r.data, 4) != _n(s, 4):
						continue
					if s.type == 198 and PortActors.nybble(r.data, 9) != _n(s, 9):
						continue
					if best == null or r.cell.x < best.cell.x or (r.cell.x == best.cell.x and r.cell.y == s.cell.y):
						best = r
				var x1: float = (best.cell.x + 1) * T if best != null else float(cam.limit_right)
				var shift := _n(s, 10) * 16 + _n(s, 11)
				if s.type == 198:
					cam.air_stops.append({"x0": x, "x1": x1, "type": _n(s, 4), "line": y - shift})
				else:
					cam.sticks.append({"x0": x, "x1": x1, "type": _n(s, 4), "line": y + shift, "death": _n(s, 8) & 1 == 1})
			276:
				var h := _n(s, 9) * 16 + _n(s, 10)
				var dir := _n(s, 11)
				cam.stops.append({"x": x if dir == 0 else x, "dir": dir, "y0": y - h * T, "y1": y + T})
			280:
				var px := _n(s, 10) * 16 + _n(s, 11)
				if px >= 128:
					px -= 256
				cam.offsets.append({"x": x, "y0": y, "y1": y + _n(s, 6) * 16 + _n(s, 7), "full": _n(s, 8) * 16 + _n(s, 9), "px": px})
			218:
				_setup_scroll(s, w)


## Autoscroll: el sprite elige camino (nybbles 10-11), nodo inicial (4-5) y si vale al empezar el
## nivel (7 = 2) o desde el punto intermedio (7 = 0); 6 & 8 = los dos. Solo el sentido horizontal.
static func _n(s: Dictionary, i: int) -> int:
	return PortActors.nybble(s.data, i)


func _setup_scroll(s: Dictionary, w: Node) -> void:
	var path_id := PortActors.nybble(s.data, 10) * 16 + PortActors.nybble(s.data, 11)
	var from := PortActors.nybble(s.data, 7)
	var both := PortActors.nybble(s.data, 6) & 8 != 0
	var at_mid: bool = w.checkpoint != Vector2.ZERO
	if not both and ((from == 2 and at_mid) or (from == 0 and not at_mid) or from == 1):
		return
	var paths: Dictionary = w.data.get("paths", {})
	if not paths.has(path_id) or paths[path_id].size() < 2:
		return
	var nodes: Array = paths[path_id]
	var i := mini(PortActors.nybble(s.data, 4) * 16 + PortActors.nybble(s.data, 5), nodes.size() - 2)
	# Empieza cuando la cámara normal llega al primer nodo (así se ve el principio de la zona, con
	# el cartel de A06_2; aproximado).
	_scroll = {"nodes": nodes, "i": i, "x": nodes[i].pos.x, "on": false}
	# MEDIDO (melonDS, A06_2 entrada 1): al llegar por una tubería a mitad de la zona el
	# desplazamiento sigue desde donde está Mario (no lo arrastra al principio del camino).
	var m = w.get("mario")
	if w.get("entry") != null and int(w.entry) >= 0 and m and m.global_position.x > nodes[i].pos.x:
		var x: float = m.global_position.x
		if x >= nodes[nodes.size() - 1].pos.x:   # pasado el final del camino: ya no se desplaza
			_scroll.i = nodes.size() - 1
			_scroll.x = nodes[nodes.size() - 1].pos.x
			_scroll.on = true
		for k in range(i, nodes.size() - 1):
			if nodes[k + 1].pos.x > x:
				_scroll.i = k
				_scroll.x = clampf(x, nodes[k].pos.x, nodes[k + 1].pos.x)
				_scroll.on = true
				break


func _step_scroll(w: Node) -> void:
	var cam: PortCamera = w.camera
	var m: PortMario = w.mario
	if m == null or m.state == PortMario.State.DEAD or m.state == PortMario.State.GOAL:
		return
	if not _scroll.on:
		if cam.ds_left() + PortCamera.DS_WIDTH / 2.0 < _scroll.x:
			return
		_scroll.on = true
	var nodes: Array = _scroll.nodes
	var i: int = _scroll.i
	if i < nodes.size() - 1:
		var spd: float = nodes[i].speed / 4096.0
		var to: float = nodes[i + 1].pos.x
		_scroll.x = move_toward(_scroll.x, to, spd)
		if _scroll.x == to:
			_scroll.i = i + 1
	cam.autoscroll_x = _scroll.x
	# La pantalla de la DS empuja a Mario y no le deja salir por delante.
	var left := cam.ds_left()
	if m.global_position.x < left + 8.0:
		m.global_position.x = left + 8.0
		m.velocity.x = maxf(m.velocity.x, 0.0)
	elif m.global_position.x > left + PortCamera.DS_WIDTH - 8.0:
		m.global_position.x = left + PortCamera.DS_WIDTH - 8.0
		m.velocity.x = minf(m.velocity.x, 0.0)
