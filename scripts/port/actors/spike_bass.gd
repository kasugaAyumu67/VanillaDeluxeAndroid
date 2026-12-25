class_name PortSpikeBass
extends PortEnemy
## Spike Bass (objectID 150), creado por PortSpikeBassSpawner (sprite 283). Modelo /enemy/togepuku
## (clip swim).
## MEDIDO (melonDS, B07_1, Mario quieto y andando):
## - Se mueve respecto a la pantalla: su x avanza su velocidad más lo que avanza la cámara
##   (andando Mario a 1,5 px/f, el pez va a −1,0 px/f en el nivel = −2,5 respecto a la pantalla).
## - Persigue a Mario en x: 0,0625 px/f² hasta 2,5 px/f (velocitiesX); solo da la vuelta cuando
##   ya lo ha pasado 36,5 px.
## - Nace en y = la del generador y sube 0,25 px/f hasta 16 px bajo la superficie del agua.
## - Salto: si va hacia Mario y le quedan menos de 64 px, mantiene su vx, baja (vy +0,25/f hasta
##   +2,0) y luego sube (−0,25/f); al pasar de nuevo esos 16 px bajo la superficie sale con vy −5,25,
##   vx 2,0 hacia Mario y gravedad 0,375 px/f².
## APROXIMADO: la vuelta al agua tras el salto, la caja 24×20 y que no se pueda pisar.

const ACC := 0.0625
const VMAX := 2.5
const PASS := 36.5
const RISE := 0.25
const DEPTH := 16.0
const JUMP_DX := 64.0
const DIVE_ACC := 0.25
const DIVE_MAX := 2.0
const JUMP_VY := -5.25
const JUMP_VX := 2.0
const GRAV := 0.375
enum St { SWIM, DIVE_DOWN, DIVE_UP, AIR }
var surface := 0.0
var _st := St.SWIM
var _fvx := -2.5
var _fvy := 0.0
var _acc := 0.0
var _last_cam := NAN


func _setup() -> void:
	stompable = false
	projectile_immune = true
	uses_spawn_window = false
	hit_box = Rect2(-12, -10, 24, 20)
	view = add_model("/enemy/togepuku.nsbmd", "/enemy/togepuku.nsbca", "swim")
	if view:
		view.position.y = 10


func _cam_dx() -> float:
	var l := cam_left()
	if not is_finite(l):
		return 0.0
	var d := 0.0 if is_nan(_last_cam) else l - _last_cam
	_last_cam = l
	return d


func _step() -> void:
	var m := mario()
	if m == null:
		return
	var cdx := _cam_dx()
	var mx := m.global_position.x
	var side := 1 if mx > position.x else -1
	var swim_y := surface + DEPTH
	match _st:
		St.SWIM:
			if _fvx <= 0.0 and position.x < mx - PASS:
				_acc = 1.0
			elif _fvx >= 0.0 and position.x > mx + PASS:
				_acc = -1.0
			_fvx = clampf(_fvx + ACC * _acc, -VMAX, VMAX)
			position.y = maxf(position.y - RISE, swim_y)
			if signf(_fvx) == side and absf(mx - position.x) < JUMP_DX and m.global_position.y < surface and position.y <= swim_y:
				_st = St.DIVE_DOWN
				_fvy = 0.0
		St.DIVE_DOWN:
			_fvy += DIVE_ACC
			if _fvy >= DIVE_MAX:
				_st = St.DIVE_UP
			position.y += _fvy
		St.DIVE_UP:
			_fvy -= DIVE_ACC
			position.y += _fvy
			if position.y < swim_y and _fvy < 0.0:
				_st = St.AIR
				_fvy = JUMP_VY
				_fvx = JUMP_VX * side
		St.AIR:
			_fvy += GRAV
			position.y += _fvy
			if _fvy > 0.0 and position.y > swim_y:
				position.y = swim_y
				_fvy = 0.0
				_st = St.SWIM
	position.x += _fvx + cdx
	if view:
		view.yaw = PI / 2.0 * (1 if _fvx >= 0.0 else -1)
