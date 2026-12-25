class_name PortBillBlaster
extends Node2D
## Lanzador de Bill (sprite 27). MEDIDO (melonDS, B09_2): el cañón son casillas del escenario y el
## sprite no crea ningún objeto (ni el 248 BulletBillBlaster); solo hace salir balas (objectID 27).
## Datos: nybble 10 = casillas de cañón extra. El cañón ocupa la casilla del sprite y 1 + n por
## encima (comprobado en el mapa: (18,26) n=1 → 3 casillas; (30,26) y (63,23) n=0 → 2); la bala sale
## del centro de la casilla de arriba (MEDIDO: (63,23) → bala en y = 360).
## MEDIDO (tools/emu/observar.py B09_2): dispara hacia Mario (ShootDirection Auto) cada 265-302 f;
## no dispara si Mario está a menos de ~153 px (dispara con 156, no con 150).
## APROXIMADO: la espera entre 265 y 302 f se toma al azar; la primera, igual.

const BULLET := preload("res://scripts/port/actors/bullet_bill.gd")
const MIN_DIST := 153.0
## APROXIMADO (B09_2): el cañón a 188 px por delante de la pantalla dispara; el que queda a 84 px
## por detrás, no (el original borra los actores que deja atrás).
const ACT_BEHIND := 64.0
const ACT_AHEAD := 256.0
const WAIT_MIN := 265
const WAIT_MAX := 302
var height := 0
var _cool := 0


func setup(data: PackedByteArray, _p: Dictionary) -> void:
	height = PortActors.nybble(data, 10)


func _ready() -> void:
	_cool = randi_range(WAIT_MIN, WAIT_MAX)


func _physics_process(_delta: float) -> void:
	var w := get_parent()
	var m = w.get("mario") if w else null
	if m == null or not is_instance_valid(m):
		return
	if m.pipe_frozen():
		return
	_cool -= 1
	if _cool > 0:
		return
	var cx := global_position.x
	var dx: float = m.global_position.x - cx
	var cam := get_viewport().get_camera_2d()
	var l: float = cam.ds_left() if cam and cam.has_method("ds_left") else m.global_position.x - 128.0
	if absf(dx) < MIN_DIST or cx < l - ACT_BEHIND or cx > l + 256.0 + ACT_AHEAD:
		_cool = 1
		return
	_cool = randi_range(WAIT_MIN, WAIT_MAX)
	var b: PortEnemy = BULLET.new()
	var d := 1 if dx > 0 else -1
	b.dir = d
	b.position = Vector2(cx, global_position.y - 24.0 - 16.0 * height)
	w.add_child(b)
	b.launch(d)
	PortSound.se("SE_EMY_KILLER_SHOT")
