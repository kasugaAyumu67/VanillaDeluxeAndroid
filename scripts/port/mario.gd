class_name PortMario
extends CharacterBody2D
## Mario con física estilo NSMB DS (1 bloque = 16 px, valores en px/s a 60 FPS).
## Caminar/correr con inercia y derrape, salto variable según velocidad, agacharse,
## golpe de trasero (ground pound), salto de pared, pisotón y Superchampiñón.

signal died
signal dying
signal shrunk
signal grew
signal pipe_done

const F := 60.0  # fotogramas por segundo del original
# Valores medidos en el juego original (melonDS), en px/fotograma y px/fotograma².
const WALK_MAX := 1.5 * F
const RUN_MAX := 3.0 * F
const ACCEL_LOW := 0.0703125      # hasta 0,5 px/f
const ACCEL_WALK := 0.03515625    # caminando por encima de 0,5
const ACCEL_RUN := 0.04296875     # corriendo, de 0,5 a 1,5
const ACCEL_RUN_FAST := 0.03125   # corriendo, de 1,5 a 2,25
const OVER_LIMIT_DECEL := 0.0234375
const ACCEL_RUN_TOP := 0.0234375  # corriendo, de 2,25 a 3,0 (medido en una partida completa)
const FRICTION := 0.03515625      # sin pulsar dirección
const SKID := 0.1875              # dirección contraria al movimiento
const JUMP_V := 3.65625           # salto parado
const JUMP_V_FAST := 3.90625      # salto con velocidad (>= 1,5 px/f)
const JUMP_V_DOUBLE := 3.9375
const JUMP_V_MID := 3.78125      # salto a 1,0-1,5 px/f
const DOUBLE_WINDOW := 9
const G_HOLD := 0.0625            # subiendo con salto pulsado y vy > 2,5
const G_MID := 0.25               # subiendo pulsado con vy > 1,5, o cayendo con vy > -2
const G_HIGH := 0.34375           # resto de casos
const MAX_FALL := 4.0
const WALL_SLIDE := 2.5 * F   # medido: deslizando por la pared cae a 2,5 px/f como máximo
const WALL_JUMP_X := 2.0 * F
const WALL_JUMP_Y := 3.6 * F
const POUND_SPEED := 6.0 * F
const STOMP_BOUNCE := 3.9375 * F
const STOMP_BOUNCE_HOLD := 4.2 * F
const COYOTE := 5.0 / F
const JUMP_BUFFER := 6.0 / F

enum Size { SMALL, BIG }
enum State { NORMAL, POUND_SPIN, POUND_FALL, WALL_SLIDE, DEAD, GOAL, GROWING, PIPE, MEGA_GROW, MEGA_SHRINK, CLIMB }
var _state_frames := 0

var size := Size.SMALL
var state := State.NORMAL
var facing := 1
var crouching := false
var invulnerable := 0.0
# Estrella (`invincible` del MMIM: 10 s; Powerup 'Star' hace `invincible = 10`) y retroceso (`knockback`).
var star_t := 0.0
var knockback := false
var knock_t := 0.0                 # knockbackTimer (0,5 s al recibir el golpe)
var _knock_input := true
const STAR_RUN_MULT := 1.2         # aproximación de STAR_STAGE frente a RUN_STAGE (no medida)
const KNOCK_VX := 1.5 * 60.0
const KNOCK_VY := -3.0 * 60.0
const INVULN_FRAMES := 128.0  # medido: 3 fotogramas de espera + 125 de parpadeo tras la pausa del golpe
var input_enabled := true
var _coyote := 0.0
var _buffer := 0.0
var _jump_held := false
var _state_t := 0.0
var _anim_t := 0.0
var _shape := CollisionShape2D.new()
var _rect := RectangleShape2D.new()
# Medido en el original: los sensores laterales están a ±7 px pero empiezan 4 px por encima de
# los pies; abajo solo hay un pie de ±3 px (así sube a los bordes de bloque y choca con paredes a 7 px).
var _foot := CollisionShape2D.new()
var _foot_rect := RectangleShape2D.new()
var _head := CollisionShape2D.new()
var _head_rect := RectangleShape2D.new()
const FOOT_H := 4.0
const SIDE_LOW := 4.0
const SIDE_HIGH := 12.0
var _wall_dir := 0
var walljump_n := 0  # saltos de pared hechos (para el trigger `walljump` del Animator del MMIM)
var view: Node2D
var double_jump := false          # el salto actual es un doble salto (para la animación)
var triple_jump := false
var _landed_from_triple := false
var bounced := false  # medido: segundo pisotón seguido sin tocar el suelo → animación `jump_b`
var _air_stomps := 0  # medido: tras el triple salto el siguiente es un salto normal
var _landed_from_double := false
var _air_frames := 0  # para no contar como aterrizaje un fotograma suelto sin suelo
const JUMP_V_TRIPLE := 4.1375
const TRIPLE_WINDOW := 7  # medido: tras un doble salto, 7 fotogramas dan triple; 9 ya es un salto normal
var _landed_ticks := 999
var _was_air := false
# Tuberías (medido en el original): Mario se desliza 0,75 px/f, dibujado detrás del terreno.
const PIPE_SPEED := 0.75
var pipe_walk := false            # true en tuberías laterales (animación de andar)
var _pipe_vel := Vector2.ZERO
var _pipe_left := 0.0
var _pipe_wait := 0
var _pipe_center := NAN
var _pipe_center_speed := 1.0
var _door := false               # entrando por una puerta (andar al centro y quieto)
# Mega Mario (medido en el original, partida 4 con el Megachampiñón del 1-1):
# - Al cogerlo, el juego se para 97 fotogramas: la escala del modelo pasa de 1 a 7 a 0,08813 por
#   fotograma (empieza 2 fotogramas después) y se queda en 7; al acabar, +1000 puntos.
# - Dura 840 fotogramas. Luego el juego se para 62 fotogramas y la escala baja a 2 (Mario grande)
#   a 0,08325 por fotograma (empieza 3 fotogramas después).
# - Caja de 105 px de alto y ±24 de ancho (RAM). Acelera 0,0703 hasta 0,5 px/f y después 0,04296875
#   hasta 3,0. Salto 7,25 px/f (7,28125 a 3,0), gravedad 0,25 mientras sube con el salto pulsado y
#   vy > 2,5; si no, 0,34375. Cae a más de 4 px/f.
const MEGA_GROW_FRAMES := 97
const MEGA_GROW_RATE := 0.08813
const MEGA_FRAMES := 840
const MEGA_SHRINK_FRAMES := 62
const MEGA_SHRINK_RATE := 0.08325
const MEGA_ACCEL := 0.04296875
const MEGA_JUMP := 7.25
const MEGA_JUMP_FAST := 7.28125
const MEGA_MAX_FALL := 8.0
const MEGA_H := 105.0
const MEGA_HALF_W := 24.0
const MEGA_TURN := [0.03515625, 0.078125, 0.078125, 0.1875]
const MEGA_TAIL := [0.078125, 0.03515625, 0.03515625]
const SMASH_PAD := 2.0
const SMASH_LEAD := 0.5
var _mega_turn := 0
var _turn_speed := 0.0
var _turn_frame := -1
var _mega_tail := 0
var mega_frames := 0
var mega_meter := 0  # lo que muestra el medidor (pasos de llenado)
var _meter_target := 0
var _meter_events: Array = []
const METER_LATENCY := 4
const METER_EVERY := 2


## Medido (partida 4, leyendo el medidor de la ROM fotograma a fotograma): cada cosa rota o enemigo suma 1 paso
## (una tubería de lado, 10); el medidor lo muestra 4 fotogramas después y sube 1 paso cada 2 fotogramas.
func add_meter(n: int) -> void:
	_meter_events.append([Engine.get_physics_frames() + METER_LATENCY, n])


func _meter_tick() -> void:
	var now := Engine.get_physics_frames()
	var keep: Array = []
	for e in _meter_events:
		if now >= int(e[0]):
			_meter_target += int(e[1])
		else:
			keep.append(e)
	_meter_events = keep
	if mega_meter < _meter_target and (METER_EVERY <= 1 or now % METER_EVERY == 0):
		mega_meter += 1
var _mega_land_y := NAN
var _mega_sink := 0
var _mega_seq: Array = []
var _smash_cap := false
var _cap_wait := 0
const CAP_DELAY := 3
var _mega_pipe_land := false
var _mega_broken := []
var model_scale := 1.0     # escala del modelo como en la RAM del original (pequeño 1, grande 2, mega 7)
signal mega_freeze(frames: int)
signal mega_done
signal mega_award(n: int)
signal mega_done_music


func _ready() -> void:
	collision_layer = 2
	collision_mask = 1
	floor_snap_length = 3.5  # menor que el pie (4 px): solo el pie se pega al suelo
	floor_max_angle = deg_to_rad(50)
	floor_constant_speed = true
	safe_margin = 0.002
	_shape.shape = _rect
	add_child(_shape)
	_foot.shape = _foot_rect
	add_child(_foot)
	_head.shape = _head_rect
	add_child(_head)
	_apply_hitbox()
	add_to_group("player")


## Multiplicador de tamaño del modelo respecto a su tamaño normal (1 fuera de Mega).
func mega_scale() -> float:
	if mini:
		return 0.5
	if state != State.MEGA_GROW and state != State.MEGA_SHRINK and mega_frames <= 0:
		return 1.0
	return model_scale / 2.0


func _apply_hitbox() -> void:
	var h := 16.0 if size == Size.SMALL or crouching or in_shell else 26.0
	var k := 0.5 if mini else 1.0  # MvL (HandleHitbox): la caja del Mini es la del pequeño dividida entre 2
	if mega_frames > 0:
		# Caja de Mega Mario medida en la RAM: 105 px de alto, ±24 px.
		_rect.size = Vector2(MEGA_HALF_W * 2.0, MEGA_H - FOOT_H * 2.0)
		_shape.position = Vector2(0, -MEGA_H / 2.0)
		_head_rect.size = Vector2(MEGA_HALF_W, FOOT_H)
		_head.position = Vector2(0, -(MEGA_H - FOOT_H / 2.0))
		_foot_rect.size = Vector2(MEGA_HALF_W * 2.0 - 8.0, FOOT_H)
		_foot.position = Vector2(0, -FOOT_H / 2.0)
		return
	# Lados ±7 entre el pie y la cabeza; cabeza ±5 y pie ±3 (4 px cada uno).
	# Medido (Mario pequeño): el sensor lateral de ±7 px va de 4 a 12 px sobre los
	# pies (choca con el lateral de un bloque solo cuando la franja lo toca).
	var lo := SIDE_LOW if size == Size.SMALL and not crouching and not in_shell else FOOT_H
	var hi := SIDE_HIGH if size == Size.SMALL and not crouching and not in_shell else h - FOOT_H
	_rect.size = Vector2(14 * k, (hi - lo) * k)
	_shape.position = Vector2(0, -(lo + (hi - lo) / 2.0) * k)
	_head_rect.size = Vector2(1.5 * k, FOOT_H * k)  # medido: el techo se toca con ±0,75 px de cabeza (entre 0,05 y 0,97)
	_head.position = Vector2(0, -(h - FOOT_H / 2.0) * k)
	_foot_rect.size = Vector2(8 * k, FOOT_H * k)  # medido: pie de ±4 px (bordes y pendientes)
	_foot.position = Vector2(0, -FOOT_H / 2.0 * k)


func height() -> float:
	return _rect.size.y + _foot_rect.size.y + _head_rect.size.y


var frame_start_pos := Vector2.ZERO


## --- Sonidos de Mario medidos en melonDS (registro de playSFX, 0204E2F8, con el arnés `sehook`) ---
## Salto: pequeño SE_PLY_JUMP, grande SE_PLY_JUMP_2, mini SE_PLY_JUMP_3 (el doble y el triple usan
## el mismo más la voz). Agacharse: SE_PLY_QUAT (mini no). Deslizarse agachado y derrapar:
## SE_PLY_SLIP cada fotograma mientras dura (mini no se desliza agachado). Machacar: SE_PLY_ROLLING
## al empezar el giro y SE_PLY_HIP_ATTACK al tocar el suelo (mini SE_PLY_HIP_ATTACK_M). Pasos:
## SE_PLY_FOOTNOTE_F el primero a los 13 f de arrancar y luego cada 15, 11 y 8 f según la velocidad
## (8 f a partir de 1,5 px/f, también corriendo). Morir: SE_PLY_DOWN.
var _held_se := {}      # nombre -> fotogramas sin renovar
var _step_t := -1


## Efecto continuo (playSFXContinuous del original): suena mientras se pida cada fotograma.
func _se_hold(name: String) -> void:
	if not _held_se.has(name):
		PortSound.se(name)
	_held_se[name] = 2


func _held_se_tick() -> void:
	for k in _held_se.keys():
		_held_se[k] -= 1
		if _held_se[k] <= 0:
			_held_se.erase(k)
			if PortSound.instance and is_instance_valid(PortSound.instance):
				PortSound.instance.stop_se(k)


func _footsteps(on_floor: bool) -> void:
	var spd := absf(velocity.x) / F
	if not on_floor or state != State.NORMAL or crouching or skid_state != 0 or spd < 0.05 or in_shell:
		_step_t = -1
		return
	if _step_t < 0:
		_step_t = 15 - 13   # el primer paso a los 13 f de arrancar
	_step_t += 1
	var every := clampi(roundi(12.0 / spd), 8, 15)
	if _step_t >= every:
		_step_t = 0
		PortSound.se("SE_PLY_FOOTNOTE_F")


func _physics_process(delta: float) -> void:
	frame_start_pos = global_position
	_held_se_tick()
	# Sonido del taladro: suena mientras taladra con la hélice y se corta en cuanto deja de hacerlo
	# (aterrizar, perder el poder, morir, entrar en una tubería…).
	_drill_sound(propeller and prop_drill and prop_flying and state == State.NORMAL)
	_anim_t += delta
	if mega_frames > 0 and state != State.DEAD:
		mega_frames -= 1
		if mega_frames == 0:
			_start_mega_shrink()
	if invulnerable > 0.0:
		invulnerable -= delta
	if star_t > 0.0:
		star_t = maxf(0.0, star_t - delta)
		if star_t == 0.0 and mega_frames == 0 and state != State.DEAD:
			mega_done_music.emit()  # vuelve la música del nivel
	if knockback:
		knock_t -= delta
		if knock_t <= 0.0 and is_on_floor():
			knockback = false
			input_enabled = _knock_input
	match state:
		State.DEAD:
			# Medido en el original: 30 fotogramas quieto y después salto de 3,25 px/f con
			# gravedad 0,0625 (vy > 2,5), 0,25 (vy > 0,5), 0,046875 cerca de la cima y 0,34375.
			_state_t += delta
			_state_frames += 1
			var tick := int(round(_state_t * F))
			if _pit_death:
				# Caída al vacío: Mario se queda donde cayó (medido, partida 5).
				if _state_frames >= DEATH_WIPE_PIT:
					died.emit()
					set_physics_process(false)
				return
			if tick > 30:
				var vy := -velocity.y / F
				if tick == 31:
					vy = 3.25
				else:
					var g := 0.34375
					if vy > 2.5:
						g = 0.0625
					elif vy > 0.5:
						g = 0.25
					elif vy > -0.55:
						g = 0.046875
					vy = maxf(vy - g, -MAX_FALL)
				velocity.y = -vy * F
				position.y -= vy
			# Medido: la cortina de Bowser empieza 118 fotogramas después de morir por un enemigo
			# (131 tras caer al vacío).
			if _state_frames >= DEATH_WIPE_ENEMY:
				died.emit()
				set_physics_process(false)
			return
		State.MEGA_GROW:
			_state_frames += 1
			if _state_frames >= 2:
				model_scale = minf(model_scale + MEGA_GROW_RATE, 7.0)
			if _state_frames >= MEGA_GROW_FRAMES:
				state = State.NORMAL
				model_scale = 7.0
				mega_frames = MEGA_FRAMES
				_apply_hitbox()
				var w := get_parent()
				if w and w.has_method("add_score"):
					w.add_score(1000)  # medido: los 1000 puntos llegan al acabar la transformación
			queue_redraw()
			return
		State.MEGA_SHRINK:
			_state_frames += 1
			if _state_frames >= 3:
				model_scale = maxf(model_scale - MEGA_SHRINK_RATE, 2.0)
			if _state_frames >= MEGA_SHRINK_FRAMES:
				state = State.NORMAL
				model_scale = 2.0
				mega_done.emit()
			queue_redraw()
			return
		State.GROWING:
			_state_t += delta
			if _state_t > 0.5:
				state = State.NORMAL
			queue_redraw()
			return
		State.GOAL:
			_goal_step(delta)
			queue_redraw()
			return
		State.PIPE:
			_pipe_step()
			return
		State.CLIMB:
			_climb_step(delta)
			return

	var axis := 0.0
	var down := false
	var jump_pressed := false
	var run := false
	if input_enabled:
		axis = Input.get_axis("move_left", "move_right")
		down = Input.is_action_pressed("move_down")
		jump_pressed = Input.is_action_just_pressed("jump")
		_jump_held = Input.is_action_pressed("jump")
		run = Input.is_action_pressed("run")
	if absf(axis) < 0.3:
		axis = 0.0
	input_axis = axis
	if throw_t > 0:
		throw_t -= 1
	if _throw_cool > 0:
		_throw_cool -= 1
	if _fb_delay > 0:
		_fb_delay -= 1
		if _fb_delay == 0 and fire and state == State.NORMAL:
			_spawn_fireball()
	_carry_step(run)
	_try_climb()
	if state == State.CLIMB:
		return
	_leaf_input()
	_hammer_input()
	_propeller_input(down, jump_pressed)
	_twirl_input()
	if fire and input_enabled and Input.is_action_just_pressed("run") and state == State.NORMAL and not crouching \
			and _throw_cool == 0 and get_tree().get_nodes_in_group("iceballs" if ice else "fireballs").size() < MAX_FIREBALLS:
		# Medido: la bola aparece 4 fotogramas después de pulsar; otro lanzamiento hace falta
		# esperar 6 fotogramas; animación `fire_at` (20 f) en el suelo y `firejmp` (12 f) en el aire.
		_fb_delay = 4
		_throw_cool = 6
		throw_air = not is_on_floor()
		throw_t = 12 if throw_air else 20

	var on_floor := (is_on_floor() or _virtual_floor) and _ledge_hold == 0
	_coyote = COYOTE if on_floor else maxf(0.0, _coyote - delta)
	_buffer = JUMP_BUFFER if jump_pressed else maxf(0.0, _buffer - delta)

	# Agacharse (solo en suelo); Mario pequeño también se agacha pero no cambia hitbox.
	var want_crouch := on_floor and down and state == State.NORMAL and not in_shell
	if want_crouch != crouching:
		crouching = want_crouch
		if crouching and not mini:
			PortSound.se("SE_PLY_QUAT")
		if not crouching and size == Size.BIG and _blocked_above():
			crouching = true
		_apply_hitbox()

	_shell_step(run, jump_pressed, on_floor, axis)
	_footsteps(on_floor)

	match state:
		State.POUND_SPIN:
			velocity = Vector2.ZERO
			_state_t += delta
			if _state_t > 0.25:
				state = State.POUND_FALL
				velocity.y = POUND_SPEED
		State.POUND_FALL:
			velocity.x = 0.0
			velocity.y = POUND_SPEED
		_:
			# Medido: el fotograma en que salta ya no frena como en el suelo.
			var jumping_now := on_floor and jump_pressed
			_update_water()
			var bs := _belly_step(down, on_floor)
			if not bs:
				_move_horizontal(axis, run, on_floor and not jumping_now, delta)
			if in_water and not on_floor:
				_swim_step(jump_pressed)
			else:
				paddle_hold = false
				_gravity_and_jumps(0.0 if bs else axis, down and not bs, on_floor, delta)

	if mega_frames > 0:
		_meter_tick()
		_mega_smash()
		if _smash_cap:
			_smash_cap = false
			_cap_wait = CAP_DELAY
		if _cap_wait > 0:
			_cap_wait -= 1
			if _cap_wait == 0 and absf(velocity.x) > 2.75 * F:
				velocity.x = signf(velocity.x) * 2.75 * F
	var pre_velocity := velocity
	var pre_y := position.y
	var was_floor := (is_on_floor() or _virtual_floor) and _ledge_hold == 0
	_step_top = NAN
	# Medido: en el aire el original mueve primero en vertical y después comprueba las paredes
	# a la nueva altura (pasa rozando bordes de bloques que un movimiento diagonal tocaría).
	if not was_floor:
		var vy_frame := velocity.y / F
		# Medido: los sensores laterales solo frenan en horizontal; en vertical cuentan cabeza y pie.
		_shape.disabled = true
		var vc := move_and_collide(Vector2(0, vy_frame))
		_shape.disabled = false
		var landed := false
		if vc:
			if vc.get_normal().y > 0.6 and vy_frame < 0.0:
				_head_collider = vc.get_collider()
				velocity.y = 0.0
			elif vc.get_normal().y < -0.6 and vy_frame > 0.0:
				landed = true
		var keep_vy := velocity.y
		velocity.y = 0.0
		# Medido: el sensor de la cabeza solo sirve para el techo, no choca de lado.
		_head.disabled = true
		_step_up()
		var stepped := not is_nan(_step_top)
		_air_wall = false
		if not stepped and velocity.x != 0.0 and keep_vy > 0.0:
			# Medido (partida 3, contra una tubería): cayendo, si el avance metería el sensor lateral
			# en una pared, no se pega a ella: la velocidad queda en 0,0703 px/f durante 6 fotogramas
			# (como el choque con un borde). Subiendo sí se pega a la pared (fotograma 162).
			var wc := move_and_collide(Vector2(velocity.x / F, 0.0), true)
			# Solo si la pared toca la parte baja del sensor lateral: a 12 px sobre los pies está
			# libre (partida 3). Si la pared cubre todo el sensor, se pega a ella (partida 1, f. 817).
			var upper := global_position + Vector2(velocity.x / F + signf(velocity.x) * 7.5, -SIDE_HIGH)
			var pq := PhysicsPointQueryParameters2D.new()
			pq.position = upper
			pq.collision_mask = 1
			pq.exclude = [get_rid()]
			# Y solo si se metería bastante (2,7 px en la tubería; 0,19 px en la escalera de la partida 2 se pega).
			if wc and absf(wc.get_normal().x) > 0.6 and absf(velocity.x / F) - absf(wc.get_travel().x) > 1.5 \
					and get_world_2d().direct_space_state.intersect_point(pq, 1).is_empty():
				velocity.x = signf(velocity.x) * ACCEL_LOW * F
				_land_lock = 5
				_air_wall = true
		var snap := floor_snap_length
		floor_snap_length = 0.0
		move_and_slide()
		floor_snap_length = snap
		_head.disabled = false
		# Medido (fotograma 1218 de la partida): si tras avanzar la cabeza queda metida en un
		# bloque, el original baja a Mario hasta que la cabeza toca su parte de abajo y lo
		# cuenta como golpe desde abajo (sale la moneda).
		keep_vy = _push_head_down(keep_vy)
		if stepped:
			# Medido: al caer sobre el borde de un bloque, el original lo sube encima, termina
			# el avance de ese fotograma y anula la velocidad horizontal (como un choque).
			# En el final de una pendiente no hay choque (el escalón es solo de la aproximación).
			# Si los pies venían por encima o a menos de 1 px por debajo del borde, es un aterrizaje
			# normal (medido: 0,45 px aterriza; 1,09 px choca).
			if keep_vy > 0.0 and not landed and pre_y > _step_top + 1.0 and not _on_slope_edge():
				velocity.x = 0.0
				_land_lock = 6
			landed = landed or keep_vy > 0.0
		if landed:
			velocity.y = 0.0
			apply_floor_snap()
			if not is_on_floor():
				# move_and_collide ya apoyó los pies: registrar el suelo.
				velocity.y = 1.0
				move_and_slide()
				velocity.y = 0.0
		else:
			velocity.y = keep_vy
	else:
		_head.disabled = true
		_step_up()
		var full_vx := velocity.x
		velocity.x *= _slope_cos
		var snap2 := floor_snap_length
		if _ledge_hold > 0:
			floor_snap_length = 0.0
		move_and_slide()
		floor_snap_length = snap2
		if _slope_cos < 1.0 and velocity.x != 0.0:
			velocity.x = full_vx
		_head.disabled = false
	if not is_nan(_step_top):
		position.y = _step_top
	# El original mira el suelo en la posición final (Godot cuenta el roce durante el movimiento).
	# Medido: para seguir de pie en un borde basta con ±5 px; para aterrizar, el pie es de ±3 px.
	var floor_now := is_on_floor() and test_move(global_transform, Vector2(0, 1.0))
	_virtual_floor = false
	if was_floor and not floor_now and pre_velocity.y >= 0.0 and _floor_probe(5.0):
		_virtual_floor = true
		floor_now = true
		position.y = pre_y
		velocity.y = 0.0
	if was_floor and not floor_now and pre_velocity.y >= 0.0 and state == State.NORMAL and _ledge_hold == 0:
		position.y = pre_y + 2.34375
		velocity.y = 0.34375 * F
		_ledge_hold = 4
		_air_was_jump = false
	_air_wall_prev = int(signf(pre_velocity.x)) if _air_wall else 0
	if not is_nan(_mega_land_y):
		if position.y > _mega_land_y:
			position.y = _mega_land_y
		velocity.y = 0.0
		_mega_sink = 4
		if _mega_pipe_land:
			# Medido (partida 4, tubería): tras apoyarse, +2,34375 ×2 y luego +0,34375 ×4 px/f.
			_mega_seq = [2.34375, 2.34375, 0.34375, 0.34375, 0.34375, 0.34375]
			_mega_sink = 0
			_mega_pipe_land = false
		_mega_land_y = NAN
	# Medido (partida 3): empujando una pared la velocidad horizontal vuelve a 0 cada fotograma.
	# (Solo si la pared sigue ahí en la posición final: el original no mira el roce del movimiento.)
	if is_on_wall() and velocity.x != 0.0 and signf(get_wall_normal().x) == -signf(velocity.x) \
			and test_move(global_transform, Vector2(signf(velocity.x) * 0.25, 0.0)):
		velocity.x = 0.0
	_after_move(pre_velocity)
	# Medido: los choques con enemigos se comprueban tras moverse (los puntos cuentan en ese
	# fotograma) y el rebote se nota en el movimiento del siguiente.
	for e in get_tree().get_nodes_in_group("enemies"):
		if e.has_method("touch_test") and e.active:
			e.touch_test(self)
	for c in get_tree().get_nodes_in_group("coins"):
		c.touch_test(self)
	queue_redraw()


func _move_horizontal(axis: float, run: bool, on_floor: bool, _delta: float) -> void:
	# Todo en px/fotograma, como el original (la física corre a 60 Hz).
	var v := velocity.x / F
	var speed := absf(v)
	if in_shell:
		velocity.x = facing * SHELL_SPEED * F
		return
	if crouching:
		velocity.x = move_toward(v, 0.0, FRICTION) * F
		if not mini and absf(velocity.x) > 0.0:
			_se_hold("SE_PLY_SLIP")
		return
	# Derrape al cambiar de sentido corriendo (medido en melonDS: de 3 px/f a la izquierda):
	# primer fotograma −0,1875, luego −0,09375 hasta 0; 9 fotogramas parado (anim `turn`) y
	# 7 fotogramas acelerando 0,25 px/f (anim `trned`); Mario se gira al terminar.
	if skid_state != 0 and (axis == 0.0 or not on_floor or signf(axis) != _skid_dir):
		skid_state = 0
	if axis != 0.0 and skid_state == 2:
		if _skid_t > 0:
			_skid_t -= 1
			velocity.x = 0.0
			return
		skid_state = 3
		_skid_t = 7
	if axis != 0.0 and skid_state == 3:
		v = move_toward(v, _skid_dir * 1.75, 0.25)
		_skid_t -= 1
		if _skid_t <= 0:
			skid_state = 0
			facing = int(_skid_dir)
		velocity.x = v * F
		return
	if axis != 0.0 and skid_state == 1:
		_se_hold("SE_PLY_SLIP")
		v = move_toward(v, 0.0, SKID / 2.0)
		if v == 0.0:
			skid_state = 2
			_skid_t = 8
		velocity.x = v * F
		return
	if axis != 0.0 and v != 0.0 and signf(axis) != signf(v):
		_turn_speed = speed
		_turn_frame = Engine.get_physics_frames()
	if axis != 0.0:
		var dir := signf(axis)
		if on_floor and v != 0.0 and (speed < 1.6 or _mega_turn > 0 or _mega_tail > 0):
			# Medido (partida 4): al empujar contra su movimiento en el suelo el freno sube
			# 0,0352 → 0,0781 → 0,0781 → 0,1875 px/f; al cambiar al otro lado sigue 0,0781 → 0,0352 → 0,0352.
			if signf(v) != dir:
				v = move_toward(v, 0.0, MEGA_TURN[mini(_mega_turn, 3)])
				_mega_turn += 1
				_mega_tail = 0
				velocity.x = v * F
				return
			if _mega_turn > 0 and _mega_tail < 3:
				v = move_toward(v, 0.0, MEGA_TAIL[_mega_tail])
				_mega_tail += 1
				if _mega_tail >= 3:
					_mega_turn = 0
				velocity.x = v * F
				return
			_mega_turn = 0
		elif _mega_turn != 0:
			_mega_turn = 0
		if on_floor and v != 0.0 and signf(v) != dir and speed > 1.5:
			skid_state = 1
			_se_hold("SE_PLY_SLIP")
			_skid_dir = dir
			velocity.x = move_toward(v, 0.0, SKID) * F
			return
		facing = 1 if axis > 0 else -1
		var limit := (RUN_MAX if run else WALK_MAX) / F
		if star_t > 0.0 and run:
			limit *= STAR_RUN_MULT
		if v != 0.0 and signf(v) != dir:
			# Medido (partida 4): en el aire, al empujar hacia el otro lado frena 0,0703 px/f.
			v = move_toward(v, 0.0, SKID if on_floor else ACCEL_LOW)
		elif mega_frames > 0:
			v = move_toward(v, dir * RUN_MAX / F, ACCEL_LOW if speed < 0.5 else MEGA_ACCEL)
		elif speed > limit:
			# Medido: andando por encima de la velocidad máxima frena 0,0234375 px/f por fotograma;
			# en el aire conserva la velocidad (soltar Y en un salto no frena).
			if on_floor:
				v = move_toward(v, dir * limit, OVER_LIMIT_DECEL)
		else:
			var a := ACCEL_LOW
			if speed >= 0.5:
				a = ACCEL_RUN if run else ACCEL_WALK
			if run and speed >= 1.5:
				a = ACCEL_RUN_FAST
			if run and speed >= 2.25:
				a = ACCEL_RUN_TOP
			v = move_toward(v, dir * limit, a)
	elif on_floor:
		v = move_toward(v, 0.0, FRICTION)
	if _land_lock > 0:
		_land_lock -= 1
		v = clampf(v, -ACCEL_LOW, ACCEL_LOW)
	# Pendientes (medido en el 1-1): el original sigue la cuesta con el centro de Mario; cuesta
	# arriba pierde 0,1 px/f de velocidad por fotograma y avanza velocidad·cos(ángulo) en x.
	_slope_cos = 1.0
	if on_floor:
		var n := _slope_normal()
		if n != Vector2.ZERO:
			if absf(v) > 0.0 and signf(v) == -signf(n.x):
				v = move_toward(v, 0.0, 0.1)
			_slope_cos = absf(n.y)
	velocity.x = v * F


## Medido (triple salto, rozando el lado de un ?): la pared solo frena la caída si toca la parte baja del
## sensor lateral (4 px sobre los pies) al EMPEZAR; si solo toca la parte alta (bajo un bloque) no empieza.
## Una vez deslizando (o en los 8 fotogramas de resto) sigue como antes (partida 1, fotogramas 817-831).
func _wall_at_low_sensor(dir: int) -> bool:
	var pq := PhysicsPointQueryParameters2D.new()
	pq.position = global_position + Vector2(dir * 7.5, -SIDE_LOW)
	pq.collision_mask = 1
	pq.exclude = [get_rid()]
	return not get_world_2d().direct_space_state.intersect_point(pq, 1).is_empty()


# --- Agua y deslizamiento de barriga (MMIM: UnderWater/swim/PaddleHold y bellySlide de PlayerController) ---
var water_zone := Rect2()       # zona de agua manual (pruebas); tamaño 0 = sin agua
var water_zones: Array = []     # zonas de agua del nivel (sprite 316 + vista que lo contiene), en px globales
var in_water := false           # UnderWater
var paddle_count := 0           # contador de brazadas (la vista lanza el trigger `Paddle` cuando sube)
var paddle_hold := false        # PaddleHold: A pulsada tras la brazada → clip `swim`
var _paddle_frames := 999
var belly_slide := false        # bellySlide: solo con el traje de pingüino (aún no está en el juego)
var penguin := false            # traje de pingüino (pendiente); la flor de hielo NO se desliza
const SWIM_STROKE := 5.0 * 32.0      # brazada: velocidad vertical (5 u/s, Clamp(−5, 5) del MMIM)
const SWIM_SINK := 1.25 * 32.0       # terminalVelocity bajo el agua (−1,25 u/s)
const SWIM_G := 0.09 * F             # gravedad bajo el agua (px/s por fotograma)
const SWIM_VX := 2.0 * F             # velocidad horizontal máxima nadando
const BELLY_MIN := 1.0 * F
const BELLY_DECEL := 0.02 * F


func _update_water() -> void:
	var was := in_water
	var probe := global_position + Vector2(0, -height() * 0.5)
	in_water = water_zone.size != Vector2.ZERO and water_zone.has_point(probe)
	for z: Rect2 in water_zones:
		if z.has_point(probe):
			in_water = true
	if in_water != was and state != State.DEAD:
		# Chapoteo al entrar y al salir del agua (sonidos del ROM; el de Mario mini es `_M`).
		PortCatalog.sfx("agua_entrar_salir_mini" if mini else "agua_entrar_salir")
	if in_water and not was:
		velocity.y *= 0.5
	elif was and not in_water and velocity.y < 0.0:
		# OnTriggerExit2D (agua) del MMIM: al salir nadando hacia arriba, salto de 7 u/s (11 en Mega);
		# si no, la velocidad vertical se anula.
		velocity.y = -(11.0 if mega_frames > 0 else 7.0) * 32.0 if _jump_held else 0.0
		paddle_hold = false
	if in_water:
		belly_slide = false


func _swim_step(jump_pressed: bool) -> void:
	state = State.NORMAL
	_wall_dir = 0
	_air_frames += 1
	_paddle_frames += 1
	if jump_pressed:
		velocity.y = -SWIM_STROKE
		paddle_count += 1
		PortCatalog.sfx("nadar_brazada")  # brazada (ROM)
		_paddle_frames = 0
	# PaddleHold (PlayerController del MMIM): se activa con la brazada y dura mientras A sigue
	# pulsada; mientras tanto la velocidad terminal baja de −3 a −1 (un tercio).
	if jump_pressed:
		paddle_hold = true
	elif not _jump_held:
		paddle_hold = false
	velocity.y = minf(velocity.y + SWIM_G, SWIM_SINK / 3.0 if paddle_hold else SWIM_SINK)
	velocity.x = clampf(velocity.x, -SWIM_VX, SWIM_VX)


## Deslizarse de barriga: agachado con velocidad en el suelo; sigue en el aire hasta aterrizar.
func _belly_step(down: bool, on_floor: bool) -> bool:
	if not penguin or state != State.NORMAL or in_water or mega_frames > 0:
		belly_slide = false
		return false
	if not belly_slide:
		if on_floor and down and absf(velocity.x) > BELLY_MIN:
			belly_slide = true
			facing = 1 if velocity.x > 0.0 else -1
		else:
			return false
	if on_floor:
		velocity.x = move_toward(velocity.x, 0.0, BELLY_DECEL)
		if not down or absf(velocity.x) < 0.3 * F:
			belly_slide = false
			return false
	return true


func _gravity_and_jumps(axis: float, down: bool, on_floor: bool, _delta: float) -> void:
	# Deslizamiento por pared
	_wall_dir = 0
	if not on_floor and (is_on_wall() or _air_wall_prev != 0) and axis != 0.0 and velocity.y > 0.0:
		var n := get_wall_normal() if is_on_wall() else Vector2(-_air_wall_prev, 0)
		# Medido: no se desliza con el suelo a menos de 16 px por debajo de los pies.
		if signf(n.x) == -signf(axis) and not test_move(global_transform, Vector2(0, 16.0)) and (_slide_linger > 0 or _wall_at_low_sensor(int(signf(axis)))):
			_wall_dir = int(signf(axis))
	# Medido: al acabarse la pared, el deslizamiento (2,5 px/f) sigue 8 fotogramas más.
	if _wall_dir != 0:
		_slide_linger = 8
		_slide_dir = _wall_dir
	elif _slide_linger > 0 and not on_floor and not test_move(global_transform, Vector2(0, 16.0)):
		_slide_linger -= 1
		_wall_dir = _slide_dir
	else:
		_slide_linger = 0
	state = State.WALL_SLIDE if _wall_dir != 0 else State.NORMAL

	if on_floor:
		if _was_air and _air_frames >= 2:
			_landed_ticks = 0
			_landed_from_double = double_jump
			_landed_from_triple = triple_jump
			bounced = false
			_air_stomps = 0
			double_jump = false
			triple_jump = false
		else:
			_landed_ticks += 1
	_was_air = not on_floor
	_air_frames = 0 if on_floor else _air_frames + 1
	if _buffer > 0.0:
		if _coyote > 0.0:
			var spd := absf(velocity.x) / F
			if Engine.get_physics_frames() - _turn_frame <= 1:
				spd = maxf(spd, _turn_speed)  # medido: el salto usa la velocidad previa al frenado
			if mega_frames > 0:
				velocity.y = -(MEGA_JUMP_FAST if spd >= 2.999 else MEGA_JUMP) * F
				double_jump = false
			elif _landed_ticks >= 0 and _landed_ticks <= TRIPLE_WINDOW and spd > 1.5 and not double_jump and _air_was_jump and _landed_from_double:
				# Medido: triple salto (giro) a 4,1375 px/f, mismas reglas de gravedad.
				velocity.y = -JUMP_V_TRIPLE * F
				triple_jump = true
			elif _landed_ticks >= 0 and _landed_ticks <= DOUBLE_WINDOW and spd >= 2.999 and not double_jump and _air_was_jump and not _landed_from_double and not _landed_from_triple:
				# Medido en melonDS: aterrizando a 2,94 px/f sale un salto normal; a 3,0 (carrera máxima), doble.
				velocity.y = -JUMP_V_DOUBLE * F
				double_jump = true
			else:
				# Medido en una partida completa: 3,65625 parado/lento, 3,90625 desde 1,5 px/f
				# y 3,9375 a la velocidad máxima de carrera (3,0 px/f).
				# 3,78125 medido a 1,25 px/f (el umbral de 1,0 no está medido).
				velocity.y = -(JUMP_V_DOUBLE if spd >= 2.999 else (JUMP_V_FAST if spd >= 1.5 else (JUMP_V_MID if spd >= 1.0 else JUMP_V))) * F
				double_jump = false
			if OS.get_environment("JLOG") != "": print("JUMP ", Engine.get_physics_frames() - 9, " spd ", spd, " landed ", _landed_ticks, " dbl ", double_jump, " tri ", triple_jump)
			bounced = false
			_landed_ticks = 999
			_air_was_jump = true
			_buffer = 0.0
			_coyote = 0.0
			# Medido en melonDS (registro de playSFX): el salto suena según el tamaño (pequeño
			# SE_PLY_JUMP, grande SE_PLY_JUMP_2, mini SE_PLY_JUMP_3) y el doble y el triple añaden la
			# voz: "SE_VOC_MA_THROW_1" en el doble y "SE_VOC_MA_JUMP_03" (¡yahoo!) en el triple.
			if mini:
				# Salto del MMIM: jumpVelocity 6,738 + |vx| / RunningMaxSpeed (5,625) × 1,15 (+0,5 en el triple).
				var jv := 6.738 + absf(velocity.x) / F / MVL_U / 5.625 * 1.15 + (0.5 if triple_jump else 0.0)
				velocity.y = -jv * MVL_U * F
				PortSound.se("SE_PLY_JUMP_3")
			else:
				PortSound.se("SE_PLY_JUMP_2" if size == Size.BIG else "SE_PLY_JUMP")
			if triple_jump:
				PortSound.se("SE_VOC_MA_JUMP_03")
			elif double_jump:
				PortSound.se("SE_VOC_MA_THROW_1")
		elif state == State.WALL_SLIDE:
			velocity = Vector2(-_wall_dir * WALL_JUMP_X, -WALL_JUMP_Y)
			facing = -_wall_dir
			walljump_n += 1  # MMIM: animator.SetTrigger("walljump")
			_buffer = 0.0
			state = State.NORMAL

	if not on_floor and down and Input.is_action_just_pressed("move_down") and state != State.WALL_SLIDE and not prop_flying:
		PortSound.se("SE_PLY_ROLLING")
		state = State.POUND_SPIN
		_state_t = 0.0
		velocity = Vector2.ZERO
		return

	# Gravedad del original. vy del juego = hacia arriba positiva.
	var vy := -velocity.y / F
	var g := G_HIGH
	if on_floor:
		stomp_chain = 0
	if _no_hold and (not _jump_held or on_floor):
		_no_hold = false
	if vy >= 0.0 and not _no_hold:  # medido: con velocidad 0 exacta cuenta como subida (0,34375)
		if _jump_held and vy > 2.5:
			g = G_HOLD
		elif _jump_held and vy > 1.5:
			g = G_MID
	elif vy > -2.0:
		g = G_MID
	if mega_frames > 0:
		g = G_MID if vy > 2.5 and _jump_held else G_HIGH
		if _mega_sink > 0 and not on_floor:
			_mega_sink -= 1
			vy = 0.0
		if not _mega_seq.is_empty():
			vy = -float(_mega_seq.pop_front())
			g = 0.0
	if _bonk:
		g = G_HIGH
		_bonk = false
	if _ledge_hold > 0 and not on_floor:
		_ledge_hold -= 1
		g = 0.0
	var max_fall := MEGA_MAX_FALL if mega_frames > 0 else MAX_FALL
	if spring_float:
		if on_floor and vy <= 0.0:
			spring_float = false
		else:
			g = 0.0625 if vy > 0.0 else 0.125
			max_fall = 0.75
	var prev_vy := vy
	vy = maxf(vy - g, -max_fall)
	if mini and not on_floor and state == State.NORMAL:
		vy = _mini_gravity(prev_vy)
	var _was_drill := prop_drill
	if propeller and state == State.NORMAL and mega_frames == 0:
		vy = _propeller_step(on_floor, vy, prev_vy)
	if leaf and not on_floor and state == State.NORMAL and mega_frames == 0:
		if _jump_held and vy < -LEAF_GLIDE:
			vy = -LEAF_GLIDE  # planeo: cae despacio moviendo la cola
			if _float_snd <= 0:
				PortCatalog.sfx("hoja_planeo")
				_float_snd = 22  # en MMIM suena con cada vuelta de la animación tanookifly (29 fot. a ×1,3)
	if _float_snd > 0:
		_float_snd -= 1
	if state == State.WALL_SLIDE:
		# Medido: si cae más deprisa que 2,5 px/f, frena 0,34375 px/f por fotograma hasta 2,5.
		if prev_vy < -WALL_SLIDE / F:
			vy = minf(prev_vy + G_HIGH, -WALL_SLIDE / F)
		else:
			vy = maxf(vy, -WALL_SLIDE / F)
	velocity.y = -vy * F


func _after_move(pre: Vector2) -> void:
	# Golpes de cabeza a bloques y golpe de trasero sobre bloques.
	var hit_head := false
	var best = null
	var best_d := INF
	if _head_collider != null:
		hit_head = true
		# Medido (partida 3): rozando el techo casi en el punto más alto (< 1 px/f) no golpea el bloque.
		if _head_collider.has_method("hit_from_below") and pre.y < -1.0 * F:
			best = _head_collider
			best_d = absf(_head_collider.global_position.x - global_position.x)
		_head_collider = null
	for i in get_slide_collision_count():
		var col := get_slide_collision(i)
		var c := col.get_collider()
		if col.get_normal().y > 0.6 and pre.y < 0.0:
			hit_head = true
			if c and c.has_method("hit_from_below"):
				var d := absf(c.global_position.x - global_position.x)
				if d < best_d:
					best_d = d
					best = c
		if col.get_normal().y < -0.6 and state == State.POUND_FALL and c and c.has_method("hit_from_above"):
			c.hit_from_above(self)
	if best:
		best.hit_from_below(self)
	if in_shell:
		for i in get_slide_collision_count():
			var col := get_slide_collision(i)
			if absf(col.get_normal().x) > 0.6 and signf(col.get_normal().x) == -facing:
				var c := col.get_collider()
				if c and c.has_method("hit_from_below"):
					c.hit_from_below(self)  # rompe o golpea el bloque de lado, como en el DS
				facing = -facing  # rebota en la pared
				PortCatalog.sfx("caparazon_patada")
				break
	if hit_head:
		velocity.y = 0.0
		_bonk = true
	if state == State.POUND_FALL and is_on_floor():
		state = State.NORMAL
		PortSound.se("SE_PLY_HIP_ATTACK_M" if mini else "SE_PLY_HIP_ATTACK")


func _blocked_above() -> bool:
	var params := PhysicsShapeQueryParameters2D.new()
	var r := RectangleShape2D.new()
	r.size = Vector2(10, 12)
	params.shape = r
	params.transform = Transform2D(0.0, global_position + Vector2(0, -20))
	params.collision_mask = 1
	return not get_world_2d().direct_space_state.intersect_shape(params, 1).is_empty()


# --- Interacciones -----------------------------------------------------------

func is_pounding() -> bool:
	return state == State.POUND_FALL


## Cadena de pisotones (200, 400, 800, 1000, 2000, 4000, 8000…); se reinicia al tocar el suelo.
var stomp_chain := 0
var _no_hold := false

func stomp_points() -> int:
	stomp_chain += 1
	# Tabla del original (0x20c2078: 100…8000); al pasar de 8000 la cadena da un 1-UP.
	if stomp_chain > 7:
		return -1
	return [200, 400, 800, 1000, 2000, 4000, 8000][stomp_chain - 1]


## Muelle de salto (sprite 95), medido en A03_1: al pulsar salto encima, el muelle se estira y
## Mario sube 29,0625 px ese fotograma y sale a 5,625 px/f; sube con gravedad 0,0625 (aunque
## suelte el botón) y baja con 0,125 hasta 0,75 px/f como máximo, hasta que toca suelo.
var spring_float := false

func spring_jump(y: float) -> void:
	global_position.y = y
	velocity.y = -5.6875 * F  # aquí la gravedad se aplica antes de mover: primer paso = 5,625
	spring_float = true
	_buffer = 0.0


## Flor de fuego (medido en melonDS, 1-1): +1000 puntos; todo se congela como al encoger
## (43 fotogramas sin moverse); Mario pasa a fuego aunque fuera pequeño. Al recibir un golpe
## siendo de fuego vuelve a ser grande, con la misma pausa.
var fire := false
var throw_t := 0
const MAX_FIREBALLS := 2

func get_flower() -> void:
	get_power("fire")


## Poderes añadidos (no están en el juego de DS): "ice" = flor de hielo (Mario vs Luigi),
## "leaf" = Super Hoja (MiiBumm's Mega Item Mod). Mismo cambio y pausa que la flor de fuego.
var ice := false
var leaf := false
var blue := false  # caparazón azul (modelo y valores de Mario vs Luigi)
var hammer := false      # Traje de Martillo (MvL)
var propeller := false   # Champiñón de Hélice (MvL)
var mini := false        # Mini Champiñón (MvL)
## Champiñón de Hélice del MMIM (PlayerController serializado de PlayerMario), en u/s y s
## (1 u = 32 px, paso fijo 1/60). Gravedad de Rigidbody2D: 9,81 × gravityScale.
const MVL_U := 32.0 / 60.0                      # u/s → px/f
const DT := 1.0 / 60.0
const PROP_LAUNCH_V := 6.0                      # propellerLaunchVelocity
const PROP_FALL := 2.0                          # propellerFallSpeed
const PROP_SPIN_FALL := 1.5                     # propellerSpinFallSpeed
const PROP_SPIN_TIME := 0.5                     # propellerSpinTime
const G_FLYING := 9.81 * 0.8                    # flyingGravity 0,8
const DRILL_V := 9.0                            # drillVelocity al taladrar con la hélice
const WALK_MAX_1 := 2.8125                      # WalkingMaxSpeed = SPEED_STAGE_MAX[1]
var prop_flying := false   # propeller
var prop_timer := 0.0      # propellerTimer
var prop_spin := 0.0       # propellerSpinTimer
var _prop_buffer := 0.0    # propellerBuffer
var _prop_used := false    # usedPropellerThisJump
var prop_drill := false    # drill
var _drill_buffer := 0.0   # propellerDrillBuffer
var _gp_start := 0.0       # groundpoundStartTimer
## Martillo/hielo (HandlePowerups de MvL): ProjectileVolleySize 2, ProjectileVolleyFrames 75,
## ProjectileDelayFrames 6, MaxProjecitles 6.
var _fireball_timer := 0.0
var _can_shoot := false


## QuantumUtils.Decrement: resta 1 si es mayor que 0; devuelve si ha quedado en 0.
static func _dec(v: int) -> Array:
	if v > 0:
		v -= 1
	return [v, v == 0]


## Física de la hélice como PlayerController.HandleMovement del MMIM. `vy` en px/f (positivo hacia
## arriba) tras la gravedad del DS; mientras vuela con la hélice se sustituye por la del MMIM.
func _propeller_step(on_floor: bool, vy: float, prev_vy: float) -> float:
	var down := input_enabled and Input.is_action_pressed("move_down")
	_prop_buffer = maxf(0.0, _prop_buffer - DT)
	var v := prev_vy / MVL_U   # u/s
	if on_floor:
		_prop_used = false
		if prop_flying and prop_timer < 0.5:
			prop_flying = false
			prop_timer = 0.0
		prop_drill = false
	# HandleGroundpoundStart: abajo mantenido 0,065 s en el aire.
	if down and not on_floor and not prop_drill:
		if _gp_start == 0.0:
			_gp_start = 0.065
		_gp_start = maxf(0.0, _gp_start - DT)
		if _gp_start == 0.0 and prop_flying and prop_timer < 0.2 and v < 4.5:
			prop_drill = true
			prop_timer = 0.0
	elif not down:
		_gp_start = 0.0
	if not prop_flying:
		return vy
	# Búfer del taladro: sin abajo se agota en 0,3 s y el taladro acaba.
	if not down:
		_drill_buffer = maxf(0.0, _drill_buffer - DT)
		if _drill_buffer <= 0.0:
			prop_drill = false
	else:
		_drill_buffer = 0.3
	if prop_timer > 0.0:
		v = PROP_LAUNCH_V - ((1.0 - prop_timer / 0.4) * PROP_LAUNCH_V if prop_timer < 0.4 else 0.0)
	if input_enabled and Input.is_action_pressed("run") and v < -0.1 and not prop_drill \
			and state != State.WALL_SLIDE and prop_spin < PROP_SPIN_TIME / 4.0:
		prop_spin = PROP_SPIN_TIME
		PortCatalog.sfx("helice_giro")  # sonido 58
	# Velocidades límite.
	if prop_drill:
		velocity.x = 0.0
		v = -DRILL_V
	else:
		var htv := WALK_MAX_1 * 1.18 + prop_timer * 2.0
		velocity.x = clampf(velocity.x / F / MVL_U, -htv, htv) * MVL_U * F
		v = maxf(v, -(PROP_SPIN_FALL if prop_spin > 0.0 else PROP_FALL))
	prop_timer = maxf(0.0, prop_timer - DT)
	prop_spin = maxf(0.0, prop_spin - DT)
	# Paso de Rigidbody2D: gravedad flyingGravity.
	v -= G_FLYING * DT
	return v * MVL_U



var in_shell := false
## MvL: WalkMaxVelocity[3] 5,625 u/s × WalkBlueShellMultiplier[0] 0,9 = 5,0625 u/s (1 u = 32 px).
const SHELL_SPEED := 5.0625 * 32.0 / 60.0
var _old_power := ""

func power() -> String:
	return "fire" if fire else ("ice" if ice else ("leaf" if leaf else ("shell" if blue else ("hammer" if hammer else ("propeller" if propeller else ("mini" if mini else ""))))))


func get_power(kind: String) -> void:
	if power() == kind:
		return
	_old_power = power()
	fire = kind == "fire"
	ice = kind == "ice"
	leaf = kind == "leaf"
	blue = kind == "shell"
	hammer = kind == "hammer"
	propeller = kind == "propeller"
	mini = kind == "mini"
	prop_timer = 0.0
	prop_spin = 0.0
	_prop_used = false
	prop_drill = false
	prop_flying = false
	if mini:
		size = Size.SMALL
		model_scale = 0.5
		_apply_hitbox()
	elif size == Size.SMALL:
		size = Size.BIG
		_apply_hitbox()
	if not mini and model_scale < 1.0:
		model_scale = 2.0 if size == Size.BIG else 1.0
	# Mismo sonido de poder para todos (el que ya tenía la flor de hielo), salvo el minichampiñón,
	# que en el original suena SE_PLY_CHANGE_MAME (en el Wii, el mismo nombre).
	if mini:
		PortSound.se("SE_PLY_CHANGE_MAME")
	else:
		PortCatalog.sfx("coger_poder")
	fire_flash = 0
	shrunk.emit()  # misma congelación del mundo
	grew.emit()


var throw_air := false
var _throw_cool := 0
var _fb_delay := 0
## Parpadeo de paleta al ganar o perder el fuego (medido): -1 = sin parpadeo.
var fire_flash := -1

func _spawn_fireball() -> void:
	var fb := PortFireball.new()
	fb.dir = facing
	fb.position = global_position + Vector2(facing * 14.167, -9.121)
	get_parent().add_child(fb)
	PortSound.se("SE_PLY_THROW_FIRE")


## Medido: durante la pausa de 43 fotogramas los colores alternan: 5 fotogramas los nuevos, luego
## 6 y 6 viejos/nuevos, y desde el fotograma 35 se quedan los nuevos.
## Poder que se ve (con el mismo parpadeo entre el viejo y el nuevo al cambiar).
func shown_power() -> String:
	if fire_flash < 0 or fire_flash >= 35:
		return power()
	var new_pal := fire_flash < 5 or ((fire_flash - 5) / 6) % 2 == 1
	return power() if new_pal else _old_power


func shows_fire_palette() -> bool:
	if fire_flash < 0 or fire_flash >= 35:
		return fire
	var new_pal := fire_flash < 5 or ((fire_flash - 5) / 6) % 2 == 1
	return fire if new_pal else not fire


func stomp_bounce() -> void:
	# Medido: rebote de 3,9375 px/f y gravedad normal (no la de salto pulsado).
	velocity.y = -STOMP_BOUNCE
	_air_stomps += 1
	bounced = _air_stomps >= 2
	# Medido: el rebote sigue las reglas del salto (gravedad suave mientras se mantiene salto).
	_no_hold = false
	if state == State.POUND_FALL:
		velocity.y = -STOMP_BOUNCE
		state = State.NORMAL


func grow() -> void:
	if size == Size.BIG:
		return
	size = Size.BIG
	state = State.GROWING
	_state_t = 0.0
	_apply_hitbox()
	PortCatalog.sfx("coger_poder")  # mismo sonido de poder que los demás
	grew.emit()


func mega() -> void:
	if mega_frames > 0 or state == State.MEGA_GROW:
		mega_frames = MEGA_FRAMES
		return
	model_scale = 2.0 if size == Size.BIG else 1.0
	size = Size.BIG
	crouching = false
	state = State.MEGA_GROW
	mega_meter = 0
	_meter_target = 0
	_meter_events.clear()
	PortSound.se("SE_PLY_CHANGE_BIGGEST")
	PortSound.bgm("BGM_HUGE")
	_state_frames = 0
	velocity = Vector2.ZERO
	mega_freeze.emit(MEGA_GROW_FRAMES)


func _start_mega_shrink() -> void:
	# Medido (partida 4): al acabar, el medidor se cambia por tantos champiñones 1-UP como casillas (redondeando hacia arriba).
	var n := mini(int(ceil(float(_meter_target) / 20.0)), 5)
	if n > 0:
		mega_award.emit(n)
	mega_done_music.emit()
	PortSound.se("SE_PLY_CHANGE_SMALL")
	state = State.MEGA_SHRINK
	_state_frames = 0
	velocity = Vector2.ZERO
	_apply_hitbox()
	mega_freeze.emit(MEGA_SHRINK_FRAMES)


func is_mega() -> bool:
	return mega_frames > 0


## Medido (partida 4): el original suma los 10 puntos del bloque roto 2 fotogramas después de romperlo.
func _late_score(w: Node, pts: int) -> void:
	await get_tree().physics_frame
	await get_tree().physics_frame
	if is_instance_valid(w):
		w.add_score(pts)


func _mega_smash() -> void:
	# Mega Mario rompe los bloques que va a tocar este fotograma (no lo frenan: medido, la
	# velocidad sigue igual). Ladrillo: +10 puntos (medido); los bloques con contenido lo sueltan.
	var params := PhysicsShapeQueryParameters2D.new()
	var r := RectangleShape2D.new()
	# Zona que va a ocupar este fotograma. Por debajo solo si cae (de pie no rompe el suelo de bloques).
	var mv := velocity / F
	var zt := global_position.y - MEGA_H - 1.0 + minf(mv.y, 0.0)
	var zb := global_position.y - 0.5 + maxf(mv.y, 0.0)
	r.size = Vector2(MEGA_HALF_W * 2.0 + SMASH_PAD + absf(mv.x) * SMASH_LEAD * 2.0, zb - zt)
	params.shape = r
	params.transform = Transform2D(0.0, Vector2(global_position.x + mv.x * SMASH_LEAD, (zt + zb) / 2.0))
	params.collision_mask = 1
	params.exclude = [get_rid()]
	var w := get_parent()
	for hit in get_world_2d().direct_space_state.intersect_shape(params, 32):
		var c = hit.collider
		if c is PortBlock and not c.is_queued_for_deletion() and not c.get_meta("smashed", false):
			c.set_meta("smashed", true)
			if OS.get_environment("MLOG") != "": print("SMASH ", Engine.get_physics_frames() - 9, " block ", c.global_position, " ", c.contents, " kind ", c.kind)
			# Medido: cayendo sobre bloques, se apoya 3 px dentro de ellos (vy = 0) y se hunde
			# 0,34375 px/f durante 4 fotogramas más mientras se rompen.
			_mega_broken.append([c.global_position.y, c.global_position.x + 8.0, Engine.get_physics_frames(), 8.0])
			if c.contents != "mega" and c.kind != PortBlock.Kind.HIDDEN:
				add_meter(1)
			# Medido (partida 4): romper un bloque a más de 2,75 px/f deja la velocidad en 2,75.
			if c.kind != PortBlock.Kind.HIDDEN and c.global_position.y < global_position.y - 8.0:
				_smash_cap = true
			if c.kind != PortBlock.Kind.HIDDEN and c.contents != "mega" and w and w.has_method("add_score"):
				_late_score(w, 10)
			c.smash()
		elif c is PortPipe and not c.get_meta("smashed", false):
			c.set_meta("smashed", true)
			if OS.get_environment("MLOG") != "": print("SMASH ", Engine.get_physics_frames() - 9, " pipe ", c.global_position)
			# Medido (partida 4): una tubería rota de lado llena 10 casillas del medidor; aterrizando encima, ninguna.
			if global_position.y > c.global_position.y + 8.0:
				add_meter(10)
			# Igual que los bloques: la tubería rota bajo los pies sirve de apoyo (medido en la partida 4).
			_mega_broken.append([c.global_position.y, c.global_position.x + 16.0, Engine.get_physics_frames(), 16.0, true])
			c.smash()
	# Bloques rotos hace poco bajo los pies: sirven de apoyo un momento (3 px dentro).
	var now := Engine.get_physics_frames()
	var keep := []
	for b in _mega_broken:
		if now - int(b[2]) <= 2:
			keep.append(b)
			var top: float = b[0]
			var feet := global_position.y
			if velocity.y > 0.0 and absf(float(b[1]) - global_position.x) < MEGA_HALF_W + float(b[3]) \
					and top + 3.0 > feet and top + 3.0 <= feet + velocity.y / F:
				var ly := top + (3.25 if b.size() > 4 else 3.0)
				_mega_land_y = ly if is_nan(_mega_land_y) else minf(_mega_land_y, ly)
				if b.size() > 4:
					_mega_pipe_land = true
	_mega_broken = keep


## Estrella: invencible 10 s (por defecto). Los enemigos que toca mueren (ver walker.gd).
func star(seconds := 10.0) -> void:
	star_t = seconds
	PortCatalog.sfx("estrella_musica")  # música de estrella del ROM


func is_star() -> bool:
	return star_t > 0.0


## Retroceso (`Knockback` del MMIM: knockback = true, knockbackTimer = 0,5 s): salto corto hacia atrás
## sin control hasta tocar el suelo. `from_x` = posición X de quien golpea.
func knock(from_x: float) -> void:
	if state == State.DEAD or state == State.GOAL or knockback or star_t > 0.0 or mega_frames > 0:
		return
	var dir := 1 if global_position.x >= from_x else -1
	knockback = true
	knock_t = 0.5
	_knock_input = input_enabled
	input_enabled = false
	crouching = false
	prop_flying = false
	prop_drill = false
	velocity = Vector2(dir * KNOCK_VX, KNOCK_VY)
	facing = dir  # HandleFacingDirection del MMIM: en retroceso facingRight = velocidad x > 0


func damage() -> void:
	if holding:
		drop_held(false)
	if mega_frames > 0 or star_t > 0.0:
		return
	if invulnerable > 0.0 or state == State.DEAD or state == State.GOAL:
		return
	if in_shell:
		return  # dentro del caparazón no le hacen daño (lo arrolla todo)
	if mini:
		kill()
		return
	if fire or ice or leaf or blue or hammer or propeller:
		_old_power = power()
		hammer = false
		propeller = false
		fire = false
		ice = false
		leaf = false
		blue = false
		invulnerable = INVULN_FRAMES / 60.0
		PortSound.se("SE_PLY_CHANGE_SMALL")
		fire_flash = 0
		shrunk.emit()
	elif size == Size.BIG:
		size = Size.SMALL
		crouching = false
		_apply_hitbox()
		# Medido: el juego entero se para 44 fotogramas mientras Mario encoge y después sigue
		# con la misma velocidad que llevaba.
		invulnerable = INVULN_FRAMES / 60.0
		PortSound.se("SE_PLY_CHANGE_SMALL")
		shrunk.emit()
	else:
		kill()


const DEATH_WIPE_ENEMY := 118
const DEATH_WIPE_PIT := 131
var _pit_death := false


## Caída al vacío (medido, partida 5): muere cuando los pies pasan 54 px del fondo del nivel y se
## queda congelado ahí.
func kill_pit() -> void:
	if state == State.DEAD:
		return
	_pit_death = true
	kill()
	position.y += 2.0  # kill() lo sube 2 px; en la caída no


func kill() -> void:
	if state == State.DEAD:
		return
	state = State.DEAD
	_state_t = 0.0
	_state_frames = 0
	PortSound.se("SE_PLY_DOWN")
	dying.emit()
	velocity = Vector2.ZERO
	position.y -= 2.0  # el original sube a Mario 2 px al morir
	_shape.set_deferred("disabled", true)
	_foot.set_deferred("disabled", true)
	_head.set_deferred("disabled", true)


var _goal_x := 0.0
var input_axis := 0.0
var skid_state := 0  # 0 nada, 1 derrapando, 2 parado girando (turn), 3 arrancando (trned)
var _skid_dir := 0.0
var _skid_t := 0  # dirección pulsada este fotograma (la vista la usa para elegir animación)
var _goal_bottom := 0.0
var _goal_phase := 0

## Meta (medido en la partida completa del original):
## - Al tocar el mástil, el centro de Mario se pone en el mástil y se queda agarrado 119 fotogramas
##   (bajando hasta la base si lo cogió alto).
## - Salta: 1,5 px/f en x, 4,5 px/f hacia arriba, gravedad 0,25, caída máxima 4.
## - Al aterrizar: pose; a los 183 fotogramas anda a 1,5 px/f hasta la puerta del castillo (+216 px).
const GOAL_HOLD := 120
const GOAL_SLIDE := 1.5      # medido: se queda quieto 20 fotogramas y baja a 1,5 px/f
const GOAL_GRAB_HOLD := 20
const GOAL_WALK_AT := 183
const GOAL_DOOR := 216.0
var goal_phase := 0
var goal_t := 0
var goal_done := false

func start_goal(pole_x: float, ground_y: float) -> void:
	state = State.GOAL
	_goal_x = pole_x
	_goal_bottom = ground_y
	goal_phase = 0
	goal_t = 0
	velocity = Vector2.ZERO
	facing = 1


func _goal_step(_delta: float) -> void:
	goal_t += 1
	match goal_phase:
		0:
			global_position.x = _goal_x  # medido: se pega al mástil el fotograma siguiente
			if goal_t > GOAL_GRAB_HOLD:
				global_position.y = move_toward(global_position.y, _goal_bottom, GOAL_SLIDE)
			if goal_t >= GOAL_HOLD and is_equal_approx(global_position.y, _goal_bottom):
				goal_phase = 1
				goal_t = 0
				velocity = Vector2(1.5, -4.5) * F
		1:
			velocity.y = minf(velocity.y + 0.25 * F, MAX_FALL * F)
			global_position.x += velocity.x / F
			var c := move_and_collide(Vector2(0, velocity.y / F))
			if c and c.get_normal().y < -0.6:
				velocity = Vector2.ZERO
				goal_phase = 2
				goal_t = 0
		2:
			if goal_t >= GOAL_WALK_AT:
				goal_phase = 3
				goal_t = 0
		3:
			velocity = Vector2(1.5 * F, 0)
			global_position.x = minf(global_position.x + 1.5, _goal_x + GOAL_DOOR)
			if global_position.x >= _goal_x + GOAL_DOOR:
				velocity = Vector2.ZERO
				goal_phase = 4
				goal_done = true


## Entra o sale de una tubería: espera `wait` fotogramas y luego se mueve `dist` px en `dir`.
func start_pipe(dir: Vector2, dist: float, wait: int = 0, walk := false, center_x := NAN, snd := true) -> void:
	if snd:
		PortSound.se("SE_PLY_DOKAN_IN_OUT")
	state = State.PIPE
	_pipe_center = center_x
	_pipe_center_speed = 1.0
	_door = false
	velocity = Vector2.ZERO
	crouching = false
	_apply_hitbox()
	_pipe_vel = dir * PIPE_SPEED
	_pipe_left = dist
	_pipe_wait = wait
	pipe_walk = walk
	z_index = -1
	_shape.set_deferred("disabled", true)
	_foot.set_deferred("disabled", true)
	_head.set_deferred("disabled", true)


## Puerta: MEDIDO (melonDS, A08_1 e I02_1): al pulsar arriba se abre la puerta; a los 15 f Mario
## anda al centro a 2 px/f y se queda allí (el mundo lo oscurece y lo esconde).
func start_door(center_x: float) -> void:
	start_pipe(Vector2.ZERO, 0.0, 15, false, center_x, false)
	_pipe_center_speed = 2.0
	_door = true
	facing = 1 if center_x >= position.x else -1


## Los enemigos se paran mientras Mario se mueve dentro de una tubería (medido, partida 5), pero no
## durante la espera al empezar una zona saliendo de una tubería (medido, A01_3: los Goombas andan).
func pipe_frozen() -> bool:
	return state == State.PIPE and _pipe_wait <= 0


func end_pipe() -> void:
	state = State.NORMAL
	_door = false
	z_index = 0
	pipe_walk = false
	_shape.set_deferred("disabled", false)
	_foot.set_deferred("disabled", false)
	_head.set_deferred("disabled", false)


func _pipe_step() -> void:
	if _pipe_wait > 0:
		_pipe_wait -= 1
		return
	if not is_nan(_pipe_center) and absf(position.x - _pipe_center) > 0.01:
		position.x = move_toward(position.x, _pipe_center, _pipe_center_speed)  # se centra a 1 px/f
		pipe_walk = _door
		return
	if _door:
		pipe_walk = false
	if _pipe_left <= 0.0:
		return
	var step := minf(_pipe_left, _pipe_vel.length())
	position += _pipe_vel.normalized() * step
	_pipe_left -= step
	if _pipe_left <= 0.0:
		pipe_done.emit()


## Medido en el original: si Mario choca con el borde de un bloque y sus pies están a pocos
## píxeles por debajo de la parte de arriba, el juego lo sube encima en vez de frenarlo.
const STEP_UP := 4.0
var _step_top := NAN
var _head_collider: Object = null
var _bonk := false
# Medido al salir andando de un borde: el primer fotograma baja 2,34375 px, luego cae a
# 0,34375 px/f durante 4 fotogramas sin gravedad y después sigue la gravedad normal.
var _ledge_hold := 0
var _virtual_floor := false
var _slide_linger := 0
var _air_wall := false
var _air_wall_prev := 0
var _slide_dir := 0
var _air_was_jump := false  # medido: el doble salto solo sale si se aterriza de un salto, no de una caída
var _slope_cos := 1.0
var _land_lock := 0  # medido: tras ese choque, 6 fotogramas sin pasar de 0,0703 px/f  # tras chocar con el techo, el primer paso usa la gravedad fuerte (medido)

func _step_up() -> void:
	var dx := velocity.x / F
	if absf(dx) < 0.01:
		return
	var motion := Vector2(dx, 0.0)
	var kc := KinematicCollision2D.new()
	if not test_move(global_transform, motion, kc):
		return
	if absf(kc.get_normal().x) < 0.7:
		return
	# Sube los pies exactamente hasta el borde superior del bloque (medido: 416 desde 417,77).
	var top := kc.get_position().y
	var cs = kc.get_collider_shape()
	if cs is CollisionShape2D and cs.shape is RectangleShape2D:
		top = cs.global_position.y - cs.shape.size.y / 2.0
	elif cs is CollisionPolygon2D:
		return
	var d := position.y - top
	if d <= 0.0 or d > STEP_UP:
		return
	var t := global_transform.translated(Vector2(0, -d - 0.02))
	if test_move(global_transform, Vector2(0, -d - 0.02)) or test_move(t, motion):
		return
	# En el original los pies quedan justo en el borde tras el movimiento de ese fotograma.
	position.y = top - 0.02
	_step_top = top - 0.02


func _floor_probe(half: float) -> bool:
	var params := PhysicsShapeQueryParameters2D.new()
	var r := RectangleShape2D.new()
	# Medido: asimétrico. Saliendo por la izquierda de un borde cae con el borde a 4,5 px a su
	# derecha (partida 3); hacia la derecha sigue de pie hasta 5 px (partida 1).
	r.size = Vector2(half * 2.0 - 1.0, 1.0)
	params.shape = r
	params.transform = Transform2D(0.0, global_position + Vector2(-0.5, 0.6))
	params.collision_mask = 1
	params.exclude = [get_rid()]
	for hit in get_world_2d().direct_space_state.intersect_shape(params, 8):
		var body = hit.collider
		if body is CollisionObject2D:
			var owner_id: int = body.shape_find_owner(hit.shape)
			var o = body.shape_owner_get_owner(owner_id)
			if o is CollisionShape2D and o.one_way_collision:
				continue  # bloques ocultos: solo chocan desde abajo
		return true
	return false


## ¿Está Mario sobre el final de una pendiente? (ahí el escalón es solo de la aproximación)
func _on_slope_edge() -> bool:
	var params := PhysicsShapeQueryParameters2D.new()
	var r := RectangleShape2D.new()
	r.size = Vector2(16, 8)
	params.shape = r
	params.transform = Transform2D(0.0, global_position + Vector2(0, 4.0))
	params.collision_mask = 1
	params.exclude = [get_rid()]
	for hit in get_world_2d().direct_space_state.intersect_shape(params, 8):
		var body = hit.collider
		if body is CollisionObject2D:
			var owner_id: int = body.shape_find_owner(hit.shape)
			if body.shape_owner_get_owner(owner_id) is CollisionPolygon2D:
				return true
	return false


## Normal de la pendiente bajo el centro de Mario (o cero si está en llano).
func _slope_normal() -> Vector2:
	var q := PhysicsRayQueryParameters2D.create(global_position + Vector2(0, -2), global_position + Vector2(0, 6), 1, [get_rid()])
	var hit := get_world_2d().direct_space_state.intersect_ray(q)
	if hit.is_empty():
		return Vector2.ZERO
	var nn: Vector2 = hit.normal
	return nn if absf(nn.x) > 0.05 else Vector2.ZERO


func _push_head_down(vy: float) -> float:
	var h := height()
	var params := PhysicsShapeQueryParameters2D.new()
	var probe := RectangleShape2D.new()
	probe.size = Vector2(1.5, FOOT_H)  # medido: ±0,75 px de cabeza
	params.shape = probe
	params.transform = Transform2D(0.0, global_position + _head.position)
	params.collision_mask = 1
	params.exclude = [get_rid()]
	var lowest := -INF
	var hit_body = null
	for hit in get_world_2d().direct_space_state.intersect_shape(params, 8):
		var body = hit.collider
		if not (body is CollisionObject2D):
			continue
		var o = body.shape_owner_get_owner(body.shape_find_owner(hit.shape))
		if o is CollisionShape2D and o.shape is RectangleShape2D:
			if o.one_way_collision:
				continue
			var bottom: float = o.global_position.y + o.shape.size.y / 2.0
			if bottom > lowest:
				lowest = bottom
				hit_body = body
	if hit_body == null or lowest - (global_position.y - h) > FOOT_H:
		return vy
	position.y = lowest + h + 0.02
	# Medido: subiendo deprisa es un cabezazo normal (velocidad 0 y el primer paso de caída con
	# 0,34375); casi en el punto más alto, la velocidad sigue menos 0,34375 (0,15625 → −0,1875).
	var hard := vy < -1.0 * F
	if hard:
		vy = 0.0
		_bonk = true
	elif vy < 0.0:
		vy += G_HIGH * F
	# Medido (fotograma 1218 de la partida 1): metida tras avanzar, cuenta como golpe aunque suba despacio.
	if hit_body.has_method("hit_from_below"):
		hit_body.hit_from_below(self)
	return vy


## Super Hoja (traje de tanuki de MiiBumm's Mega Item Mod): coletazo con Y y planeo manteniendo A al
## caer. En MMIM no vuela (su Animator solo tiene coletazo y planeo). Los valores no están medidos.
var _float_snd := 0
const LEAF_GLIDE := 1.25 * 32.0 / 60.0  # caída máxima planeando: terminalVelocity −1,25 u/s de MMIM (1 u = 32 px)
const TAIL_TIME := 17          # duración del coletazo: su animación (26 fotogramas) a ×1,5
const TAIL_REACH := 24.0       # coletazo de MMIM: caja de 0,5 × 0,139 u a escala 3 = 48 × 13 px
var tail_t := 0
var _tail_cool := 0


## Caparazón azul: corriendo a toda velocidad se mete en el caparazón y se desliza a velocidad fija,
## rebota en las paredes, rompe bloques de lado y arrolla enemigos. Sale al soltar correr o al saltar.
func _shell_step(run: bool, jump_pressed: bool, on_floor: bool, axis: float) -> void:
	var was := in_shell
	if not blue or state != State.NORMAL or mega_frames > 0:
		in_shell = false
	elif not in_shell:
		if OS.get_environment("SHLOG") != "": print("SH ", on_floor, run, axis, facing, velocity.x / F)
		if on_floor and run and axis != 0.0 and signf(axis) == facing and absf(velocity.x / F) >= RUN_MAX / F - 0.01:
			in_shell = true
			PortCatalog.sfx("caparazon_azul_entrar")
	elif (not run or jump_pressed) and not _blocked_above():
		in_shell = false
	if in_shell != was:
		_apply_hitbox()
	if in_shell:
		var me := Rect2(global_position.x - 9.0, global_position.y - 16.0, 18.0, 16.0)
		for e in get_tree().get_nodes_in_group("enemies"):
			if e is PortWalker and e.active and e.mode != PortWalker.Mode.DEAD:
				if me.intersects(Rect2(e.global_position.x - 7.0, e.global_position.y - 16.0, 14.0, 16.0)):
					var w := get_parent()
					if w and w.has_method("add_score"):
						w.add_score(200, e.global_position + Vector2(-8, -36))
					PortSound.se("SE_EMY_KAME_HIT_1")
					e.knock_out(facing, false)


func _leaf_input() -> void:
	if not leaf:
		tail_t = 0
		return
	if _tail_cool > 0:
		_tail_cool -= 1
	if tail_t > 0:
		tail_t -= 1
		_tail_hits()
	elif input_enabled and Input.is_action_just_pressed("run") and state == State.NORMAL and not crouching and _tail_cool == 0:
		tail_t = TAIL_TIME
		_tail_cool = TAIL_TIME + 4
		PortCatalog.sfx("hoja_coletazo")
		_tail_hits()


## El coletazo golpea enemigos y bloques a los lados (zona baja del cuerpo).
func _tail_hits() -> void:
	var me := Rect2(global_position.x - TAIL_REACH, global_position.y - 14.5, TAIL_REACH * 2.0, 13.0)
	for e in get_tree().get_nodes_in_group("enemies"):
		if e is PortWalker and e.active and e.mode != PortWalker.Mode.DEAD:
			var er := Rect2(e.global_position.x - 7.0, e.global_position.y - 16.0, 14.0, 16.0)
			if me.intersects(er):
				var w := get_parent()
				if w and w.has_method("add_score"):
					w.add_score(200, e.global_position + Vector2(-8, -36))
				PortSound.se("SE_EMY_KAME_HIT_1")
				# Como en SMB3: el coletazo voltea al enemigo y cae de la pantalla (sin humo).
				e.knock_out(int(signf(e.global_position.x - global_position.x)) if e.global_position.x != global_position.x else facing, false)
	if tail_t == TAIL_TIME - 4:  # a mitad del giro: golpea un bloque pegado delante
		var q := PhysicsPointQueryParameters2D.new()
		q.position = global_position + Vector2(facing * 20.0, -14.0)  # MMIM: InteractWithTile a (0,63; 0,45) u
		q.collision_mask = 1
		for h in get_world_2d().direct_space_state.intersect_point(q, 4):
			var c = h.collider
			if c and c.has_method("hit_from_below"):
				c.hit_from_below(self)
				break




## Martillo: pulsar correr lanza un martillo (volea de 2, 6 fotogramas de retardo, 75 de pausa).
## Sonido del taladro (`propellermushroom_drill`, largo): suena mientras dura el taladro y se corta al acabar.
var _drill_player: AudioStreamPlayer

func _drill_sound(on: bool) -> void:
	if OS.get_environment("DRILLLOG") != "" and on != (_drill_player != null and _drill_player.playing):
		print("DRILL ", Engine.get_physics_frames(), " ", on, " floor=", is_on_floor())
	if on:
		if _drill_player == null:
			var st := PortModAssets.sfx("propellermushroom_drill")
			if st == null:
				PortSound.se("SE_PLY_SPIN_JUMP_M")
				return
			_drill_player = AudioStreamPlayer.new()
			if st is AudioStreamWAV:
				st = st.duplicate()
				(st as AudioStreamWAV).loop_mode = AudioStreamWAV.LOOP_FORWARD
				(st as AudioStreamWAV).loop_end = (st as AudioStreamWAV).data.size() / (4 if (st as AudioStreamWAV).stereo else 2)
			_drill_player.stream = st
			add_child(_drill_player)
		if not _drill_player.playing:
			_drill_player.play()
	elif _drill_player and _drill_player.playing:
		_drill_player.stop()


func _hammer_input() -> void:
	# ActivatePowerupAction del MMIM (martillo, estado 16; flor de hielo, estado 5).
	_fireball_timer = maxf(0.0, _fireball_timer - 1.0 / 60.0)
	if not (hammer or ice) or not input_enabled or state != State.NORMAL or mega_frames > 0:
		return
	if not Input.is_action_just_pressed("run"):
		return
	# No dispara en pared, aplastamiento, triple salto, taladro, agachado o deslizándose.
	if state == State.WALL_SLIDE or triple_jump or prop_drill or crouching or in_shell:
		return
	# Cuenta los proyectiles propios (FireballMover): con 4 no dispara.
	var cur := get_tree().get_nodes_in_group("hammers").size() + get_tree().get_nodes_in_group("iceballs").size()
	if cur >= 4:
		return
	if cur <= 1:
		_fireball_timer = 1.25
		_can_shoot = cur == 0
	elif _fireball_timer <= 0.0:
		_fireball_timer = 1.25
		_can_shoot = true
	elif _can_shoot:
		_can_shoot = false
	else:
		return
	# Sale de body.position + (±0,5; 0,3) u; el sentido es facingRight xor "turnaround".
	var d := facing * (-1 if skid_state != 0 else 1)
	var at := global_position + Vector2(d * 0.5 * 32.0, -0.3 * 32.0)
	if hammer:
		var h := PortHammer.new()
		h.dir = d
		h.up = Input.is_action_pressed("move_up")  # joystick.y > 0,5 → prefab HammerUp
		h.position = at
		get_parent().add_child(h)
		PortCatalog.sfx("lanzar_fuego")  # sonido 44 del MMIM (Powerup_Fireball_Shoot)
	else:
		# Si la casilla del punto de salida es sólida solo sale la partícula de pared.
		var q := PhysicsPointQueryParameters2D.new()
		q.position = at
		q.collision_mask = 1
		if get_world_2d().direct_space_state.intersect_point(q, 1).is_empty():
			var ib := PortIceball.new()
			ib.dir = d
			ib.position = at
			ib.speed += absf(velocity.x) / F / MVL_U / 3.0  # data[1] = velocity.x de Mario
			get_parent().add_child(ib)
		PortCatalog.sfx("lanzar_hielo")  # sonido 47 del MMIM
	throw_air = not is_on_floor()
	throw_t = 12 if throw_air else 20


## Giro en el aire (Twirl del MMIM, ActivatePowerupAction cuando el poder no tiene acción propia: pequeño,
## grande, mini y caparazón azul). No en el suelo, nadando, en la pared, trepando, machacando, cargando ni
## con otro giro en curso. Twirl(): sonido 107, twirlbuffer = 0,4 s y, si cae, vy /= 12.
var twirl_t := 0.0
const TWIRL_TIME := 0.4  # twirlbuffer del MMIM (la vuelta completa se da en este tiempo)


func _twirl_input() -> void:
	twirl_t = maxf(0.0, twirl_t - 1.0 / 60.0)
	if fire or ice or hammer or leaf or propeller or mega_frames > 0 or not input_enabled:
		return
	if not Input.is_action_just_pressed("run") or state != State.NORMAL or is_on_floor() or in_water \
			or twirl_t > 0.0 or holding or knockback or prop_drill or belly_slide:
		return
	twirl_t = TWIRL_TIME
	PortCatalog.sfx("giro_aire")
	if velocity.y > 0.0:  # cayendo (en Unity vy < 0)
		velocity.y /= 12.0


## Hélice (StartPropeller del MMIM): pulsar la acción la lanza si no se ha usado en este salto y el
## búfer de 1,5 s se ha agotado; vy = 6 u/s, propellerTimer = 1 s; desde el suelo sube 0,15 u.
func _propeller_input(_down: bool, _jump_pressed: bool) -> void:
	if not propeller or not input_enabled or state != State.NORMAL or mega_frames > 0:
		return
	if Input.is_action_just_pressed("run") and not _prop_used and _prop_buffer <= 0.0:
		prop_timer = 1.0
		_prop_buffer = 1.5
		_prop_used = true
		prop_flying = true
		prop_drill = false
		crouching = false
		double_jump = false
		triple_jump = false
		_coyote = 0.0
		velocity.y = -PROP_LAUNCH_V * MVL_U * F
		if is_on_floor():
			global_position.y -= 0.15 * 32.0
		PortCatalog.sfx("helice_inicio")  # sonido 59




## Gravedad del Mini Champiñón (HandleMovement del MMIM): gravityModifier 0,27.
## Subiendo a más de 2,5 u/s: con salto mantenido slowriseGravity 1,05; si no normalGravity 3,25 × 1,5 × 0,27.
## Si no: 3,25 × 0,27 / 1,2. Aceleración 9,81 × escala; velocidad límite −7,5 × 0,625.
const TV_MINI := -7.5 * 0.625

func _mini_gravity(prev_vy: float) -> float:
	var v := prev_vy / MVL_U
	var gm := 0.27
	var scale_: float
	if v > 2.5:
		scale_ = 1.05 if _jump_held else 3.25 * 1.5 * gm
	else:
		scale_ = 3.25 * (gm / 1.2)
	v = maxf(v, TV_MINI)
	v -= 9.81 * scale_ * DT
	return v * MVL_U


# ---------------------------------------------------------------------------------------------
# Trepar (planta trepadora, sprite 315) y cargar objetos (MMIM: `climbing`/`climb-moving`,
# `holding`/`head carry`/`throw` del Animator).
const CLIMB_UP := 1.25      # px/f
const CLIMB_DOWN := 1.5
const CLIMB_X_SPEED := 0.6
var vine: Node2D = null
var climb_moving := false
var _vine_cool := 0
var holding := false
var held: Node = null
var head_carry := false
var throw_n := 0            # sube con cada lanzamiento (el visor lo convierte en el disparador `throw`)


func _vine_at() -> Node2D:
	var pt := global_position + Vector2(0, -height() * 0.5)
	for v in get_tree().get_nodes_in_group("vines"):
		if v.has_method("grab_rect") and (v.grab_rect() as Rect2).has_point(pt):
			return v
	return null


func _try_climb() -> void:
	if _vine_cool > 0:
		_vine_cool -= 1
		return
	if state != State.NORMAL and state != State.WALL_SLIDE:
		return
	if not input_enabled or holding or not Input.is_action_pressed("move_up") or in_shell or mega_frames > 0:
		return
	var v := _vine_at()
	if v == null:
		return
	vine = v
	state = State.CLIMB
	velocity = Vector2.ZERO
	climb_moving = false
	crouching = false
	global_position.x = v.global_position.x
	_apply_hitbox()


func _climb_step(_delta: float) -> void:
	if vine == null or not is_instance_valid(vine):
		_end_climb()
		return
	var up := input_enabled and Input.is_action_pressed("move_up")
	var down := input_enabled and Input.is_action_pressed("move_down")
	var axis := Input.get_axis("move_left", "move_right") if input_enabled else 0.0
	if input_enabled and Input.is_action_just_pressed("jump"):
		# Salto desde la planta (hacia donde apunta el mando) y unos fotogramas sin volver a agarrarla.
		_jump_held = true
		velocity = Vector2(axis * 1.5 * F, -JUMP_CLIMB * F)
		_vine_cool = 18
		if axis != 0.0:
			facing = 1 if axis > 0.0 else -1
		_end_climb()
		return
	var dy := 0.0
	if up and not down:
		dy = -CLIMB_UP
	elif down and not up:
		dy = CLIMB_DOWN
	climb_moving = dy != 0.0
	var rect: Rect2 = vine.grab_rect()
	if dy < 0.0 and global_position.y - height() * 0.9 + dy < rect.position.y:
		dy = 0.0
		climb_moving = false
	if dy != 0.0:
		var c := move_and_collide(Vector2(0, dy))
		if c and dy > 0.0:
			_vine_cool = 6
			_end_climb()  # llega al suelo
			return
	if axis != 0.0:
		facing = 1 if axis > 0.0 else -1
	global_position.x = move_toward(global_position.x, vine.global_position.x, CLIMB_X_SPEED)
	velocity = Vector2.ZERO
	queue_redraw()


const JUMP_CLIMB := 4.0


func _end_climb() -> void:
	state = State.NORMAL
	vine = null
	climb_moving = false
	_apply_hitbox()


## Un objeto agarrable (caparazón parado) se coge pulsando correr; al soltar se lanza.
func pick_up(obj: Node) -> bool:
	if holding or state != State.NORMAL or not input_enabled:
		return false
	holding = true
	held = obj
	return true


func drop_held(thrown := true) -> void:
	if held != null and is_instance_valid(held) and held.has_method("released"):
		held.released(facing, thrown)
	if holding and thrown:
		throw_n += 1
	holding = false
	held = null
	head_carry = false


func _carry_step(run: bool) -> void:
	if not holding:
		return
	if held == null or not is_instance_valid(held) or state == State.DEAD:
		holding = false
		held = null
		return
	head_carry = input_enabled and Input.is_action_pressed("move_up")
	if not run or state != State.NORMAL:
		drop_held(state == State.NORMAL)
