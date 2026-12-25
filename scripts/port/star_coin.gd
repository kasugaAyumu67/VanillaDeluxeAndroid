class_name PortStarCoin
extends Area2D
## Moneda estrella (sprite 235): modelo original `enemy/coin.nsbmd`, girando.

signal collected(index: int)

var index := 0
var _view: PortNitroSprite


func _ready() -> void:
	collision_layer = 0
	collision_mask = 2
	var cs := CollisionShape2D.new()
	var r := CircleShape2D.new()
	r.radius = 14.0
	cs.shape = r
	cs.position = Vector2(0, -16)
	add_child(cs)
	var m := RomStore.get_model("/enemy/coin.nsbmd")
	if m:
		_view = PortNitroSprite.new()
		_view.setup(m, null)
		_view.yaw = 0.0
		add_child(_view)
	body_entered.connect(func(b):
		if b is PortMario:
			collected.emit(index)
			queue_free())


func _process(delta: float) -> void:
	if _view:
		_view.yaw += delta * 3.0
