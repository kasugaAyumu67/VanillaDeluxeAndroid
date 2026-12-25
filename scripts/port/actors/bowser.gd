class_name PortBowser
extends PortEnemy
## Bowser, jefe del castillo del mundo 1 (sprite 58), con el controlador del jefe del castillo
## (sprite 39, clase interna Controller) y el interruptor de calavera del puente (sprite 41, clase
## interna BridgeSwitch).
## Gráficos y sonidos del ROM: modelo `enemy/koopa_new.nsbmd` con `enemy/koopa_new.nsbca`
## (kp_wait, kp_walk, kp_fire1, kp_jump_st/ed, kp_roar, kp_death1/2); fuego `enemy/koopafire1.nsbmd`
## (sin su animación de textura .nsbta, que el port aún no lee); interruptor 2D `obj/I_switch_ncg.bin`
## (teselas 42, 32×32, y 58, 32×16 pulsado; paleta 2 de `obj/I_enemy_ncl.bin`); SE_EMY_OLKP_*.
## MEDIDO en melonDS (A08_3 cargado como castillo con `reghook 0201f53c`; objs, contador de
## animación +0x488, efectos de sonido). Todas sus animaciones van a 0,5 cuadros por fotograma.
## - Entrada: aparece en su sitio, por encima del puente (SE_EMY_OLKP_APP), y cae con g 0,1875 sin tope;
##   al aterrizar SE_EMY_OLKP_LAND y `kp_roar` (234 f, SE_EMY_OLKP_BARK a los 55 f).
## - Luego encadena acciones en el orden medido (SEQ; no depende de dónde esté Mario):
##   · andar hacia delante: un ciclo de `kp_walk` (82 f) a 11/32 px/f, SE_EMY_OLKP_FOOT a 39 y 79 f;
##   · retroceder: `kp_walk` al revés desde donde quedó la animación anterior hasta el cuadro 0;
##   · fuego alto: `kp_fire2` (111 f), llamarada a los 70 f desde (±40,5, −68,8); SE LAND a los 92 f;
##   · fuego bajo: `kp_fire1` (76 f), llamarada a los 50 f desde (±46,3, −23,5);
##   · esperar: `kp_wait` 32-53 f;
##   · saltar: `kp_jump_st` agachado 70 f, salto vy −6,25 y ±0,5 px/f hacia el centro de su tramo,
##     SE LAND al caer y `kp_jump_ed` 35 f.
## - Llamarada: recta a 1,25 px/f a altura fija; SE_EMY_OLKP_FIRE mientras vuela; desaparece
##   52 px fuera de la pantalla.
## - No se le puede pisar ni dañar (tocarlo o su fuego hace daño a Mario); se vence pulsando el
##   interruptor de calavera: el puente se rompe casilla a casilla (de derecha a izquierda, una cada
##   4 f) y Bowser cae (kp_death1/2, SE_EMY_OLKP_FALL_DOWN, SE_EMY_OLKP_IN_LAVA). Luego
##   BGM_BOSS_CLEAR y fin del nivel. Sin la escena posterior (Bowser esqueleto) del original.

const GRAV := 0.1875
const WALK := 11.0 / 32.0
const RANGE := 88.0
const RATE := 0.5
enum Act { WALK_F, WALK_B, FIRE_H, FIRE_L, WAIT, JUMP }
## Orden de acciones medido en melonDS tras el rugido ([acción, fotogramas] para esperar y
## retroceder); se repite al acabar.
const SEQ := [[Act.WALK_F, 0], [Act.FIRE_H, 0], [Act.WALK_F, 0], [Act.WALK_F, 0], [Act.WAIT, 43],
	[Act.WALK_B, 10], [Act.FIRE_L, 0], [Act.WALK_B, 74], [Act.JUMP, 0], [Act.WALK_B, 38],
	[Act.FIRE_H, 0], [Act.WALK_B, 19], [Act.WAIT, 53], [Act.WALK_F, 0], [Act.JUMP, 0],
	[Act.WALK_B, 37], [Act.FIRE_L, 0], [Act.WALK_B, 73], [Act.JUMP, 0], [Act.WALK_F, 0],
	[Act.WAIT, 31], [Act.WALK_B, 9], [Act.FIRE_L, 0], [Act.WALK_B, 74]]
var _seq_i := 0
var home_x := 0.0
var _state := 0  # 0 espera, 5 cae al entrar, 1 ruge, 2 combate, 4 cae a la lava
var _st := 0
var _act := Act.WAIT
var _len := 0
var _jvx := 0.0
var _air := false
var _anim_end := 0.0   # cuadro en el que acabó la animación anterior (para retroceder)
var _shape := CollisionShape2D.new()


func _setup() -> void:
	add_to_group("boss")
	projectile_immune = true
	stompable = false
	uses_spawn_window = false
	collision_mask = 1
	var r := RectangleShape2D.new()
	r.size = Vector2(40, 40)
	_shape.shape = r
	_shape.position = Vector2(0, -20)
	add_child(_shape)
	hit_box = Rect2(-20, -46, 40, 46)
	home_x = position.x
	view = add_model("/enemy/koopa_new.nsbmd", "/enemy/koopa_new.nsbca", "kp_wait")
	dir = -1
	if view:
		view.set_facing(dir)


func current_hit_box() -> Rect2:
	return Rect2() if _state == 4 else hit_box


func _face_mario() -> void:
	var m := mario()
	if m and absf(m.global_position.x - global_position.x) > 12.0:
		var d := 1 if m.global_position.x > global_position.x else -1
		if d != dir:
			dir = d
			if view:
				view.set_facing(dir)


func _play(anim: String, loop := false, rate := RATE) -> void:
	if view == null:
		return
	if view.anim_name == anim and not loop:
		view.set("_frame", 0.0)
	view.play(anim, loop, rate)
	view.speed = rate


func _step() -> void:
	_st += 1
	var m := mario()
	velocity.x = 0.0
	match _state:
		0:
			visible = false
			if m and absf(m.global_position.x - global_position.x) < 200.0 and m.is_on_floor():
				_state = 5
				_st = 0
				visible = true
				velocity.y = 0.0
				_face_mario()
				_play("kp_jump_st")
				PortSound.se("SE_EMY_OLKP_APP")
				var w := world()
				if w and w.get("sound"):
					w.sound.play_bgm("BGM_BOSS")
			return
		5:
			velocity.y += GRAV * F
			move_and_slide()
			if is_on_floor():
				velocity.y = 0.0
				_state = 1
				_st = 0
				PortSound.se("SE_EMY_OLKP_LAND")
				_play("kp_roar")
			return
		1:
			if _st == 55:
				PortSound.se("SE_EMY_OLKP_BARK")
			if _st >= 234:
				_state = 2
				_seq_i = 0
				_start_seq()
		2:
			_act_step()
		4:
			if _st == 14 and view:
				view.play("kp_death2", false)
			if global_position.y > _fall_floor + 96.0 and not _splashed:
				_splashed = true
				PortSound.se("SE_EMY_OLKP_IN_LAVA")
				visible = false
				PortEnemy.finish_boss_level(world())
			if global_position.y > _fall_floor + 400.0:
				set_physics_process(false)
			velocity.y = minf(velocity.y + GRAV * F, 4.0 * F)
			position.y += velocity.y / F
			return
	velocity.y += GRAV * F
	var was_floor := is_on_floor()
	move_and_slide()
	if _air and not was_floor and is_on_floor():
		_air = false
		PortSound.se("SE_EMY_OLKP_LAND")
		_act = Act.WAIT
		_st = 0
		_len = 35
		_play("kp_jump_ed")
		_anim_end = 19.0


## Cuánto ha avanzado (px) desde su punto de partida hacia donde mira.
func _ahead() -> float:
	return (global_position.x - home_x) * dir


func _start(a: int) -> void:
	_face_mario()
	_act = a
	_st = 0
	match a:
		Act.WALK_F:
			_len = 82
			_play("kp_walk", true)
		Act.WALK_B:
			_len = maxi(2, int(round(_anim_end * 2.0)))
			_play("kp_walk", true, -RATE)
			if view:
				view.set("_frame", _len * RATE)
		Act.FIRE_H:
			_len = 111
			_play("kp_fire2")
		Act.FIRE_L:
			_len = 75
			_play("kp_fire1")
		Act.WAIT:
			_len = int(_anim_end)
			_play("kp_wait", true)
		Act.JUMP:
			_len = 70
			_jvx = 0.5 if _ahead() > RANGE / 2.0 else -0.5
			_jvx *= -dir
			_play("kp_jump_st")


func _act_step() -> void:
	# Medido: entre una acción y la siguiente pasa un fotograma quieto.
	if _st > _len and not (_act == Act.JUMP):
		_start_seq()
		return
	match _act:
		Act.WALK_F:
			velocity.x = dir * WALK * F
			if _st == 39 or _st == 79:
				PortSound.se("SE_EMY_OLKP_FOOT")
		Act.WALK_B:
			velocity.x = -dir * WALK * F
			if _st % 40 == 39:
				PortSound.se("SE_EMY_OLKP_FOOT")
		Act.FIRE_H:
			if _st == 70:
				_spit(Vector2(40.5, -68.8))
			if _st == 92:
				PortSound.se("SE_EMY_OLKP_LAND")
		Act.FIRE_L:
			if _st == 50:
				_spit(Vector2(46.3, -23.5))
		Act.JUMP:
			if _air:
				velocity.x = _jvx * F
				return
			if _st == _len:
				_air = true
				velocity.y = -6.25 * F
				velocity.x = _jvx * F
			return


## Siguiente acción del orden medido (SEQ). `_anim_end` lleva la duración de esperar o retroceder.
func _start_seq() -> void:
	var e: Array = SEQ[_seq_i % SEQ.size()]
	_seq_i += 1
	if e[0] == Act.WALK_B:
		_anim_end = e[1] / 2.0
	elif e[0] == Act.WAIT:
		_anim_end = e[1]
	_start(e[0])


var _fall_floor := 0.0
var _splashed := false


## El puente se ha roto bajo sus pies: cae.
func fall() -> void:
	if _state == 4:
		return
	_state = 4
	_st = 0
	_fall_floor = global_position.y
	velocity = Vector2.ZERO
	_shape.set_deferred("disabled", true)
	collision_mask = 0
	PortSound.se("SE_EMY_OLKP_FALL_DOWN")
	if view:
		view.play("kp_death1", false)


func _spit(off: Vector2) -> void:
	var f := Fire.new()
	f.dir = dir
	f.position = global_position + Vector2(dir * off.x, off.y)
	world().add_child(f)
	PortSound.se("SE_EMY_OLKP_FIRE_SHOT")
	PortSound.se("SE_EMY_OLKP_FIRE")


## Estrella o Mega Mario: Bowser no se inmuta (APROXIMADO) y tampoco hace daño.
func _star_kill(_m: PortMario) -> bool:
	return true


func debug_state() -> String:
	return "Bowser(st%d %s)" % [_state, global_position.round()]


## Llamarada de Bowser (medida): recta a 1,25 px/f y a altura fija; se va 52 px fuera de la pantalla.
class Fire extends Node2D:
	var dir := -1
	var _t := 0
	var _v: PortNitroSprite

	func _ready() -> void:
		var mdl := RomStore.get_model("/enemy/koopafire1.nsbmd")
		if mdl:
			_v = PortNitroSprite.new()
			_v.setup(mdl, null)
			_v.yaw = 0.0
			_v.position = Vector2(0, 10)
			add_child(_v)
			if dir > 0:
				_v.scale.x = -1.0  # el modelo mira a la izquierda

	func _physics_process(_d: float) -> void:
		_t += 1
		position.x += dir * 1.25
		var w := get_parent()
		var m = w.get("mario") if w else null
		if m and is_instance_valid(m) and m.state != PortMario.State.DEAD:
			var h: float = m.height()
			var mr := Rect2(m.global_position.x - 5.0, m.global_position.y - h, 10.0, h)
			if mr.intersects(Rect2(global_position.x - 12.0, global_position.y - 5.0, 24.0, 10.0)):
				m.damage()
		var cam := get_viewport().get_camera_2d()
		var l: float = cam.ds_left() if cam and cam.has_method("ds_left") else position.x
		if position.x < l - 52.0 or position.x > l + 256.0 + 52.0 or _t > 900:
			if PortSound.instance:
				PortSound.instance.stop_se("SE_EMY_OLKP_FIRE")
			queue_free()


## Controlador del jefe del castillo (sprite 39): byte 2 bajo = jefe (6 Bowser). En el port no
## hace falta para el combate básico (Bowser y el interruptor se buscan por el grupo "boss"); se
## queda como marcador para que el modo desarrollador no lo marque pendiente.
class Controller extends Node2D:
	pass


## Interruptor de calavera (sprite 41): al tocarlo Mario se hunde y rompe el puente que hay 2 casillas
## por debajo (1 casilla con el nibble 11 = 1), de derecha a izquierda.
class BridgeSwitch extends Node2D:
	const NCG := "/obj/I_switch_ncg.bin"
	const NCL := "/obj/I_enemy_ncl.bin"
	const STEP := 4
	var row := 0
	var col := 0
	var _spr := Sprite2D.new()
	var _pressed := false
	var _cells: Array[Vector2i] = []
	var _t := 0
	var _shapes := {}  # celda -> CollisionShape2D propia

	func setup(data: PackedByteArray, cell: Vector2i) -> void:
		col = cell.x
		row = cell.y + (1 if (data[2] & 15) == 1 else 2)
		position = Vector2(cell.x * 16.0 + 8.0, cell.y * 16.0 + 16.0)

	func _ready() -> void:
		add_to_group("boss")
		_spr.centered = false
		_spr.texture = RomStore.get_obj_sprite(NCG, 42, 4, 4, NCL, 2)
		_spr.position = Vector2(-16, -32)
		add_child(_spr)

	func _physics_process(_d: float) -> void:
		var w := get_parent()
		var m = w.get("mario") if w else null
		if not _pressed:
			if m and is_instance_valid(m) and m.state != PortMario.State.DEAD:
				var h: float = m.height()
				var mr := Rect2(m.global_position.x - 6.0, m.global_position.y - h, 12.0, h)
				if mr.intersects(Rect2(global_position.x - 14.0, global_position.y - 28.0, 28.0, 28.0)):
					_press(w)
			return
		_t += 1
		if _t % STEP == 0 and not _cells.is_empty():
			_break(w, _cells.pop_front())
			if _cells.is_empty():
				for b in get_tree().get_nodes_in_group("boss"):
					if b is PortBowser:
						b.fall()

	func _press(w: Node) -> void:
		_pressed = true
		_spr.texture = RomStore.get_obj_sprite(NCG, 58, 4, 2, NCL, 2)
		_spr.position = Vector2(-16, -16)
		PortSound.se("SE_OBJ_STEP_ON_SWITCH")
		if w.get("sound"):
			w.sound.stop_bgm(false)
		var m = w.get("mario")
		if m:
			m.input_enabled = false
			m.invulnerable = 999.0
			for a in ["move_left", "move_right", "jump", "run", "move_down", "move_up"]:
				Input.action_release(a)
		# Llamaradas que queden: fuera.
		for n in w.get_children():
			if n is PortBowser.Fire:
				n.queue_free()
		_find_bridge(w)

	## Casillas del puente: en la fila `row`, hacia la izquierda desde el interruptor, mientras haya
	## suelo con hueco encima.
	func _find_bridge(w: Node) -> void:
		var ss := get_world_2d().direct_space_state
		var solid := func(c: Vector2i) -> bool:
			var q := PhysicsPointQueryParameters2D.new()
			q.position = Vector2(c) * 16.0 + Vector2(8, 8)
			q.collision_mask = 1
			for hit in ss.intersect_point(q, 8):
				if hit.collider is StaticBody2D and hit.collider.get_parent() == w:
					return true
			return false
		var c := col - 1
		# Se salta la parte que queda bajo la plataforma del interruptor.
		while c > col - 6 and solid.call(Vector2i(c, row)) and solid.call(Vector2i(c, row - 1)):
			c -= 1
		while c > col - 64 and solid.call(Vector2i(c, row)) and not solid.call(Vector2i(c, row - 1)):
			_cells.append(Vector2i(c, row))
			c -= 1
		if OS.get_environment("BOSSLOG") != "":
			print("PUENTE fila ", row, " casillas ", _cells)
		if _cells.is_empty():
			return
		# Se parte la colisión del terreno en esa fila: casillas propias para el puente.
		var lo := _cells[-1].x * 16.0
		var hi := (_cells[0].x + 1) * 16.0
		var strip := Rect2(lo, row * 16.0, hi - lo, 16.0)
		for body in w.get_children():
			if not (body is StaticBody2D) or body.collision_layer & 1 == 0:
				continue
			for cs in body.get_children():
				if not (cs is CollisionShape2D) or not (cs.shape is RectangleShape2D) or cs.disabled:
					continue
				var r := Rect2(cs.position - cs.shape.size / 2.0, cs.shape.size)
				if not r.intersects(strip):
					continue
				cs.set_deferred("disabled", true)
				for part in _subtract(r, strip):
					_add_rect(body, part)
			for cell in _cells:
				_shapes[cell] = _add_rect(body, Rect2(Vector2(cell) * 16.0, Vector2(16, 16)))
			break

	static func _subtract(r: Rect2, cut: Rect2) -> Array:
		var out := []
		var i := r.intersection(cut)
		if r.position.y < i.position.y:
			out.append(Rect2(r.position.x, r.position.y, r.size.x, i.position.y - r.position.y))
		if r.end.y > i.end.y:
			out.append(Rect2(r.position.x, i.end.y, r.size.x, r.end.y - i.end.y))
		if r.position.x < i.position.x:
			out.append(Rect2(r.position.x, i.position.y, i.position.x - r.position.x, i.size.y))
		if r.end.x > i.end.x:
			out.append(Rect2(i.end.x, i.position.y, r.end.x - i.end.x, i.size.y))
		return out

	static func _add_rect(body: Node, r: Rect2) -> CollisionShape2D:
		var cs := CollisionShape2D.new()
		var sh := RectangleShape2D.new()
		sh.size = r.size
		cs.shape = sh
		cs.position = r.position + r.size / 2.0
		body.add_child.call_deferred(cs)
		return cs

	func _break(w: Node, cell: Vector2i) -> void:
		var cs: CollisionShape2D = _shapes.get(cell)
		if cs:
			cs.set_deferred("disabled", true)
		# Se borra la casilla del dibujo del terreno.
		for n in w.get_children():
			if n is Sprite2D and not n.centered and n.texture and n.position == Vector2.ZERO \
					and n.texture.get_size() == Vector2(w.data.size_tiles) * 16.0:
				var img: Image = n.texture.get_image()
				img.fill_rect(Rect2i(cell * 16, Vector2i(16, 16)), Color(0, 0, 0, 0))
				(n.texture as ImageTexture).update(img)
				break
		# Bowser cae en cuanto no queda puente bajo él.
		for b in get_tree().get_nodes_in_group("boss"):
			if b is PortBowser and absf(b.global_position.x - (cell.x * 16.0 + 8.0)) < 20.0:
				b.fall()
