class_name PortJumpSpring
extends StaticBody2D
## Muelle de salto (sprite 95). Medido en A03_1 (tools/emu):
## - Plataforma: Mario se posa 16 px sobre el suelo y el muelle se hunde 1 px/f durante 5
##   fotogramas y 0,826 el sexto (5,826 px en total). Caer encima no rebota.
## - Pulsando salto encima: ver PortMario.spring_jump (sube 29,0625 px ese fotograma).
## Gráfico: modelo `enemy/spin_obj.nsbmd`. Pendiente: variante con byte 3 = 0x18, cogerlo.

const HALF_W := 12.0
const TOP := 16.0
const SINK := [1.0, 1.0, 1.0, 1.0, 1.0, 0.826]

var _shape := CollisionShape2D.new()
var _sink := 0
var _view: PortNitroSprite
var _on := false


func _ready() -> void:
	process_physics_priority = 20  # después de Mario
	collision_layer = 1
	var r := RectangleShape2D.new()
	r.size = Vector2(HALF_W * 2.0, 4.0)
	_shape.shape = r
	_shape.one_way_collision = true
	_shape.position = Vector2(0, -TOP + 2.0)
	add_child(_shape)
	var m := RomStore.get_model("/enemy/spin_obj.nsbmd")
	if m:
		_view = PortNitroSprite.new()
		_view.setup(m, null)
		_view.yaw = 0.0
		add_child(_view)


func _top() -> float:
	return global_position.y - TOP + _depth()


func _depth() -> float:
	var d := 0.0
	for i in mini(_sink, SINK.size()):
		d += SINK[i]
	return d


func _physics_process(_delta: float) -> void:
	var w := get_parent()
	var m = w.get("mario") if w else null
	if m == null or not is_instance_valid(m):
		return
	var standing: bool = m.is_on_floor() and absf(m.global_position.x - global_position.x) <= HALF_W \
		and absf(m.global_position.y - _top()) < 1.5
	if _on and m.input_enabled and Input.is_action_just_pressed("jump") and m.state == PortMario.State.NORMAL:
		# Se estira: el muelle vuelve arriba y Mario sale despedido.
		var top := _top()
		_sink = 0
		_on = false
		m.spring_jump(top - 29.0625)
		_sync()
		return
	_on = standing
	if standing:
		if _sink < SINK.size():
			_sink += 1
			m.global_position.y = _top()
	elif _sink > 0 and not standing:
		_sink = 0
	_sync()


func _sync() -> void:
	_shape.position.y = -TOP + 2.0 + _depth()
	if _view:
		_view.scale.y = 1.0 - _depth() / 40.0
