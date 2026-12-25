class_name PortScaleLift
extends Node2D
## Sprite 76 «Scale lift» (balanza): dos plataformas colgadas de una polea; la que pisa Mario baja y
## la otra sube. N9/N10: cuerda izquierda/derecha (casillas), N11: distancia entre plataformas.
## Gráficos del ROM: `enemy/n_lift.nsbtx` (plataformas y cuerda) y `enemy/s_pulley.nsbmd` (polea).
## Velocidades aproximadas (no medidas). Sin la rotura de cuerdas del original.

const PLAT_TILES := 3

var data := PackedByteArray()
var _plats: Array[AnimatableBody2D] = []
var _rope := [0.0, 0.0]
var _x := [0.0, 0.0]
var _v := 0.0
var _total := 0.0
var _line: Texture2D
var _pulley: Texture2D
var _ropes: Array[Sprite2D] = []


func _ready() -> void:
	var n := func(i): return PortPlatUtil.nyb(data, i)
	_rope = [maxf(1.0, n.call(9)) * 16.0, maxf(1.0, n.call(10)) * 16.0]
	_total = _rope[0] + _rope[1]
	var half := PLAT_TILES * 8.0
	_x = [half, half + maxf(4.0, n.call(11)) * 16.0]
	var lt := PortPlatUtil.btx("/enemy/n_lift_line.nsbtx")
	_line = lt.values()[0] if not lt.is_empty() else null
	_pulley = PortPlatUtil.first_tex("/enemy/s_pulley.nsbmd")
	# Cuerda horizontal entre las dos poleas.
	if _line:
		var top := _strip(Vector2(_x[0], 0), Vector2(_x[1] - _x[0], 8), true)
		add_child(top)
	for i in 2:
		if _line:
			var r := _strip(Vector2(_x[i] - 4.0, 0), Vector2(8, 8), false)
			add_child(r)
			_ropes.append(r)
		if _pulley:
			var p := Sprite2D.new()
			p.texture = _pulley
			p.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
			p.position = Vector2(_x[i], 4)
			p.z_index = 1
			add_child(p)
		var b := AnimatableBody2D.new()
		b.collision_layer = 1
		b.collision_mask = 0
		b.sync_to_physics = true
		var cs := CollisionShape2D.new()
		var rs := RectangleShape2D.new()
		rs.size = Vector2(PLAT_TILES * 16, 8)
		cs.shape = rs
		cs.one_way_collision = true
		cs.position = Vector2(0, 4)
		b.add_child(cs)
		var t := PortPlatUtil.btx("/enemy/n_lift.nsbtx")
		for k in PLAT_TILES:
			var key := "s_n_lift_L" if k == 0 else ("s_n_lift_R" if k == PLAT_TILES - 1 else "s_n_lift_M")
			if t.has(key):
				var s := Sprite2D.new()
				s.texture = t[key]
				s.centered = false
				s.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
				s.position = Vector2(-half + k * 16, 0)
				b.add_child(s)
		add_child(b)
		_plats.append(b)
	_place()


func _strip(pos: Vector2, sz: Vector2, horizontal: bool) -> Sprite2D:
	var s := Sprite2D.new()
	s.texture = _line
	s.centered = false
	s.region_enabled = true
	s.texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED
	s.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	s.region_rect = Rect2(Vector2.ZERO, sz)
	s.position = pos
	if horizontal:
		s.region_rect = Rect2(0, 0, 8, sz.x)
		s.rotation = -PI / 2.0
		s.position = pos + Vector2(0, 8)
	s.z_index = -1
	return s


func _place() -> void:
	for i in 2:
		_plats[i].position = Vector2(_x[i], 8.0 + _rope[i])
		if i < _ropes.size():
			_ropes[i].region_rect = Rect2(0, 0, 8, _rope[i])
			_ropes[i].position = Vector2(_x[i] - 4.0, 8.0)


func _physics_process(_delta: float) -> void:
	var m := PortPlatUtil.mario_of(self)
	var w := 0.0
	if PortPlatUtil.stands_on(m, _plats[0]):
		w = 1.0
	elif PortPlatUtil.stands_on(m, _plats[1]):
		w = -1.0
	if w != 0.0:
		_v = clampf(_v + w * 0.0625, -2.0, 2.0)
	else:
		_v = move_toward(_v, 0.0, 0.0625)
	if _v != 0.0:
		var a := clampf(_rope[0] + _v, 8.0, _total - 8.0)
		if a != _rope[0] + _v:
			_v = 0.0
		elif int(Engine.get_physics_frames()) % 16 == 0:
			PortSound.se("SE_OBJ_LIFT_TENBIN")
		_rope = [a, _total - a]
		_place()
