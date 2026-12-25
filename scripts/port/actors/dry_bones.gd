class_name PortDryBones
extends PortEnemy
## Dry Bones (sprite 53) y Super Dry Bones (sprite 193, el grande).
## Gráficos: `enemy/karon_body.nsbmd` con `enemy/karon_head.nsbmd` unida al hueso "head";
## animaciones `karon_walk`, `karon_down`, `karon_revive` (karon.nsbca). Sonidos SE_EMY_KALON
## (se desmorona) y SE_EMY_KALON_REVIVAL (se rearma).
## Comportamiento (APROXIMADO salvo donde se indica; no medido en melonDS):
## - Anda a 0,5 px/f y se da la vuelta en los bordes y contra las paredes.
## - Pisotón o golpe de trasero: se desmorona (+puntos de pisotón), queda en el suelo y se rearma a
##   los ~4 s (Super Dry Bones: según Super Mario Wiki el pisotón solo lo aturde un segundo; solo el
##   golpe de trasero lo desmorona, se rearma a los ~5 s y Mini Mario no puede desmontarlo).
## - Inmune a la bola de fuego (Super Mario Wiki): aquí los proyectiles le pasan a través.
## - La estrella, Mega Mario y un caparazón pateado lo derriban.
## - Escala del Super Dry Bones: ×2 (a ojo; el tamaño exacto no está medido).

const WALK := 0.5
const GRAV := 0.1875
const DOWN_TIME := 231  # medido en melonDS: pisotón → SE_EMY_KALON_REVIVAL
const BIG_DOWN_TIME := 300
const STUN_TIME := 60
## Medido en melonDS (contador de animación del actor, +0x488): todas sus animaciones avanzan 0,5 cuadros por fotograma.
const ANIM_RATE := 0.5
var big := false
var _state := 0  # 0 andar, 1 desmoronado, 2 rearmándose, 3 aturdido (grande)
var _st := 0
var _shape := CollisionShape2D.new()


func _setup() -> void:
	projectile_immune = true
	collision_mask = 1
	floor_snap_length = 3.5
	floor_max_angle = deg_to_rad(50)
	var k := 2.0 if big else 1.0
	var r := RectangleShape2D.new()
	r.size = Vector2(10, 12) * k
	_shape.shape = r
	_shape.position = Vector2(0, -6 * k)
	add_child(_shape)
	# Caja de daño del original (NSMB-Code-Reference, DryBones.acConfig): 16×16 (Dry Bones) y
	# 24×28 (Super Dry Bones), apoyadas en los pies.
	hit_box = Rect2(-12, -28, 24, 28) if big else Rect2(-8, -16, 16, 16)
	view = add_model("/enemy/karon_body.nsbmd", "/enemy/karon.nsbca", "karon_walk", k,
		[["/enemy/karon_head.nsbmd", "head"]], 8.0, true)
	if view:
		view.position.y = 0.0
		view.speed = ANIM_RATE


func _on_activate() -> void:
	if view:
		view.set_facing(dir)


func current_hit_box() -> Rect2:
	if _state == 1 or _state == 2:
		return Rect2()  # desmoronado: no hace daño
	return hit_box


func _step() -> void:
	_st += 1
	match _state:
		0:
			velocity.x = dir * WALK * F
			if is_on_floor() and not _ground_ahead_db():
				dir = -dir
				velocity.x = dir * WALK * F
				view.set_facing(dir)
		1:
			velocity.x = 0.0
			if _st >= (BIG_DOWN_TIME if big else DOWN_TIME):
				_state = 2
				_st = 0
				PortSound.se("SE_EMY_KALON_REVIVAL")
				if view:
					view.play("karon_revive", false, ANIM_RATE)
		2:
			velocity.x = 0.0
			if _st >= 140:  # medido: karon_revive dura 140 f (70 cuadros a 0,5)
				_state = 0
				_st = 0
				var m := mario()
				if m:
					dir = 1 if m.global_position.x > global_position.x else -1
				if view:
					view.play("karon_walk", true, ANIM_RATE)
					view.set_facing(dir)
		3:
			velocity.x = 0.0
			if view:
				view.position.x = 1.0 if (_st / 3) % 2 == 0 else -1.0
			if _st >= STUN_TIME:
				_state = 0
				_st = 0
				if view:
					view.position.x = 0.0
	velocity.y = minf(velocity.y + GRAV * F, 4.0 * F)
	move_and_slide()
	if _state == 0 and is_on_wall():
		dir = -dir
		if view:
			view.set_facing(dir)
	if global_position.y > 2000.0:
		queue_free()
	_shell_hits()


func _ground_ahead_db() -> bool:
	var p := global_position + Vector2(dir * (6.0 * (2.0 if big else 1.0)), -2.0)
	return ground_below(p, 12.0) < INF


## Un caparazón pateado (PortWalker) lo derriba.
func _shell_hits() -> void:
	var me := Rect2(global_position + hit_box.position, hit_box.size)
	for e in get_tree().get_nodes_in_group("enemies"):
		if e is PortWalker and not (e is PortEnemy) and e.mode == PortWalker.Mode.SHELL_MOVING:
			if me.intersects(Rect2(e.global_position.x - 6.0, e.global_position.y - 16.0, 12.0, 16.0)):
				_award(200)
				PortSound.se("SE_EMY_KAME_HIT_1")
				defeat(int(signf(global_position.x - e.global_position.x)))
				return


func _collapse() -> void:
	_state = 1
	_st = 0
	PortSound.se("SE_EMY_KALON")
	if view:
		view.play("karon_down", false, ANIM_RATE)
		view.position.x = 0.0


func _stomped(m: PortMario) -> void:
	m.stomp_bounce()
	if _state != 0 and _state != 3:
		return
	_award(m.stomp_points())
	if big:
		_state = 3
		_st = 0
		PortSound.se("SE_EMY_KAME_FUMU")
	else:
		PortSound.se("SE_EMY_KURIBO_FUMU")  # medido en melonDS: FUMU + KALON
		_collapse()


func _pound(m: PortMario) -> bool:
	if _state == 1 or _state == 2:
		return true
	if big and m.mini:
		_stomped(m)
		return true
	m.stomp_bounce()
	_award(m.stomp_points())
	_collapse()
	return true


func _on_defeat() -> void:
	_shape.set_deferred("disabled", true)
	collision_mask = 0


func debug_state() -> String:
	return "%s(st%d %s)" % ["SuperDryBones" if big else "DryBones", _state, global_position.round()]
