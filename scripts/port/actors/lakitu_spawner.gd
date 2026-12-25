class_name PortLakituSpawner
extends Node2D
## Generador de Lakitu (sprite 183 → objectID 59, ov66/lakituspawner.hpp).
## Datos: nybble 9 = id de zona (comprobado: en B02_1, F07_1 y J10_1 cada generador está dentro de
## la zona con ese id, bloque 8 del nivel). Mientras Mario está en la zona hay un Lakitu; si sale,
## el Lakitu se va.
## MEDIDO (melonDS, B02_1): Lakitu nace a 27 px por delante de Mario yendo a la izquierda a 1,86 px/f;
## tras derribarlo, el siguiente sale ~460 f después.

const LAKITU := preload("res://scripts/port/actors/lakitu.gd")
const RESPAWN := 460
var zone_id := 0
var _zone := Rect2()
var _lak: PortEnemy = null
var _wait := 0


func setup(data: PackedByteArray, _p: Dictionary) -> void:
	zone_id = PortActors.nybble(data, 9)


func _ready() -> void:
	var w := get_parent()
	var d = w.get("data") if w else null
	if d is Dictionary and d.get("zones", {}).has(zone_id):
		_zone = d.zones[zone_id]
	else:
		_zone = Rect2(global_position.x, -100000, 100000, 200000)


func lakitu_defeated() -> void:
	_lak = null
	_wait = RESPAWN


func _physics_process(_delta: float) -> void:
	var w := get_parent()
	var m = w.get("mario") if w else null
	if m == null or not is_instance_valid(m):
		return
	var inside: bool = _zone.has_point(m.global_position)
	if _lak != null and not is_instance_valid(_lak):
		_lak = null
	if _lak != null:
		if not inside:
			_lak.set("leaving", true)
			_lak = null
		return
	if _wait > 0:
		_wait -= 1
		return
	if inside:
		_lak = LAKITU.new()
		_lak.position = Vector2(m.global_position.x + 27.0, global_position.y - 16.0)
		_lak.set("spawner", self)
		w.add_child(_lak)
