class_name PortSpikeBassSpawner
extends Node2D
## Generador de Spike Bass (sprite 283 → objectID 157, ov58/spikebassspawner.hpp).
## Datos: nybble 9 = id de zona (Settings.zoneID). MEDIDO (melonDS, B07_1): no hay pez hasta que
## Mario entra en la zona; entonces nace uno a la altura del generador, ~30 px por fuera del borde
## derecho de la pantalla, yendo hacia Mario.
## APROXIMADO: la espera antes de sacar otro (spawnCooldown, 120 f) y que se vaya si Mario sale.

const BASS := preload("res://scripts/port/actors/spike_bass.gd")
const COOLDOWN := 120
var zone_id := 0
var _zone := Rect2()
var _surface := 0.0
var _fish: PortEnemy = null
var _wait := 0


func setup(data: PackedByteArray, _p: Dictionary) -> void:
	zone_id = PortActors.nybble(data, 9)


func _ready() -> void:
	var d = get_parent().get("data") if get_parent() else null
	_zone = Rect2(global_position.x - 4096, -100000, 8192, 200000)
	_surface = global_position.y - 48.0
	if d is Dictionary:
		if d.get("zones", {}).has(zone_id):
			_zone = d.zones[zone_id]
		for wz: Rect2 in d.get("water", []):
			if wz.has_point(global_position + Vector2(0, -8)):
				_surface = wz.position.y
				break


func _physics_process(_delta: float) -> void:
	var w := get_parent()
	var m = w.get("mario") if w else null
	if m == null or not is_instance_valid(m):
		return
	if _fish != null and not is_instance_valid(_fish):
		_fish = null
		_wait = COOLDOWN
	var inside: bool = _zone.has_point(m.global_position)
	if _fish != null:
		if not inside:
			_fish.queue_free()
			_fish = null
		return
	if _wait > 0:
		_wait -= 1
		return
	if not inside:
		return
	var cam := get_viewport().get_camera_2d()
	var l: float = cam.ds_left() if cam and cam.has_method("ds_left") else m.global_position.x - 96.0
	_fish = BASS.new()
	_fish.position = Vector2(l + 256.0 + 30.0, global_position.y)
	_fish.set("surface", _surface)
	w.add_child(_fish)
