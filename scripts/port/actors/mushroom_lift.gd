class_name PortMushroomLift
extends Node2D
## Plataformas champiñón (gráficos `enemy/I_kinoko_ashiba*` y tallos `enemy/I_kinoko_kuki*` del ROM).
## - "tilt": sprite 162 «Mushroom Platform lift (tilting and bobbing)». N6 balanceo/color,
##   N7 alto del tallo, N8 largo, N9 ángulo de inclinación, N10-11 velocidad.
## - "moving": sprite 174 «Mushroom Platform lift (Moving, tilting & bobbing)». N5 velocidad
##   horizontal, N6 color, N7 tallo, N8 ancho, N9 inclinación, N10 vaivén, N11 velocidad de giro.
## - "bouncy": sprite 244 «Bouncy Mushroom Platform». N8 ancho, N10 desplazamiento ±8 px.
## La inclinación sigue el peso de Mario; ángulos, velocidades y rebote son aproximados (no medidos).

var mode := "tilt"
var data := PackedByteArray()
var body := AnimatableBody2D.new()
var width := 64.0
var _max_angle := 0.0
var _tilt_speed := 0.0
var _bob := false
var _bob_t := 0.0
var _move_amp := 0.0
var _move_speed := 0.0
var _move_t := 0.0
var _base := Vector2.ZERO
var _squash := 0
var _was_on := false
var _cap: Node2D
var _stem: Sprite2D
var _stem_done := false
var _rot := 0.0


func _ready() -> void:
	var n := func(i): return PortPlatUtil.nyb(data, i)
	var cap_path := "/enemy/I_kinoko_ashiba.nsbtx"
	var stem_path := "/enemy/I_kinoko_kuki.nsbtx"
	var cap_w := 64.0
	var stalk := 0
	match mode:
		"tilt":
			if n.call(6) & 8:
				cap_path = "/enemy/I_kinoko_ashiba2.nsbtx"
			_bob = (n.call(6) & 2) != 0
			stalk = n.call(7)
			width = (3 + n.call(8) * 2) * 16.0
			_max_angle = deg_to_rad(n.call(9) * 3.0)
			_tilt_speed = deg_to_rad(maxf(1.0, n.call(10) * 16 + n.call(11)) * 0.1)
		"moving":
			if n.call(6) == 1:
				cap_path = "/enemy/I_kinoko_ashiba2.nsbtx"
			stalk = n.call(7)
			width = (3 + n.call(8) * 2) * 16.0
			_max_angle = deg_to_rad(n.call(9) * 3.0)
			_tilt_speed = deg_to_rad(maxf(1.0, n.call(11)) * 0.1)
			_bob = n.call(10) > 0
			_move_speed = n.call(5) * 0.125
			_move_amp = 4 * 16.0
		"bouncy":
			process_physics_priority = 20  # después de Mario, como el muelle
			# Ancho: nybble 9 (medido, A05_1: el Koopa rojo cruza dos champiñones con nybble 8
			# distinto y nybble 9 = 1, sin hueco entre ellos: los dos miden 96 px).
			if n.call(9) > 0:
				cap_path = "/enemy/I_kinoko_ashib_t.nsbtx"
				stem_path = "/enemy/I_kinoko_kuki_t.nsbtx"
				cap_w = 96.0
				width = 96.0
			else:
				cap_path = "/enemy/I_kinoko_ashib_s.nsbtx"
				stem_path = "/enemy/I_kinoko_kuki_s.nsbtx"
				# MEDIDO (melonDS, A05_1): con nybble 8 = 0 mide ~104 px ((364,38): Mario rebota de x 5792
				# a 5888 y cae en 5786 y 5896; centro 5840); con nybble 8 = 1, 64 px ((274,41): el
				# Goomba cae como en el original).
				width = 104.0 if n.call(8) == 0 else 64.0
			match n.call(10):
				1: position.x -= 8.0
				2: position.x += 8.0
			stalk = n.call(11)
	_base = position
	# Tallo: baja hasta el suelo por detrás del terreno.
	var st := PortPlatUtil.first_tex(stem_path)
	if st:
		var s := Sprite2D.new()
		s.texture = st
		s.centered = false
		s.region_enabled = true
		s.texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED
		s.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
		var sw := float(st.get_width())
		s.region_rect = Rect2(0, 0, sw, (stalk + 1) * 16.0)
		s.position = Vector2(-sw / 2.0, 12.0)
		s.z_index = -1
		add_child(s)
		_stem = s
	# Sombrero: extremos de 16 px del gráfico y el centro repetido.
	body.collision_layer = 1
	body.collision_mask = 0
	body.sync_to_physics = true
	add_child(body)
	_cap = Node2D.new()
	body.add_child(_cap)
	var ct := PortPlatUtil.first_tex(cap_path)
	if ct:
		var h := float(ct.get_height())
		var parts := [[Rect2(0, 0, 16, h), Vector2(-width / 2.0, 0), 16.0],
			[Rect2(16, 0, cap_w - 32.0, h), Vector2(-width / 2.0 + 16.0, 0), width - 32.0],
			[Rect2(cap_w - 16.0, 0, 16, h), Vector2(width / 2.0 - 16.0, 0), 16.0]]
		for p in parts:
			var s := Sprite2D.new()
			s.texture = PortPlatUtil.sub(ct, p[0])
			s.centered = false
			s.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
			s.position = p[1]
			s.scale.x = p[2] / (p[0] as Rect2).size.x
			_cap.add_child(s)
	var cs := CollisionShape2D.new()
	var r := RectangleShape2D.new()
	r.size = Vector2(width, 8)
	cs.shape = r
	cs.one_way_collision = true
	cs.position = Vector2(0, 4)
	body.add_child(cs)


## El tallo baja hasta el primer suelo sólido (si no hay, se queda con el alto de los datos).
func _fit_stem() -> void:
	_stem_done = true
	if _stem == null:
		return
	var from := global_position + Vector2(0, 20)
	var q := PhysicsRayQueryParameters2D.create(from, from + Vector2(0, 1024), 1)
	q.exclude = [body.get_rid()]
	var r := get_world_2d().direct_space_state.intersect_ray(q)
	if r:
		_stem.region_rect.size.y = maxf(_stem.region_rect.size.y, r.position.y - global_position.y - 12.0 + 8.0)


func _physics_process(_delta: float) -> void:
	if not _stem_done:
		_fit_stem()
	var m := PortPlatUtil.mario_of(self)
	var on := PortPlatUtil.stands_on(m, body)
	if mode == "bouncy":
		_bouncy(m, on)
		return
	var target := 0.0
	if on and _max_angle > 0.0:
		var k := clampf((m.global_position.x - body.global_position.x) / (width / 2.0), -1.0, 1.0)
		target = k * _max_angle
	_rot = move_toward(_rot, target, _tilt_speed)
	var off := Vector2.ZERO
	if _bob:
		_bob_t += 1.0
		off.y = sin(_bob_t * TAU / 128.0) * 4.0
	if _move_speed > 0.0:
		_move_t += _move_speed
		off.x = sin(_move_t / _move_amp) * _move_amp
	body.transform = Transform2D(_rot, off)


func _bouncy(m: PortMario, on: bool) -> void:
	if on and not _was_on:
		_squash = 8
	if _squash > 0:
		_squash -= 1
		_cap.scale = Vector2(1.0 + 0.1 * sin(_squash * PI / 8.0), 1.0 - 0.2 * sin(_squash * PI / 8.0))
		if _squash == 0 and on:
			# Rebote: más alto con el botón de salto pulsado.
			var hold := Input.is_action_pressed("jump") and m.input_enabled
			m.stomp_bounce()
			m.velocity.y = -(5.0 if hold else 4.0) * PortMario.F
			m.global_position.y -= 2.0
			PortSound.se("SE_PLY_JUMPDAI")
	else:
		_cap.scale = Vector2.ONE
	_was_on = on
