class_name PortWhomp
extends PortEnemy
## Whomp (sprite 64 → objectID 73, ov34/whomp.hpp). Modelo /enemy/battan (clips walk, attack01…).
## Datos: nybble 11 = 1 anda (walkVelocities ±0,25 px/f); si no, se queda quieto.
## MEDIDO (melonDS, C09_1, Mario quieto a varias distancias):
## - Ataca si Mario está a 46-70 px en horizontal (a 28 px o a 72 px no lo hace).
## - Salto: vy −3,0 y gravedad 0,1875 hasta 22,5 px de alto; espera 15 f; cae de frente hacia Mario
##   girando 1024/65536 de vuelta por fotograma (16 f hasta quedar tumbado) con la misma gravedad.
## - Tumbado 223 f; tiembla 34 f (±512 cada fotograma); se levanta en 64 f (−256 por fotograma);
##   espera 32 f de pie antes de poder atacar otra vez.
## APROXIMADO: daño al tocarlo de pie o mientras cae; tumbado se puede pisar y un golpe en
## picado lo elimina (sin las monedas ni los trozos); el giro se dibuja girando el sprite.

const WALK := 0.25
const NEAR := 46.0
const FAR := 70.0
const HOP_VY := -3.0
const GRAV := 0.1875
const HOVER := 15
const FALL_STEP := 1024
const LIE := 223
const SHAKE := 34
const RISE_STEP := 256
const STAND := 32
enum St { IDLE, HOP, HOVER, FALL, LIE, SHAKE, RISE, STAND }
var walker := false
var _st := St.IDLE
var _t2 := 0
var _wvy := 0.0
var _ground := 0.0
var _rot := 0
var _face := -1
var _h := 48.0
var _top := StaticBody2D.new()
var _top_shape := CollisionShape2D.new()


func setup(data: PackedByteArray, _p: Dictionary) -> void:
	walker = PortActors.nybble(data, 11) == 1


func _setup() -> void:
	stompable = false
	projectile_immune = true
	uses_spawn_window = true
	view = add_model("/enemy/battan.nsbmd", "/enemy/battan.nsbca", "walk" if walker else "")
	if view:
		_h = view.target_px
	hit_box = Rect2(-14, -_h, 28, _h)
	_ground = position.y
	var r := RectangleShape2D.new()
	r.size = Vector2(_h, 12)
	_top_shape.shape = r
	_top_shape.disabled = true
	_top.collision_layer = 1
	_top.collision_mask = 0
	_top.add_child(_top_shape)
	add_child(_top)


func _vulnerable() -> bool:
	return _st == St.LIE or _st == St.SHAKE


func _step() -> void:
	var m := mario()
	if m == null:
		return
	var dx := m.global_position.x - position.x
	_t2 += 1
	match _st:
		St.IDLE:
			_face = 1 if dx > 0 else -1
			if walker:
				var nx := position.x + WALK * _face
				if ground_below(Vector2(nx + 14.0 * _face, position.y - 4), 12.0) != INF:
					position.x = nx
			if absf(dx) >= NEAR and absf(dx) <= FAR:
				_go(St.HOP)
				_wvy = HOP_VY
		St.HOP:
			_wvy += GRAV
			position.y += _wvy
			if _wvy >= 0.0:
				_go(St.HOVER)
		St.HOVER:
			if _t2 >= HOVER:
				_go(St.FALL)
				_wvy = 0.0
		St.FALL:
			_rot = mini(_rot + FALL_STEP, 16384)
			_wvy += GRAV
			position.y = minf(position.y + _wvy, _ground)
			if _rot >= 16384 and position.y >= _ground:
				_go(St.LIE)
				PortSound.se("SE_EMY_BATTAN_FALLDOWN")
				_top_shape.disabled = false
		St.LIE:
			if _t2 >= LIE:
				_go(St.SHAKE)
		St.SHAKE:
			if view:
				view.rotation = _angle() + (0.05 if _t2 % 4 == 1 else -0.05 if _t2 % 4 == 3 else 0.0)
			if _t2 >= SHAKE:
				_go(St.RISE)
				_top_shape.disabled = true
		St.RISE:
			_rot = maxi(_rot - RISE_STEP, 0)
			if _rot == 0:
				_go(St.STAND)
		St.STAND:
			if _t2 >= STAND:
				_go(St.IDLE)
	_pose()


func _go(s: St) -> void:
	_st = s
	_t2 = 0


func _angle() -> float:
	return float(_rot) / 65536.0 * TAU * _face


func _pose() -> void:
	# Gira alrededor del borde delantero de la base (cae de cara hacia Mario).
	var a := _angle()
	var pivot := Vector2(14.0 * _face, 0.0)
	if view and _st != St.SHAKE:
		view.rotation = a
		view.position = pivot + (-pivot).rotated(a)
	if view:
		view.yaw = PI / 2.0 * _face
	# Caja: de pie, alta; tumbado, a lo largo del suelo por delante.
	if _rot >= 8192:
		hit_box = Rect2(minf(14.0 * _face, 14.0 * _face + _h * _face), -14, _h, 14)
		_top.position = Vector2(14.0 * _face + _h * 0.5 * _face, -6)
	else:
		hit_box = Rect2(-14, -_h, 28, _h)


func _mario_touch(m: PortMario) -> void:
	if m.state == PortMario.State.DEAD or m.state == PortMario.State.GOAL:
		return
	if _st == St.LIE or _st == St.SHAKE:
		if m.is_pounding() and _is_stomp(m):
			_award(1000)
			PortSound.se("SE_EMY_BATTAN_BREAK")
			defeat(0)
		return
	if m.is_star() or m.is_mega():
		if _star_kill(m):
			return
	_hurt_mario(m)
