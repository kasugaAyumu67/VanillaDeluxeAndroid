class_name PortParatroopa
extends PortWalker
## Koopa Paratroopa (sprite 150). Al pisarlo pierde las alas y sigue como Koopa normal (PortWalker).
## Medido en el original con tools/emu/actor_trace.py y oam_anim.py:
## - byte 2 de los datos: nibble bajo = color (0 verde, 1 rojo); nibble alto = modo
##   (0 saltarín, 1 vuela en horizontal, 2 vuela en vertical).
## - Saltarín: 0,6875 px/f hacia Mario; al tocar suelo vy = −3,421875; gravedad 0,140625.
## - Voladores: aceleración 1/64 px/f² hasta 1 px/f; empieza a frenar cuando pasa centro ± 24 px
##   (recorrido total ≈ ±56 px). El horizontal oscila además 4 px en vertical a 0,125 px/f.
## - Gráficos 2D de `obj/I_nokonoko256_ncg.bin`: cabeza 16×16 (tesela 210), cuerpo 16×32 y ala;
##   8 fotogramas de 3 ticks.

const HOP_VX := 0.6875
const HOP_VY := -3.421875
const HOP_G := 0.140625
const FLY_ACC := 1.0 / 64.0
const FLY_MAX := 1.0
const FLY_TURN := 24.0
const BOB := 0.125
## (cuerpo, ala, ancho_tiles, alto_tiles, dx, dy respecto al cuerpo, ala delante)
const FRAMES := [
	[250, 248, 2, 1, 8, -4, true], [258, 266, 2, 1, 7, -5, false],
	[268, 276, 2, 2, 3, -14, false], [280, 288, 2, 2, 3, -15, false],
	[292, 300, 2, 2, 4, -15, false], [214, 222, 2, 2, 3, -15, false],
	[226, 234, 2, 2, 6, -13, false], [238, 246, 2, 1, 6, -3, false]]
const HEAD_TILE := 210

var fly_mode := 0
var winged := true
var _center := Vector2.ZERO
## MEDIDO (melonDS, A05_1): el volador vertical aparece ya a la velocidad máxima hacia arriba.
var _fv := 0.0
var _fd := -1
var _fp := 0.0
var _bob := 0.0
var _bob_d := 1
var _hvy := 0.0
var _head := Sprite2D.new()
var _wing := Sprite2D.new()
var _wbody := Sprite2D.new()
var _wframes := []


func setup(data: PackedByteArray) -> void:
	var b := data[2]
	fly_mode = b >> 4
	if fly_mode >= 2:
		_fv = -FLY_MAX
	stays_on_ledges = (b & 15) == 1
	species = "koopa"


func _ready() -> void:
	super._ready()
	_center = position
	var pal := 1 if stays_on_ledges else 0
	for s in [_wing, _wbody, _head]:
		s.centered = false
		add_child(s)
	_head.texture = RomStore.get_obj_sprite(NOKO, HEAD_TILE, 2, 2, ENEMY_NCL, pal)
	for f in FRAMES:
		_wframes.append([RomStore.get_obj_sprite(NOKO, f[0], 2, 4, ENEMY_NCL, pal),
			RomStore.get_obj_sprite(NOKO, f[1], f[2], f[3], ENEMY_NCL, pal)])
	if fly_mode != 0:
		collision_mask = 0  # los voladores no chocan con el escenario
	_update_views(0.0)


func _physics_process(delta: float) -> void:
	if not winged:
		super._physics_process(delta)
		return
	_t += delta
	var cam := get_viewport().get_camera_2d()
	if not active:
		var left: float = cam.ds_left() if cam and cam.has_method("ds_left") else -INF
		if global_position.x < left + 256.0 + 54.0 and global_position.x > left - 54.0:
			active = true
			var mm = get_parent().get("mario") if get_parent() else null
			if mm and is_instance_valid(mm):
				dir = 1 if mm.global_position.x > global_position.x else -1
		return
	var wm = get_parent().get("mario") if get_parent() else null
	if wm and is_instance_valid(wm) and wm.pipe_frozen():
		return
	_moved_frame = Engine.get_physics_frames()
	if cam and cam.has_method("ds_left"):
		var l: float = cam.ds_left()
		if _frozen > 0 or l - global_position.x > DESPAWN_MARGIN or global_position.x - (l + 256.0) > DESPAWN_MARGIN:
			_frozen += 1
			visible = false
			if _frozen > DESPAWN_WAIT:
				_respawn_reset()
			return
	match fly_mode:
		0:
			# Medido (traza de melonDS, A04_1): se mueve con la vy actual y después suma la gravedad.
			velocity = Vector2(dir * HOP_VX, _hvy) * F
			move_and_slide()
			_hvy = minf(_hvy + HOP_G, 4.0)
			if is_on_floor():
				_hvy = HOP_VY
			if is_on_wall():
				dir = -dir
		_:
			if _fd > 0 and _fp >= FLY_TURN:
				_fd = -1
			elif _fd < 0 and _fp <= -FLY_TURN:
				_fd = 1
			_fv = clampf(_fv + _fd * FLY_ACC, -FLY_MAX, FLY_MAX)
			_fp += _fv
			if fly_mode == 1:
				_bob += _bob_d * BOB
				if _bob >= 4.0 or _bob <= 0.0:
					_bob_d = -_bob_d
				position = _center + Vector2(_fp, _bob)
				if _fv != 0.0:
					dir = 1 if _fv > 0.0 else -1
			else:
				position = _center + Vector2(0, _fp)
				var mm = get_parent().get("mario") if get_parent() else null
				if mm and is_instance_valid(mm):
					dir = 1 if mm.global_position.x > global_position.x else -1
			velocity = Vector2.ZERO
	if PortActors.below_level(self):
		queue_free()
	_update_views(delta)


func _on_body(body: Node) -> void:
	if not winged or not (body is PortMario):
		super._on_body(body)
		return
	var m: PortMario = body
	if m.state == PortMario.State.DEAD or m.state == PortMario.State.GOAL:
		return
	var stomp := m.velocity.y > 0.0 and m.global_position.y < global_position.y - 6
	if stomp and not m.is_mega() and not m.is_pounding():
		m.stomp_bounce()
		_award(m.stomp_points())
		PortSound.se("SE_EMY_KAME_FUMU")
		_lose_wings()
		return
	super._on_body(body)


func _lose_wings() -> void:
	winged = false
	mode = Mode.WALK
	collision_mask = 1
	velocity = Vector2.ZERO
	_skip_move = 1
	_update_views(0.0)


func _update_views(delta: float) -> void:
	var show := winged and mode != Mode.DEAD
	_head.visible = show
	_wing.visible = show
	_wbody.visible = show
	_spr.visible = not show
	if not show:
		super._update_views(delta)
		return
	_anim += 1
	var f: Array = FRAMES[(_anim / 3) % FRAMES.size()]
	var tx: Array = _wframes[(_anim / 3) % FRAMES.size()]
	_wbody.texture = tx[0]
	_wing.texture = tx[1]
	var flip := dir > 0  # los gráficos miran a la izquierda
	var parts := [[_wbody, -7.0, -32.0, 16.0], [_head, -11.0, -44.0, 16.0],
		[_wing, -7.0 + f[4], -32.0 + f[5], f[2] * 8.0]]
	for p in parts:
		var s: Sprite2D = p[0]
		s.flip_h = flip
		s.position = Vector2(-(p[1] + p[3]) if flip else p[1], p[2])
	move_child(_wing, get_child_count() - 1 if f[6] else _wbody.get_index())


func _respawn_reset() -> void:
	super._respawn_reset()
	winged = true
	collision_mask = 0 if fly_mode != 0 else 1
	position = _center
	_fv = -FLY_MAX if fly_mode >= 2 else 0.0
	_fd = -1
	_fp = 0.0
	_bob = 0.0
	_bob_d = 1
	_hvy = 0.0
	_update_views(0.0)
