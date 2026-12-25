class_name PortBulletBill
extends PortEnemy
## Bala de Bill (objectID 27), disparada por PortBillBlaster. Modelo /enemy/killer.nsbmd.
## MEDIDO (NSMB-Code-Reference + ROM, tools/refconst.py bulletbill): velocitiesX ±1,0 px/f,
## rotationsY ±90° según el sentido.
## MEDIDO (tools/emu/observar.py B09_2, Mario quieto en 700/850/860): sigue a la cámara
## (followCameraFlag): nace a 40 px fuera del borde de la pantalla y se retira a 65 px del
## borde contrario. Inmune a bolas de fuego; se puede pisar; la estrella la derriba.
## APROXIMADO: caja de contacto 16×14 y la caída al pisarla (la de PortEnemy).

const SPEED := 1.0
const SPAWN_OUT := 40.0
const DESPAWN_OUT := 65.0


func _setup() -> void:
	stompable = true
	projectile_immune = true
	uses_spawn_window = false
	hit_box = Rect2(-8, -7, 16, 14)
	view = add_model("/enemy/killer.nsbmd", "", "")
	if view:
		view.position.y = -view._min_y
		view.yaw = PI / 2.0 * dir


func launch(d: int) -> void:
	dir = d
	if view:
		view.yaw = PI / 2.0 * dir
	# MEDIDO: nace siempre a 40 px del borde de la pantalla por el que entra (Mario en 700/850/860
	# → bala en 868/1018/1028 con el cañón en 1016), aunque el cañón esté más lejos o más cerca.
	var l := cam_left()
	if is_finite(l):
		position.x = l - SPAWN_OUT if dir > 0 else l + 256.0 + SPAWN_OUT


func _step() -> void:
	position.x += SPEED * dir
	var l := cam_left()
	if position.x < l - DESPAWN_OUT or position.x > l + 256.0 + DESPAWN_OUT:
		queue_free()
