class_name PortWarpCannon
extends StaticBody2D
## Sprite 128 «Warp Cannon»: cañón (modelo del ROM `enemy/w_cannon.nsbmd`) que dispara a Mario a
## otro mundo (N4: 0 el actual, 1-8 mundo 1-8). El port no tiene mapa de mundos: tras el disparo
## el nivel termina como superado. Se entra cayendo en la boca del cañón (arriba); la caja y el cañón
## son sólidos (medidas tomadas de la imagen del modelo, aproximadas). Tiempos aproximados.

const BOX := Rect2(-32, -56, 64, 56)
const BARREL := Rect2(-20, -108, 40, 52)

var data := PackedByteArray()
var _view: PortNitroSprite
var _done := false


func _ready() -> void:
	collision_layer = 1
	collision_mask = 0
	for r in [BOX, BARREL]:
		var cs := CollisionShape2D.new()
		var rs := RectangleShape2D.new()
		rs.size = r.size
		cs.shape = rs
		cs.position = r.get_center()
		add_child(cs)
	var m := RomStore.get_model("/enemy/w_cannon.nsbmd")
	if m:
		_view = PortNitroSprite.new()
		_view.setup(m, null)
		_view.yaw = 0.0
		add_child(_view)


func _physics_process(_delta: float) -> void:
	if _done:
		return
	var m := PortPlatUtil.mario_of(self)
	if m == null or m.state != PortMario.State.NORMAL:
		return
	var d := m.global_position - global_position
	if absf(d.x) <= 14.0 and absf(d.y - BARREL.position.y) <= 2.0 and PortPlatUtil.stands_on(m, self):
		_fire(m)


func _fire(m: PortMario) -> void:
	_done = true
	m.input_enabled = false
	m.set_physics_process(false)
	m.velocity = Vector2.ZERO
	if m.view:
		m.view.modulate.a = 0.0  # la vista fija su `visible` cada fotograma
	PortSound.se("SE_PLY_CANNON_READY")
	for i in 60:
		await get_tree().physics_frame
	PortSound.se("SE_PLY_CANNON_SHOT")
	var w := get_parent()
	if w and w.has_method("_end_level"):
		w._end_level()
