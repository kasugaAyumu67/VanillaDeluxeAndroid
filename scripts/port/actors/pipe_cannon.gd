class_name PortPipeCannon
extends Node2D
## Sprite 189 «Pipe Cannon»: tubería del nivel que dispara a Mario al entrar por arriba.
## N11: 0 lejos a la derecha, 1 lejos a la izquierda, 2 medio a la derecha, 3 medio a la izquierda,
## 4 recto hacia arriba, 5 muy lejos a la derecha. La tubería es la del tileset (sin gráfico propio);
## las velocidades de salida son aproximadas (no medidas).

const SHOTS := {0: Vector2(3.0, -6.0), 1: Vector2(-3.0, -6.0), 2: Vector2(2.0, -5.5),
	3: Vector2(-2.0, -5.5), 4: Vector2(0.0, -7.0), 5: Vector2(4.0, -6.5)}

var data := PackedByteArray()
var active := true  # solo con una tubería del tileset en su sitio
var _busy := false
var _cool := 0


func _physics_process(_delta: float) -> void:
	if _cool > 0:
		_cool -= 1
		return
	if _busy or not active:
		return
	var m := PortPlatUtil.mario_of(self)
	if m == null or m.state != PortMario.State.NORMAL:
		return
	var d := m.global_position - global_position
	# Boca de la tubería: 32 px de ancho; entra al caer dentro o al agacharse encima.
	if absf(d.x) <= 10.0 and d.y >= -2.0 and d.y <= 6.0 and m.velocity.y >= 0.0:
		_shoot(m)


func _shoot(m: PortMario) -> void:
	_busy = true
	PortSound.se("SE_PLY_DOKAN_IN_OUT")
	m.input_enabled = false
	m.set_physics_process(false)
	if m.view:
		m.view.modulate.a = 0.0  # la vista fija su `visible` cada fotograma
	for i in 30:
		await get_tree().physics_frame
	if not is_instance_valid(m):
		return
	var v: Vector2 = SHOTS.get(PortPlatUtil.nyb(data, 11), SHOTS[4])
	m.global_position = global_position + Vector2(0, -8)
	m.velocity = v * PortMario.F
	if m.view:
		m.view.modulate.a = 1.0
	m.set_physics_process(true)
	m.input_enabled = true
	PortSound.se("SE_PLY_CANNON_SHOT")
	_busy = false
	_cool = 60
