class_name PortSushi
extends PortEnemy
## Sushi, el tiburón (sprite 67), y su generador (sprite 247, clase interna Spawner).
## Modelo `enemy/hojiro.nsbmd`, animación `swim` (hojiro.nsbca, 51 cuadros).
## Datos (spritedb de NSMBHD): nibble 11 (byte 2 bajo) = movimiento; nibble 8 (byte 3 alto) = velocidad.
## MEDIDO en melonDS (1-A, A06_2; objs, contador de animación +0x488 y cámara 0x2085AB4):
## - Movimiento 3 (los del nivel): se activa cuando el borde izquierdo de la cámara llega a 368 px
##   antes de su casilla; entonces aparece por la izquierda (cámara − 32) en un carril fijo:
##   vista + 240 si Mario está por encima de vista + 163, si no vista + 112. Nunca cambia de altura.
## - Todos los Sushi hacen lo mismo: se deslizan frenando 1/32 px/f desde v0 hasta pararse, esperan,
##   se preparan 7 f (animación a 3) y embisten a vd frenando 1/32 hasta vc. Animación a 2 al
##   deslizarse y parado; en la embestida empieza en 3 y baja 1/16 por fotograma hasta 1.
##   Tipos (v0, vd, vc, fotograma de la embestida): del nivel 2,5 / 1,5 / 1,5 / 105;
##   generador rápido 2 / 3 / 2 / 81; generador lento 1 / 2 / 1 / 57.
## - Desaparecen al pasar cámara + 399 (hacia la derecha) o cámara − 146 (hacia la izquierda).
## - Movimiento 0 (ida y vuelta ±64 px a 0,5 px/f): APROXIMADO, no aparece en el mundo 1.
## No se puede pisar; lo derriban los proyectiles, la estrella y Mega Mario (+200).

const DECEL := 1.0 / 32.0
const WINDUP := 7

var movement := 3
var speed_sel := 0
var _center := 0.0
## Parámetros de la embestida (ver arriba); los fija setup() o el generador.
var v0 := 2.5
var vd := 1.5
var vc := 1.5
var t_dash := 105
var _lt := -1
var _v := 0.0
var _launched := false


func setup(data: PackedByteArray) -> void:
	movement = data[2] & 15
	speed_sel = data[3] >> 4


func _setup() -> void:
	stompable = false
	hit_box = Rect2(-22, -16, 44, 14)
	_center = position.x
	view = add_model("/enemy/hojiro.nsbmd", "/enemy/hojiro.nsbca", "swim")
	if movement == 3:
		uses_spawn_window = false
		visible = false


## Borde superior de la vista del nivel donde está (los carriles se miden desde ahí).
func _view_top() -> float:
	var w := world()
	var d = w.get("data") if w else null
	if d is Dictionary:
		for v: Rect2 in d.get("views", []):
			if v.has_point(position):
				return v.position.y
	return position.y - 128.0


func _face() -> void:
	if view:
		view.yaw = PI / 2.0 * dir


func _on_activate() -> void:
	_face()


func current_hit_box() -> Rect2:
	return hit_box if _launched or movement == 0 else Rect2()


func _vulnerable() -> bool:
	return _launched or movement == 0


## Lanza un Sushi del generador o del nivel: aparece en `at` mirando hacia `d`.
func launch(at: Vector2, d: int) -> void:
	position = at
	dir = d
	_lt = 0
	_v = v0
	_launched = true
	visible = true
	_face()
	if view:
		view.speed = 2.0


func _step() -> void:
	if movement == 0:
		position.x += dir * 0.5 * (1.0 + 0.25 * speed_sel)
		if absf(position.x - _center) > 64.0:
			dir = -dir
			_face()
		return
	var l := cam_left()
	if not _launched:
		# Del nivel: espera a que la cámara llegue (borde izquierdo = casilla − 368).
		if l >= _center - 8.0 - 368.0:
			var m := mario()
			var top := _view_top()
			var lane := 240.0 if m and m.global_position.y < top + 163.0 else 112.0
			launch(Vector2(l - 32.0, top + lane), 1)
		return
	_lt += 1
	if _lt < t_dash:
		_v = maxf(_v - DECEL, 0.0)
		if view:
			view.speed = 3.0 if _lt >= t_dash - WINDUP else 2.0
	elif _lt == t_dash:
		_v = vd
	else:
		_v = maxf(_v - DECEL, vc)
	if _lt >= t_dash and view:
		view.speed = maxf(3.0 - (_lt - t_dash + 1) / 16.0, 1.0)
	position.x += dir * _v
	if (dir > 0 and position.x - l >= 399.0) or (dir < 0 and position.x - l <= -146.0):
		queue_free()


func _on_defeat() -> void:
	PortSound.se("SE_EMY_KAME_HIT_1")


func debug_state() -> String:
	return "Sushi(m%d %s d%d)" % [movement, global_position.round(), dir]


## Generador de Sushi (sprite 247; byte 3 = zona del nivel). MEDIDO en melonDS (1-A, A06_2):
## mientras la vista toca su zona, cada 241 f lanza una pareja desde la derecha (hacia la izquierda):
## uno rápido en cámara + 320 y uno lento en cámara + 304, en uno de tres pares de carriles
## (zona + 96/192, 144/240, 224/128). El primero sale al entrar la vista en la zona.
## (Una vez se midió un intervalo de 181 f; se usa 241.)
class Spawner extends Node2D:
	const EVERY := 241
	const LANES := [[96.0, 192.0], [144.0, 240.0], [224.0, 128.0]]
	var zone_id := 0
	var _zone := Rect2()
	var _t := EVERY

	func _ready() -> void:
		var w := get_parent()
		var d = w.get("data") if w else null
		if d is Dictionary and d.get("zones", {}).has(zone_id):
			_zone = d.zones[zone_id]
		else:
			_zone = Rect2(global_position.x - 256.0, -100000, 512.0, 200000)

	func _physics_process(_d: float) -> void:
		var w := get_parent()
		var m = w.get("mario") if w else null
		if m == null or not is_instance_valid(m) or m.state == PortMario.State.DEAD:
			return
		var cam := get_viewport().get_camera_2d()
		if cam == null or not cam.has_method("ds_left"):
			return
		var l: float = cam.ds_left()
		if l + 256.0 < _zone.position.x or l > _zone.end.x:
			_t = EVERY
			return
		_t += 1
		if _t < EVERY:
			return
		_t = 0
		var pair: Array = LANES[randi() % LANES.size()]
		_spawn(w, Vector2(l + 320.0, _zone.position.y + pair[0]), 2.0, 3.0, 2.0, 81)
		_spawn(w, Vector2(l + 304.0, _zone.position.y + pair[1]), 1.0, 2.0, 1.0, 57)

	func _spawn(w: Node, at: Vector2, a: float, b: float, c: float, td: int) -> void:
		var s := PortSushi.new()
		s.movement = 2
		s.uses_spawn_window = false
		s.v0 = a
		s.vd = b
		s.vc = c
		s.t_dash = td
		w.add_child(s)
		s.launch(at, -1)
