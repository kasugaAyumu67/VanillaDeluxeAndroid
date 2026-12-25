class_name PortWalker
extends CharacterBody2D
## Enemigo caminante genérico. "goomba": se aplasta. "koopa": se vuelve caparazón
## que se puede patear. Dibujo provisional (los modelos 3D del ROM aún no se decodifican).

const F := 60.0
enum Mode { WALK, SHELL, SHELL_MOVING, DEAD }

var species := "goomba"
var stays_on_ledges := false
var mode := Mode.WALK
var dir := -1
var active := false
var _area := Area2D.new()
var _t := 0.0
var _kick_grace := 0.0
var _squashed := false
## Medido en el original (partida 3, caparazón):
## - Al pisarlo el caparazón sigue 2 fotogramas a 0,5 px/f y luego la velocidad se reduce a la mitad
##   cada fotograma hasta < 1/16 px/f, donde se para.
## - Patada: +200, sale a 3,25 px/f el fotograma siguiente; cae del borde por el centro con
##   gravedad 0,1875 px/f² (primer paso 0,8125), máx. 4.
## - Al chocar con otro enemigo (cajas ±8 y ±7 px): +200 y el enemigo sale despedido a 1 px/f en la
##   dirección del caparazón, con vy −3 y gravedad 0,1875; el caparazón sigue igual.
const SHELL_SPEED := 3.25
const SHELL_G := 0.1875
const SHELL_FALL_START := 0.625
const KNOCK_VY := -3.0
const KNOCK_VX := 1.0
var _shell_vx := 0.0
var carried_by: PortMario = null   # Mario lo lleva en las manos (correr pulsado)
var _decay_delay := 0
var _skip_move := 0
var _knocked := false
var _kv := Vector2.ZERO
var _vy := 0.0
var _fall_v := 0.0  # caída andando (px/f)
var _beat_seen := 0
var _ledge := false
var _ledge_v := 0.0
var _moved_frame := -1
var _shell_combo := 0
var _foot: CollisionShape2D
var _body: CollisionShape2D
const TURN_WAIT := 10
const DESPAWN_MARGIN := 96.0
const DESPAWN_WAIT := 18
var _frozen := 0
var _spawn_pos := Vector2.ZERO
var _turn_wait := 0
var _beat_stop := 0
var _turn_pause := 0
var _need_exit := false


func _ready() -> void:
	collision_layer = 4
	collision_mask = 1
	process_physics_priority = 20  # después de Mario y de la cámara
	floor_snap_length = 3.5
	floor_constant_speed = true  # medido: en las pendientes el Goomba sigue a 0,5 px/f en horizontal
	floor_max_angle = deg_to_rad(50)
	# Como Mario: cuerpo de ±6 px por encima de un pie estrecho (±3 px) que sigue las pendientes
	# por el centro (las pendientes se bajan 3·pendiente px en el constructor del nivel).
	var cs := CollisionShape2D.new()
	var r := RectangleShape2D.new()
	# El cuerpo empieza 7 px sobre el pie: en una cuesta de 45° su esquina no toca el llano de
	# arriba (A01_3: se apoyaba en él y bajaba a saltos).
	r.size = Vector2(12, 7)
	cs.shape = r
	cs.position = Vector2(0, -10.5)
	add_child(cs)
	_body = cs
	var fs := CollisionShape2D.new()
	var fr := RectangleShape2D.new()
	fr.size = Vector2(6, 4)
	fs.shape = fr
	fs.position = Vector2(0, -2)
	add_child(fs)
	_foot = fs
	_area.collision_layer = 0
	_area.collision_mask = 4  # Mario se comprueba a mano (touch_test), en el mismo fotograma
	var acs := CollisionShape2D.new()
	var ar := RectangleShape2D.new()
	# Medido: en el original Mario pisa al Goomba en cuanto sus pies bajan de ~20 px sobre el suelo.
	ar.size = Vector2(14, 20)
	acs.shape = ar
	acs.position = Vector2(0, -10.0)
	_area.add_child(acs)
	add_child(_area)
	_area.body_entered.connect(_on_body)
	add_to_group("enemies")
	_spawn_pos = position
	_build_views()


## En el original el Goomba y el Koopa son sprites 2D prerrenderizados (OBJ de 8 bpp), no
## modelos 3D: comprobado en la OAM del juego. Gráficos `obj/I_kuribo256_ncg.bin` (32×32,
## 8 fotogramas de andar, 4 fotogramas cada uno) y `obj/I_nokonoko256_ncg.bin` (16×32,
## 16 fotogramas, 3 cada uno); paleta `obj/I_enemy_ncl.bin` (0 verde, 1 rojo).
const KURIBO := "/obj/I_kuribo256_ncg.bin"
const NOKO := "/obj/I_nokonoko256_ncg.bin"
const ENEMY_NCL := "/obj/I_enemy_ncl.bin"
var _spr := Sprite2D.new()
var _frames := []
var _shell_frames := []
var _squash_tex: Texture2D
var _anim := 0


func _build_views() -> void:
	_spr.centered = false
	add_child(_spr)
	if species == "goomba":
		for k in 8:
			_frames.append(RomStore.get_obj_sprite(KURIBO, k * 16, 4, 4, ENEMY_NCL, 0))
		_squash_tex = RomStore.get_obj_sprite(KURIBO, 8 * 16, 4, 4, ENEMY_NCL, 0)
		_spr.position = Vector2(-16, -32)
	else:
		var pal := 1 if stays_on_ledges else 0
		for k in 16:
			_frames.append(RomStore.get_obj_sprite(NOKO, k * 8, 2, 4, ENEMY_NCL, pal))
		for j in 4:
			_shell_frames.append(RomStore.get_obj_sprite(NOKO, 16 * 8 + j * 4, 2, 2, ENEMY_NCL, pal))
		_spr.position = Vector2(-8, -32)
	_spr.texture = _frames[0]


func _physics_process(delta: float) -> void:
	_t += delta
	_kick_grace = maxf(0.0, _kick_grace - delta)
	var cam := get_viewport().get_camera_2d()
	if not active:
		# Medido en el original (cámara real de la RAM): aparece a 54 px del borde
		# de la pantalla de la DS (256 px).
		var left: float = cam.ds_left() if cam and cam.has_method("ds_left") else -INF
		var inside := global_position.x < left + 256.0 + 54.0 and global_position.x > left - 54.0
		if not inside:
			_need_exit = false
		# Tras desaparecer, el punto de aparición tiene que salir de la zona y volver a entrar
		# (medido, A05_1: el Koopa que desaparece por la izquierda no vuelve a salir en su sitio,
		# que sigue a la vista).
		if inside and not _need_exit:
			active = true
			# Medido: aparece mirando hacia Mario.
			var w := get_parent()
			var mm = w.get("mario") if w else null
			if mm and is_instance_valid(mm):
				dir = 1 if mm.global_position.x > global_position.x else -1
			return  # medido: en el fotograma en que aparece todavía no se mueve
		else:
			return
	# Medido (partida 5): mientras Mario entra o sale de una tubería los enemigos no se mueven.
	var wm = get_parent().get("mario") if get_parent() else null
	if wm and is_instance_valid(wm) and wm.pipe_frozen():
		return
	_moved_frame = Engine.get_physics_frames()
	if carried_by != null:
		_carried_step()
		return
	if mode != Mode.DEAD and cam and cam.has_method("ds_left"):
		# Medido (partida 3): a más de 96 px fuera de la pantalla de la DS se queda congelado;
		# 18 fotogramas después desaparece y su punto de aparición vuelve a estar disponible.
		var l: float = cam.ds_left()
		if _frozen > 0 or l - global_position.x > DESPAWN_MARGIN or global_position.x - (l + 256.0) > DESPAWN_MARGIN:
			_frozen += 1
			visible = false
			if _frozen > DESPAWN_WAIT:
				_respawn_reset()
				_need_exit = true
				_physics_process(delta)
			return
	if mode == Mode.DEAD:
		if _knocked:
			_kv.y += SHELL_G
			position += _kv
			# Medido (bola de fuego, 1-1): el enemigo despedido gira 11,25° por fotograma (ángulo en la RAM: 2048/65536) hacia donde sale.
			_spr.rotation += deg_to_rad(11.25) * signf(_kv.x if _kv.x != 0.0 else 1.0)
		if _t > 1.5:
			queue_free()
		return
	if _skip_move > 0:
		# El original mueve a los enemigos antes que a Mario: lo que Mario les hace este
		# fotograma se nota en su movimiento del siguiente.
		_skip_move -= 1
		_update_views(delta)
		return
	if mode == Mode.WALK:
		velocity.x = dir * 0.5 * F
		# MEDIDO (trazas de melonDS, A02_1): al salir de un borde cae desde vy 0 con gravedad
		# 0,1875 px/f² hasta 4 px/f.
		# Se mueve con la vy actual y luego suma la gravedad (el primer fotograma en el aire, vy 0).
		if is_on_floor():
			_fall_v = -0.1875  # tras sumar la gravedad queda en 0: el primer fotograma en el aire no cae
			# Saltito con la música (Goomba::updateMusicEvents, NSMB-Code-Reference): en cada "¡bah!"
			# del nivel (variable 2 de la secuencia) el Goomba en el suelo salta a 2 px/f; la gravedad
			# se resta antes de moverse (medido en melonDS: primer paso 1,8125).
			if species == "goomba" and PortSound.bgm_beat != _beat_seen:
				_fall_v = -2.0 + 0.1875
			# MEDIDO (melonDS, A02_1/A03_1/A04_1): en cada "¡bah!" el Koopa se para 15 fotogramas.
			if species == "koopa" and PortSound.bgm_beat != _beat_seen and _turn_wait == 0:
				_beat_stop = 15
		_beat_seen = PortSound.bgm_beat
		# MEDIDO (melonDS, A02_3): dos enemigos que se tocan (centros a < 14 px) se dan la vuelta; el
		# Goomba se queda 6 fotogramas en Goomba::turnState sin moverse.
		if _turn_pause == 0 and _bump_enemy():
			dir = -dir
			if species == "goomba":
				_turn_pause = 6
		var stopped := _beat_stop > 0 or _turn_pause > 0
		if stopped:
			if _beat_stop > 0:
				_beat_stop -= 1
			if _turn_pause > 0:
				_turn_pause -= 1
			velocity.x = 0.0
		velocity.y = (_fall_v if _fall_v < -0.19 else maxf(_fall_v, 0.0)) * F  # en el suelo: 0 (el ajuste al suelo lo mantiene pegado)
		_fall_v = minf(_fall_v + 0.1875, 4.0)
		if _turn_wait == 0 and stays_on_ledges and is_on_floor() and not _ground_ahead():
			_turn_wait = TURN_WAIT
		if _turn_wait > 0:
			# Medido: el Koopa rojo se para 10 fotogramas en el borde antes de darse la vuelta.
			_turn_wait -= 1
			if _turn_wait == 0:
				dir = -dir
			velocity.x = 0.0
		if _ledge or (is_on_floor() and _turn_wait == 0 and not stays_on_ledges and _fall_v >= -0.19 and not _center_ground()):
			_ledge_step()
			_update_views(delta)
			return
		var x_before := global_position.x
		var was_floor := is_on_floor()
		move_and_slide()
		if was_floor and not is_on_floor() and _fall_v >= -0.19:
			# Ajuste al suelo a mano: en el paso del llano a una cuesta el pie roza la esquina del
			# llano y el ajuste de Godot lo toma por pared (A01_3: el Goomba caía en vez de bajar).
			var kc := KinematicCollision2D.new()
			# (se prueba 0,05 px hacia delante para no rozar la esquina que se acaba de dejar)
			var hit := test_move(global_transform.translated(Vector2(dir * 0.05, 0)), Vector2(0, 4.0), kc)
			if hit and kc.get_normal().y < -0.5:
				global_position.y += kc.get_travel().y
				velocity = Vector2(0, 1)
				move_and_slide()
				velocity.x = dir * 0.5 * F
		var step := _low_step()
		var blocked := absf(global_position.x - x_before) < 0.05 and velocity.x == 0.0 and _turn_wait == 0 and not stopped
		if blocked and is_on_floor():
			step = 3.0  # atascado en un vértice (cima de cuesta): mismo arreglo que un escalón
		if (is_on_wall() or blocked) and step > 0.0:
			# Escalón de 1-3 px (donde la cuesta llega al llano): el original sigue andando sin girar
			# (trazas de melonDS, 1-1); aquí se sube el escalón y se repite el paso.
			global_position.y -= step
			global_position.x = x_before
			velocity = Vector2(dir * 0.5 * F, 0.0)
			move_and_slide()
			apply_floor_snap()
		elif is_on_wall() and not stopped and get_wall_normal().x * dir < 0.0 and _small_bump():
			# MEDIDO (melonDS, A04_1 (14,27)/(16,28) y A02_3): en la unión de dos tramos de cuesta el
			# original da un saltito (vy −1,625, g 0,1875: unos 7 px) y sigue; el port se giraba.
			_fall_v = -1.625 + 0.1875
		elif is_on_wall() and not stopped and get_wall_normal().x * dir < 0.0:
			if OS.get_environment("WALLDBG") != "":
				for i in get_slide_collision_count():
					var c := get_slide_collision(i)
					print("giro %s pos %s choque %s normal %s %s" % [species, global_position.round(), c.get_position().round(), c.get_normal(), c.get_collider()])
			dir = -dir
			if species == "goomba":
				_turn_pause = 5  # medido (A02_3): tras chocar con la pared, 5 fotogramas quieto
	else:
		_shell_step()
	if PortActors.below_level(self):
		queue_free()
	_update_views(delta)
	if mode == Mode.SHELL_MOVING:
		var sr := Rect2(global_position.x - 8.0, global_position.y - 16.0, 16.0, 16.0)
		for b in get_parent().get_children():
			if b != self and b is PortWalker and b.active and b.mode != Mode.DEAD:
				var bx: float = b.global_position.x
				if b._moved_frame != _moved_frame:
					bx += b.velocity.x / F  # aún no se ha movido este fotograma
				if sr.intersects(Rect2(bx - 7.0, b.global_position.y - 16.0, 14.0, 16.0)):
					_shell_combo += 1
					_award(200 * (1 << mini(_shell_combo - 1, 6)))
					PortSound.se("SE_EMY_KAME_HIT_%d" % mini(_shell_combo, 7))
					b.knock_out(dir)


func _shell_step() -> void:
	if mode == Mode.SHELL:
		if _decay_delay > 0:
			_decay_delay -= 1
		else:
			_shell_vx *= 0.5
			if absf(_shell_vx) < 0.0625:
				_shell_vx = 0.0
		velocity.x = _shell_vx * F
	else:
		velocity.x = dir * SHELL_SPEED * F
	floor_snap_length = 0.0
	# Como el original: primero en horizontal y luego en vertical (cae en cuanto el centro sale).
	var vx := velocity.x
	velocity.y = 0.0
	move_and_slide()
	var hit_wall := is_on_wall()
	var wall_cols := []
	for i in get_slide_collision_count():
		wall_cols.append(get_slide_collision(i).get_collider())
	_vy = minf(_vy + SHELL_G, 4.0)
	velocity = Vector2(0.0, _vy * F)
	move_and_slide()
	velocity.x = vx
	if is_on_floor():
		_vy = SHELL_FALL_START
	if mode == Mode.SHELL_MOVING and hit_wall:
		dir = -dir
		for c in wall_cols:
			if c and c.has_method("hit_from_below"):
				c.hit_from_below(_dummy_big())


## ¿Hay suelo justo debajo del centro de los pies? El original apoya al Goomba/Koopa en un solo
## punto central (Goomba.bottomSensor x0 y0, NSMB-Code-Reference): cae en cuanto ese punto sale del
## borde. El pie del port es de ±3 px, así que sin esto caía unos 4 px (8 f) más tarde (trazas).
func _bump_enemy() -> bool:
	for n in get_tree().get_nodes_in_group("enemies"):
		if n == self or not (n is PortWalker) or not n.active or n.mode != Mode.WALK:
			continue
		var d: Vector2 = n.global_position - global_position
		if absf(d.y) < 8.0 and d.x * dir > 0.0 and absf(d.x) < 14.0:
			return true
	return false


func _center_ground() -> bool:
	# Medido con las trazas: cae 1 f (0,5 px) antes de que el centro llegue al borde.
	# El rayo llega a 8 px bajo el pie: las cuestas se bajan 3·pendiente px (ver _render_slope).
	var a := global_position + Vector2(dir * 0.5, -1)
	var q := PhysicsRayQueryParameters2D.create(a, a + Vector2(0, 9.0), 1)
	q.exclude = [get_rid()]
	return not get_world_2d().direct_space_state.intersect_ray(q).is_empty()


## Caída desde un borde con el sensor central: sin colisiones del cuerpo, con la pared comprobada
## en el punto lateral del original (x±7, 9 px por encima de los pies) y el suelo en el centro.
func _ledge_step() -> void:
	if not _ledge:
		_ledge = true
		_ledge_v = 0.0
		_foot.disabled = true
		_body.disabled = true
	var space := get_world_2d().direct_space_state
	var side := PhysicsRayQueryParameters2D.create(global_position + Vector2(0, -9), global_position + Vector2(dir * 7.5, -9), 1)
	side.exclude = [get_rid()]
	if not space.intersect_ray(side).is_empty():
		dir = -dir
	else:
		global_position.x += dir * 0.5
	var from := global_position + Vector2(0, -1)
	var to := global_position + Vector2(0, _ledge_v + 0.5)
	var down := PhysicsRayQueryParameters2D.create(from, to, 1)
	down.exclude = [get_rid()]
	var hit := space.intersect_ray(down)
	if _ledge_v >= 0.0 and not hit.is_empty() and hit.normal.y < -0.5:
		global_position.y = hit.position.y
		_ledge = false
		_foot.disabled = false
		_body.disabled = false
		_fall_v = -0.1875
		velocity = Vector2.ZERO
		return
	global_position.y += _ledge_v
	_ledge_v = minf(_ledge_v + 0.1875, 4.0)


## Altura del escalón si todo lo que ha tocado de lado está a menos de 3 px de los pies (0 si no).
## Escalón bajo (4-6 px) delante, sin techo: el saltito del original lo supera.
func _small_bump() -> bool:
	if not is_on_floor():
		return false
	var up := global_transform.translated(Vector2(0, -6.5))
	if test_move(global_transform, Vector2(0, -6.5)):
		return false
	return not test_move(up, Vector2(dir * 2.0, 0))


func _low_step() -> float:
	var best := 0.0
	for i in get_slide_collision_count():
		var c := get_slide_collision(i)
		if absf(c.get_normal().x) < 0.7:
			continue
		var h := global_position.y - c.get_position().y
		if h > 3.0:
			return 0.0
		best = 3.0  # se sube lo máximo y el ajuste al suelo lo vuelve a apoyar
	return best


func _update_views(_delta: float) -> void:
	_anim += 1
	var in_shell := mode == Mode.SHELL or mode == Mode.SHELL_MOVING
	if _squashed:
		_spr.texture = _squash_tex
		_spr.flip_h = false
		return
	if in_shell and not _shell_frames.is_empty():
		_spr.position = Vector2(-8, -16)
		_spr.texture = _shell_frames[(_anim / 2) % 4 if mode == Mode.SHELL_MOVING else 0]
		return
	_spr.position = Vector2(-16, -32) if species == "goomba" else Vector2(-8, -32)
	var per := 4 if species == "goomba" else 3
	_spr.texture = _frames[(_anim / per) % _frames.size()]
	_spr.flip_h = dir > 0  # los gráficos miran a la izquierda


func _dummy_big() -> PortMario:
	# Un caparazón golpea bloques con la fuerza de Mario grande.
	var m := PortMario.new()
	m.size = PortMario.Size.BIG
	m.queue_free()
	return m


func _ground_ahead() -> bool:
	# Medido: el Koopa rojo se da la vuelta cuando su centro llega justo al borde.
	var q := PhysicsRayQueryParameters2D.create(global_position + Vector2(dir * 0.5, -2), global_position + Vector2(dir * 0.5, 10), 1)
	var ex: Array[RID] = []
	for i in 4:
		q.exclude = ex
		var hit := get_world_2d().direct_space_state.intersect_ray(q)
		if hit.is_empty():
			return false
		var body = hit.collider
		if body is CollisionObject2D:
			var o = body.shape_owner_get_owner(body.shape_find_owner(hit.shape))
			if o is CollisionShape2D and o.one_way_collision and not (body is AnimatableBody2D):
				ex.append(hit.rid)  # los bloques ocultos no son suelo (las plataformas de una cara, como las setas, sí)
				continue
		return true
	return false


## Contacto con Mario comprobado justo después de que se mueva (como el original, sin el
## retraso de un fotograma de las señales de Area2D). Caja medida del Goomba: 14×16,25 px (pisotón con los pies entre 15,9 y 16,7 px sobre él).
var _touching := false

func touch_test(m: PortMario) -> void:
	if mode == Mode.DEAD:
		return
	var h: float = m.height()
	# Medido: Mario grande toca al Goomba a 12,5 px de distancia (pequeño ±5, grande ±6).
	var hw := 6.0 if m.size == PortMario.Size.BIG else 5.0
	if m.is_mega():
		hw = PortMario.MEGA_HALF_W
	var mr := Rect2(m.global_position.x - hw, m.global_position.y - h, hw * 2.0, h)
	# En el original los enemigos se mueven antes que Mario: se usa su posición de este fotograma.
	var moving := active and not _squashed and _skip_move == 0 and _moved_frame != Engine.get_physics_frames()
	var ex := global_position.x + (velocity.x / F if moving else 0.0)
	var er := Rect2(ex - 7.0, global_position.y - 16.25, 14.0, 16.25)
	if mode == Mode.SHELL or mode == Mode.SHELL_MOVING:
		# Medido: la patada salta con los centros a 10,56 px y no a 12,06 (caja del caparazón ±6).
		er = Rect2(ex - 6.0, global_position.y - 16.0, 12.0, 16.0)
	if mr.intersects(er):
		if not _touching:
			_touching = true
			_on_body(m)
	else:
		_touching = false


func _on_body(body: Node) -> void:
	if not (body is PortMario) or mode == Mode.DEAD:
		return
	var m: PortMario = body
	if m.state == PortMario.State.DEAD or m.state == PortMario.State.GOAL:
		return
	if m.is_mega() or m.is_star():
		# Medido: Mega Mario aplasta al enemigo que toca (+200).
		await get_tree().physics_frame  # medido: el original suma 1 fotograma después
		_award(200)
		m.add_meter(1)
		knock_out(1 if global_position.x > m.global_position.x else -1)
		return
	if m.belly_slide:
		# Deslizarse de barriga (traje de pingüino del MMIM): se lleva por delante al enemigo.
		_award(100)
		knock_out(1 if global_position.x > m.global_position.x else -1)
		return
	var stomp := m.velocity.y > 0.0 and m.global_position.y < global_position.y - 6
	if m.is_pounding():
		knock_out()
		return
	if mode == Mode.SHELL and not stomp and _shell_vx == 0.0 and m.input_enabled and Input.is_action_pressed("run") and m.pick_up(self):
		carried_by = m  # se coge: Mario lo lleva hasta soltar correr
		velocity = Vector2.ZERO
		return
	if mode == Mode.SHELL:
		dir = 1 if m.global_position.x < global_position.x else -1
		mode = Mode.SHELL_MOVING
		_shell_combo = 0
		_kick_grace = 0.25
		_skip_move = 1
		_award(200)
		PortSound.se("SE_EMY_KAME_KERU")
		if stomp:
			m.stomp_bounce()
		return
	if stomp:
		m.stomp_bounce()
		_award(m.stomp_points())
		PortSound.se("SE_EMY_KURIBO_FUMU" if species == "goomba" else "SE_EMY_KAME_FUMU")
		if species == "koopa":
			if mode == Mode.WALK:
				# Este fotograma ya anduvo (los enemigos van antes que Mario): sigue 0,5 y frena.
				_shell_vx = dir * 0.5
				_decay_delay = 1 if _moved_frame == Engine.get_physics_frames() else 2
			else:
				_shell_vx = 0.0
				_decay_delay = 0
			mode = Mode.SHELL
			_vy = SHELL_FALL_START
			_foot.shape.size.x = 1.0  # medido: el caparazón cae del borde cuando su centro lo pasa
			# Medido: pasa por debajo de una fila de ladrillos con los pies 9,2 px por debajo de ella.
			_body.shape.size = Vector2(12, 6)
			_body.position.y = -7
		else:
			_squash()
		return
	if _kick_grace > 0.0:
		return
	m.damage()


func _award(points: int) -> void:
	var w := get_parent()
	if points < 0:
		# Cadena de pisotones completa: 1-UP.
		if w and "lives" in w:
			w.lives += 1
			PortSound.se("SE_SYS_ONE_UP")
			var pp := PortScorePopup.new()
			pp.texture = PortScorePopup.glyph(-1)
			pp.position = (global_position + Vector2(-8, -36)).round()
			w.add_child(pp)
		return
	if w and w.has_method("add_score"):
		w.add_score(points, global_position + Vector2(-8, -36))


func _squash() -> void:
	mode = Mode.DEAD
	_squashed = true
	_t = 1.5 - 40.0 / 60.0  # aplastado ~40 fotogramas, como se ve en el original
	velocity = Vector2.ZERO
	set_collision_layer_value(3, false)
	_update_views(0.0)
	set_physics_process(true)


func knock_out(from_dir: int = 0, smoke := true) -> void:
	if mode == Mode.DEAD:
		return
	var d := from_dir if from_dir != 0 else -dir
	if smoke and get_parent():
		PortEffect.smoke(get_parent(), global_position + Vector2(0, -8))
	mode = Mode.DEAD
	_knocked = true
	_t = 0.0
	_kv = Vector2(d * KNOCK_VX, KNOCK_VY)
	if _moved_frame != Engine.get_physics_frames():
		# Aún no se ha movido este fotograma: en el original ya anduvo antes del choque.
		position.x += velocity.x / F
		_moved_frame = Engine.get_physics_frames()
	velocity = Vector2.ZERO
	set_collision_layer_value(3, false)
	collision_mask = 0
	# Gira sobre su centro en lugar de voltearse de golpe.
	var sz: Vector2 = _spr.texture.get_size() if _spr.texture else Vector2(16, 32)
	_spr.centered = true
	_spr.position += sz / 2.0


func _respawn_reset() -> void:
	_frozen = 0
	active = false
	visible = true
	position = _spawn_pos
	velocity = Vector2.ZERO
	mode = Mode.WALK
	dir = -1
	_turn_wait = 0
	_turn_pause = 0
	_beat_stop = 0
	_skip_move = 0
	_shell_vx = 0.0
	_vy = 0.0
	_touching = false
	_foot.shape.size.x = 6.0
	_body.shape.size = Vector2(12, 7)
	_body.position.y = -10.5
	floor_snap_length = 3.5
	_anim = 0
	_update_views(0.0)


## Llevado por Mario: sigue sus manos (o su cabeza con `head_carry`).
func _carried_step() -> void:
	var m := carried_by
	if m == null or not is_instance_valid(m):
		carried_by = null
		return
	var hh := m.height()
	var off := Vector2(0, -hh - 2.0) if m.head_carry else Vector2(m.facing * 10.0, -hh * 0.45)
	global_position = m.global_position + off
	velocity = Vector2.ZERO
	_update_views(0.0)


## Mario lo suelta: lanzado sale como una patada, si no se queda parado.
func released(face: int, thrown: bool) -> void:
	carried_by = null
	_kick_grace = 0.25
	if thrown:
		dir = face
		mode = Mode.SHELL_MOVING
		_shell_combo = 0
		_skip_move = 1
		PortSound.se("SE_EMY_KAME_KERU")


func debug_state() -> String:
	return "%s(%s act%s fr%d dir%d suelo%s tw%d v%s)" % [species, global_position.round(), active, _frozen, dir, is_on_floor(), _turn_wait, velocity.round()]
