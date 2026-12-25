class_name PortBowserJr
extends PortEnemy
## Bowser Jr., jefe de la torre (sprite 220). Modelo `enemy/koopa_jr.nsbmd` con las animaciones de
## `enemy/koopajr.nsbca` (ready, run, jump_st/1/2/ed, damage, guard, lose_1, lose_2) y sus sonidos
## del ROM (SE_EMY_KPJR_*). Música BGM_KUPPAJR durante el combate.
## Datos (spritedb de NSMBHD): nibble 10 (byte 2 alto) = comportamiento (2 normal, 1 normal que
## salta, 0/3 con máscara); nibble 9 (byte 3 bajo) = progresión de velocidad (0 lento-lento-medio,
## 1 lento-medio-medio, 2 lento-medio-rápido).
## Combate (versión básica jugable, APROXIMADA: patrón y tiempos no medidos en el original):
## - Cuando Mario entra en la sala: `ready`, espera, salto en el sitio y corre (ver SPEEDS, medido);
##   medio 1, rápido 1,25); si Mario queda más de 16 px detrás, se gira a los 20 f. Los tipos "que saltan" saltan cada
##   ~2 s (vy −4,5).
## - Pisotón: −1 vida (tiene 3); se mete en el caparazón y patina 3 s a 2 px/f rebotando en las
##   paredes (tocarlo hace daño; pisarlo solo rebota). Luego sale y sigue con la velocidad siguiente.
## - Al tercer pisotón: `lose_1`/`lose_2` y fin del nivel (BGM_BOSS_CLEAR).
## - Proyectiles: no le hacen nada (sin medir cuántas bolas de fuego aguanta en el original).
## Máscara (comportamiento 0/3): no se usa en el mundo 1; se juega como el normal.

const GRAV := 0.1875
## MEDIDO (melonDS, A07_2, progresión 0): espera 22 f, salta en el sitio (vy −2,8875, g 0,1875),
## al caer corre en el sentido en que miraba (izquierda) acelerando 0,125 px/f², a los ~8 f con Mario
## detrás derrapa (−1/64 px/f²) y se gira, y corre hacia Mario a 1,0 px/f. APROXIMADO: velocidades
## medio y rápido (misma proporción que antes: ×4/3).
const SPEEDS := [[1.0, 1.0, 1.333], [1.0, 1.333, 1.333], [1.0, 1.333, 1.667]]
const RUN_ACC := 0.125
const SKID := 1.0 / 64.0
const READY_WAIT := 22
const READY_VY := -2.8875
const TURN_DELAY := 8
const SHELL_VX := 2.0
const SHELL_TIME := 180
const LIVES := 3
var behaviour := 2
var progression := 0
var hits := 0
var _state := 0  # 0 espera, 1 ready, 2 corre, 3 daño, 4 caparazón, 5 sale, 6 vencido
var _st := 0
var _jump_t := 0
var _turn_t := 0
var _vx := 0.0
var _shape := CollisionShape2D.new()
var _started := false


func setup(data: PackedByteArray) -> void:
	behaviour = data[2] >> 4
	progression = clampi(data[3] & 15, 0, 2)


func _setup() -> void:
	add_to_group("boss")
	projectile_immune = true
	uses_spawn_window = false
	collision_mask = 1
	var r := RectangleShape2D.new()
	r.size = Vector2(24, 30)
	_shape.shape = r
	_shape.position = Vector2(0, -15)
	add_child(_shape)
	hit_box = Rect2(-13, -34, 26, 34)
	view = add_model("/enemy/koopa_jr.nsbmd", "/enemy/koopajr.nsbca", "wait")
	dir = -1
	if view:
		view.set_facing(dir)


func _jumps() -> bool:
	return behaviour == 1 or behaviour == 3


func _speed() -> float:
	return SPEEDS[progression][mini(hits, 2)]


func current_hit_box() -> Rect2:
	if _state == 0 or _state == 6:
		return Rect2()
	if _state == 4:
		return Rect2(-12, -22, 24, 22)
	return hit_box


func _face_mario() -> void:
	var m := mario()
	if m and absf(m.global_position.x - global_position.x) > 8.0:
		var d := 1 if m.global_position.x > global_position.x else -1
		if d != dir:
			dir = d
			if view:
				view.set_facing(dir)


func _step() -> void:
	_st += 1
	var m := mario()
	velocity.x = 0.0
	match _state:
		0:
			# Espera a que Mario esté en la sala (a menos de 200 px y en el suelo).
			if m and absf(m.global_position.x - global_position.x) < 200.0 and absf(m.global_position.y - global_position.y) < 64.0:
				_state = 1
				_st = 0
				if view:
					view.play("ready", false)
				PortSound.se("SE_EMY_KPJR_LAUGH")
				var w := world()
				if w and w.get("sound"):
					w.sound.play_bgm("BGM_KUPPAJR")
		1:
			if _st == READY_WAIT:
				velocity.y = READY_VY * F
			elif _st > READY_WAIT + 2 and is_on_floor():
				_run(false)
		2:
			# Se pasa de largo y se gira cuando Mario lleva un rato detrás (20 f, a ojo).
			if m and (m.global_position.x - global_position.x) * dir < -16.0:
				_turn_t += 1
				if _turn_t >= TURN_DELAY:
					_turn_t = 0
					_face_mario()
			else:
				_turn_t = 0
			var target := dir * _speed()
			if _vx * target < 0.0:
				_vx = move_toward(_vx, 0.0, SKID)   # derrape al girarse
			else:
				_vx = move_toward(_vx, target, RUN_ACC)
			velocity.x = _vx * F
			if _jumps() and is_on_floor():
				_jump_t += 1
				if _jump_t >= 120:
					_jump_t = 0
					velocity.y = -4.5 * F
					PortSound.se("SE_EMY_KPJR_JUMP")
					if view:
						view.play("jump_1")
			if view and is_on_floor() and view.anim_name != "run":
				view.play("run")
		3:
			if _st >= 20:
				_state = 4
				_st = 0
				PortSound.se("SE_EMY_KPJR_GUARD_ON")
				if view:
					view.play("guard", false)
				dir = 1 if m and m.global_position.x < global_position.x else -1
		4:
			velocity.x = dir * SHELL_VX * F
			if view:
				view.rotation = 0.0
				view.position.y = 0.0
			if _st % 30 == 0:
				PortSound.se("SE_EMY_KPJR_GUARDING")
			if _st >= SHELL_TIME:
				_state = 5
				_st = 0
				PortSound.se("SE_EMY_KPJR_GUARD_OFF")
				if view:
					view.play("wait")
		5:
			if _st >= 30:
				_run()
		6:
			if view and _st == 22:
				view.play("lose_2", false)
	var was_floor := is_on_floor()
	velocity.y = minf(velocity.y + GRAV * F, 4.0 * F)
	move_and_slide()
	if is_on_wall() and (_state == 2 or _state == 4):
		dir = -dir
		_vx = -_vx
		if view:
			view.set_facing(dir)
	if not was_floor and is_on_floor() and _state == 2:
		PortSound.se("SE_EMY_KPJR_LAND")


func _run(face := true) -> void:
	_state = 2
	_st = 0
	_jump_t = 0
	_vx = 0.0
	if face:
		_face_mario()
	if view:
		view.play("run")


func _stomped(m: PortMario) -> void:
	m.stomp_bounce()
	if _state == 4 or _state == 3 or _state == 6:
		return  # en el caparazón solo rebota
	hits += 1
	_award(m.stomp_points())
	PortSound.se("SE_EMY_BOSS_FUMARE")
	PortSound.se("SE_EMY_KPJR_DAMAGE_V")
	if hits >= LIVES:
		_beaten()
		return
	_state = 3
	_st = 0
	if view:
		view.play("damage", false)


func _pound(m: PortMario) -> bool:
	_stomped(m)
	return true


## Estrella o Mega Mario: cuenta como un golpe (APROXIMADO).
func _star_kill(m: PortMario) -> bool:
	if _state == 2 or _state == 5:
		_stomped(m)
	return true


func _beaten() -> void:
	_state = 6
	_st = 0
	projectile_immune = true
	PortSound.se("SE_EMY_KPJR_CRY_V")
	if view:
		view.play("lose_1", false)
	PortEnemy.finish_boss_level(world())


func debug_state() -> String:
	return "BowserJr(st%d hits%d %s)" % [_state, hits, global_position.round()]
