class_name PortTrampoline
extends StaticBody2D
## Sprite 33 «Trampoline (portable springboard)», modelo `enemy/jump_step.nsbmd` (16×16).
## Al caer encima se encoge y lanza a Mario; con salto pulsado sube 6 casillas (nsmbhd: «small
## version bounces up 6 tiles»), sin pulsar da un bote corto. Velocidad derivada de esa altura con
## la gravedad del port (no medida); no se puede coger ni llevar (pendiente).

const HALF_W := 8.0
const TOP := 16.0
const SQUASH := 6

var _view: PortNitroSprite
var _shape := CollisionShape2D.new()
var _sq := 0
var _was := false


func _ready() -> void:
	process_physics_priority = 20  # después de Mario
	collision_layer = 1
	collision_mask = 0
	var r := RectangleShape2D.new()
	r.size = Vector2(HALF_W * 2.0, 4.0)
	_shape.shape = r
	_shape.one_way_collision = true
	_shape.position = Vector2(0, -TOP + 2.0)
	add_child(_shape)
	var m := RomStore.get_model("/enemy/jump_step.nsbmd")
	if m:
		_view = PortNitroSprite.new()
		_view.setup(m, null)
		_view.yaw = 0.0
		add_child(_view)


func _physics_process(_delta: float) -> void:
	var m := PortPlatUtil.mario_of(self)
	var on := PortPlatUtil.stands_on(m, self)
	if on and not _was:
		_sq = SQUASH
	if _sq > 0 and on:
		_sq -= 1
		var depth := 6.0 * sin((1.0 - float(_sq) / SQUASH) * PI)
		_set_depth(depth)
		m.global_position.y = global_position.y - TOP + depth
		if _sq == 0:
			_set_depth(0.0)
			var hold := Input.is_action_pressed("jump") and m.input_enabled
			# Rebote con las reglas de gravedad del salto (como el rebote de un pisotón): 4,15 px/f
			# con salto pulsado suben 6 casillas (96 px); sin pulsar, 4,0 px/f dan un bote corto.
			m.stomp_bounce()
			m.global_position.y -= 2.0
			# 4,25: Trampoline.jumpBoostVelocities[0] del original (NSMB-Code-Reference); sin pulsar,
			# 4,0 sigue siendo aproximado.
			m.velocity.y = -(4.25 if hold else 4.0) * PortMario.F
			PortSound.se("SE_OBJ_TRAMPOLINE_JUMP2" if hold else "SE_OBJ_TRAMPOLINE_JUMP")
	elif not on:
		_sq = 0
		_set_depth(0.0)
	_was = on


func _set_depth(d: float) -> void:
	_shape.position.y = -TOP + 2.0 + d
	if _view:
		_view.scale.y = 1.0 - d / TOP
