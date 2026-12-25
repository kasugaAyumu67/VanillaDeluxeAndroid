class_name PortLift
extends AnimatableBody2D
## Plataformas que se mueven por un camino fijo (gráficos del ROM, formato de nsmbhd.net/spritedb):
## - "updown": sprite 68 «Lift moving up and down» (`enemy/n_lift.nsbtx`, piezas L/M/R).
##   Largo 1 + (N11 mod 8) casillas, N9 casillas de recorrido, N7 sentido inicial, N5 más lenta.
## - "wall": sprite 298 «Stone wall moving left & right or up & down» (`enemy/puyo_lift.nsbtx`,
##   pinchos `enemy/I_TEST_toge*.nsbtx`). Bloque sólido de (N11+1)×(N10+1) casillas.
## Velocidades y esperas no medidas en el juego (aproximadas).

var mode := "updown"
var data := PackedByteArray()
## Solo para mode "generic" (kind "generic_platform"): ver _generic().
var params := {}
var size := Vector2(16, 16)
var _start := Vector2.ZERO
var _axis := Vector2.UP
var _dist := 0.0
var _speed := 1.0
var _t := 0.0          # recorrido hecho (px)
var _dir := 1.0
var _wait := 0
var _wait_start := 0
var _wait_end := 0
var _spikes := 0
var _shape := CollisionShape2D.new()


func _ready() -> void:
	collision_layer = 1
	collision_mask = 0
	sync_to_physics = true
	process_physics_priority = -5
	_start = position
	var n := func(i): return PortPlatUtil.nyb(data, i)
	var r := RectangleShape2D.new()
	match mode:
		"updown", "leftright":
			var tiles: int = 1 + (n.call(11) % 8)
			size = Vector2(tiles * 16, 16)
			_dist = n.call(9) * 16.0
			if mode == "updown":
				_axis = Vector2.UP if n.call(7) == 0 else Vector2.DOWN
			else:  # sprite 69: mismos campos que el 68 (aproximado)
				_axis = Vector2.RIGHT if n.call(7) == 0 else Vector2.LEFT
			_speed = 0.5 if (n.call(5) & 1) else 1.0
			_wait_start = 30
			_wait_end = 30
			r.size = Vector2(size.x, 8)
			_shape.one_way_collision = true
			_shape.position = Vector2(size.x / 2.0, 4)
			_build_lift(tiles)
		"wall":
			size = Vector2((n.call(11) + 1) * 16, (n.call(10) + 1) * 16)
			var horiz: bool = (n.call(4) & 1) == 1
			var v: int = PortPlatUtil.signed4(n.call(8))
			var mag: int = v + 8 if v < 0 else v
			if horiz:
				_axis = Vector2.LEFT if v < 0 else Vector2.RIGHT
			else:
				_axis = Vector2.DOWN if v < 0 else Vector2.UP
			_dist = mag * 16.0
			# MEDIDO (A08_1): los Dry Bones que van encima bajan a 0,5 px/f con N9 = 1.
			_speed = [0.25, 0.5, 1.0, 2.0][n.call(9) & 3]
			_wait_start = n.call(6) * 16
			_wait_end = n.call(7) * 16
			_wait = _wait_start
			_spikes = n.call(5)
			r.size = size
			_shape.position = size / 2.0
			_build_wall()
			# Se mueven solos. (La traza del original da su posición fija porque guarda la de aparición:
			# los Dry Bones de A08_1 encima de ellos sí suben y bajan 64-96 px, lo que mide su recorrido.)
		"generic":
			_generic(n, r)
	_shape.shape = r
	add_child(_shape)


## Plataforma configurable solo con datos (kind "generic_platform" en actor_registry.json):
##   tex        .nsbtx del ROM; pieces [L, M, R] (nombres de textura) o tile (una textura repetida)
##   width / width_nybble (+ width_add)    largo en casillas
##   axis       "x" | "y";  dist / dist_nybble   recorrido en casillas (0 = quieta)
##   dir_nybble nybble que, si vale 1, invierte el sentido inicial
##   speed (px/f), wait (fotogramas en cada extremo), solid (false = solo se pisa desde arriba)
func _generic(n: Callable, r: RectangleShape2D) -> void:
	var pr := params
	var tiles: int = int(pr.get("width", 1))
	if pr.has("width_nybble"):
		tiles = n.call(int(pr.width_nybble)) + int(pr.get("width_add", 1))
	tiles = maxi(tiles, 1)
	size = Vector2(tiles * 16, 16)
	var dist := float(pr.get("dist", 0))
	if pr.has("dist_nybble"):
		dist = n.call(int(pr.dist_nybble))
	_dist = dist * 16.0
	var flip: bool = pr.has("dir_nybble") and n.call(int(pr.dir_nybble)) == 1
	_axis = (Vector2.RIGHT if pr.get("axis", "y") == "x" else Vector2.UP) * (-1.0 if flip else 1.0)
	_speed = float(pr.get("speed", 1.0))
	_wait_start = int(pr.get("wait", 30))
	_wait_end = _wait_start
	if bool(pr.get("solid", false)):
		r.size = size
		_shape.position = size / 2.0
	else:
		r.size = Vector2(size.x, 8)
		_shape.one_way_collision = true
		_shape.position = Vector2(size.x / 2.0, 4)
	var t := PortPlatUtil.btx(String(pr.get("tex", "")))
	var pcs: Array = pr.get("pieces", [])
	for i in tiles:
		var key: String = String(pr.get("tile", ""))
		if pcs.size() == 3:
			key = pcs[1]
			if tiles > 1 and i == 0:
				key = pcs[0]
			elif tiles > 1 and i == tiles - 1:
				key = pcs[2]
		var tx: Texture2D = t.get(key, null)
		if tx == null and not t.is_empty() and key == "":
			tx = t.values()[0]
		if tx:
			var sp := Sprite2D.new()
			sp.texture = tx
			sp.centered = false
			sp.position = Vector2(i * 16, 0)
			sp.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
			add_child(sp)


func _build_lift(tiles: int) -> void:
	var t := PortPlatUtil.btx("/enemy/n_lift.nsbtx")
	for i in tiles:
		var key := "s_n_lift_M"
		if tiles > 1 and i == 0:
			key = "s_n_lift_L"
		elif tiles > 1 and i == tiles - 1:
			key = "s_n_lift_R"
		if t.has(key):
			var s := Sprite2D.new()
			s.texture = t[key]
			s.centered = false
			s.position = Vector2(i * 16, 0)
			s.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
			add_child(s)


func _build_wall() -> void:
	var tex := PortPlatUtil.first_tex("/enemy/puyo_lift.nsbtx")
	if tex:
		var s := Sprite2D.new()
		s.texture = tex
		s.centered = false
		s.region_enabled = true
		s.region_rect = Rect2(Vector2.ZERO, size)
		s.texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED
		s.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
		add_child(s)
	# Pinchos: 1 arriba, 2 abajo, 3 ambos, 4 derecha, 5 izquierda, 6 ambos lados.
	var sides := []
	match _spikes:
		1: sides = ["top"]
		2: sides = ["bottom"]
		3: sides = ["top", "bottom"]
		4: sides = ["right"]
		5: sides = ["left"]
		6: sides = ["left", "right"]
	var names := {"top": "/enemy/I_TEST_togeue.nsbtx", "bottom": "/enemy/I_TEST_togeshita.nsbtx",
		"left": "/enemy/I_TEST_toge_l.nsbtx", "right": "/enemy/I_TEST_toge_r.nsbtx"}
	for side in sides:
		var tx := PortPlatUtil.first_tex(names[side])
		if tx == null:
			continue
		var s := Sprite2D.new()
		s.texture = tx
		s.centered = false
		s.region_enabled = true
		s.texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED
		s.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
		var th := float(tx.get_height())
		var tw := float(tx.get_width())
		match side:
			"top":
				s.region_rect = Rect2(0, 0, size.x, th)
				s.position = Vector2(0, -th)
			"bottom":
				s.region_rect = Rect2(0, 0, size.x, th)
				s.position = Vector2(0, size.y)
			"left":
				s.region_rect = Rect2(0, 0, tw, size.y)
				s.position = Vector2(-tw, 0)
			"right":
				s.region_rect = Rect2(0, 0, tw, size.y)
				s.position = Vector2(size.x, 0)
		add_child(s)
		set_meta("spike_" + side, Rect2(s.position, s.region_rect.size))


func _physics_process(_delta: float) -> void:
	if _dist > 0.0 and mode in ["updown", "leftright"]:
		_ease_step()
	elif _dist > 0.0:
		if _wait > 0:
			_wait -= 1
		else:
			_t += _speed * _dir
			if _t >= _dist:
				_t = _dist
				_dir = -1.0
				_wait = _wait_end
			elif _t <= 0.0:
				_t = 0.0
				_dir = 1.0
				_wait = _wait_start
		position = _start + _axis * _t
	if _spikes != 0:
		_spike_hits()


## Sprites 68/69, MEDIDO en melonDS (A08_3): sin espera en los extremos; va a `_speed` y en los
## últimos `_speed`·16 px frena ×15/16 por fotograma hasta llegar; al girar arranca a `_speed`/4 y
## acelera ×17/16 por fotograma hasta `_speed`.
var _v := 0.0


func _ease_step() -> void:
	var left := (_dist - _t) if _dir > 0.0 else _t
	if _v <= 0.0:
		_v = _speed / 4.0
	elif left <= _v * 16.0:
		_v *= 15.0 / 16.0
	else:
		_v = minf(_v * 17.0 / 16.0, _speed)
	if left <= _v or _v < 0.05:
		_t = _dist if _dir > 0.0 else 0.0
		_dir = -_dir
		_v = 0.0
	else:
		_t += _v * _dir
	position = _start + _axis * _t


func _spike_hits() -> void:
	var m := PortPlatUtil.mario_of(self)
	if m == null or m.state == PortMario.State.DEAD:
		return
	var h: float = m.height()
	var mr := Rect2(m.global_position.x - 6.0, m.global_position.y - h, 12.0, h)
	for side in ["top", "bottom", "left", "right"]:
		if has_meta("spike_" + side):
			var r: Rect2 = get_meta("spike_" + side)
			r.position += global_position
			if r.grow(1.0).intersects(mr):
				m.damage()
				return


func debug_state() -> String:
	return "Lift(%s %s d%.0f t%.0f w%d %s)" % [mode, global_position.round(), _dist, _t, _wait, data.hex_encode()]
