class_name PortCheepCheep
extends PortEnemy
## Cheep Cheep (sprite 31). Modelo `enemy/pukupuku.nsbmd`, animación `swim` (pukupuku.nsbca).
## Datos (spritedb de NSMBHD): nibble 11 (byte 2, bajo) = tipo: 0 nada, 1 verde que persigue a
## Mario; nibble 8 (byte 3, alto) = más lento.
## Movimiento: tipo 0 nada recto en horizontal a 0,5 px/f (MEDIDO en melonDS, A06_2); 0,375 si es "lento"
## (sin medir); la ondulación de ±6 px cada 128 f solo queda en el tipo 1 (sin medir) y se da la vuelta
## contra una pared; tipo 1 además se acerca a la altura de Mario a 0,25 px/f.
## No se puede pisar (bajo el agua tocarlo hace daño); lo derriban los proyectiles, la estrella y
## Mega Mario (+200).

var kind := 0
var slow := false
var _base_y := 0.0
var _ph := 0.0


func setup(data: PackedByteArray) -> void:
	kind = data[2] & 15
	slow = (data[3] >> 4) != 0


func _setup() -> void:
	stompable = false
	hit_box = Rect2(-8, -14, 16, 14)
	_base_y = position.y
	view = add_model("/enemy/pukupuku.nsbmd", "/enemy/pukupuku.nsbca", "swim")
	if view:
		view.position.y = -1.0
		view.speed = 0.5  # medido en melonDS (contador +0x488): 0,5 cuadros por fotograma


func _on_activate() -> void:
	if view:
		view.set_facing(dir)


func _step() -> void:
	var sp := 0.375 if slow else 0.5
	var nx := position.x + dir * sp
	# Pared delante: se da la vuelta.
	var q := PhysicsPointQueryParameters2D.new()
	q.position = Vector2(nx + dir * 8.0, position.y - 7.0)
	q.collision_mask = 1
	if not get_world_2d().direct_space_state.intersect_point(q, 1).is_empty():
		dir = -dir
		if view:
			view.set_facing(dir)
	else:
		position.x = nx
	_ph += 1.0
	if kind == 1:
		var m := mario()
		if m:
			_base_y = move_toward(_base_y, m.global_position.y - 6.0, 0.25)
	# Medido en melonDS (A06_2, tipo 0): recto a 0,5 px/f, sin ondulación.
	position.y = _base_y + (sin(_ph * TAU / 128.0) * 6.0 if kind == 1 else 0.0)
	if not on_screen(160.0):
		# Lejos de la cámara vuelve a su sitio y espera (como los caminantes).
		position = _spawn_pos
		_base_y = _spawn_pos.y
		active = false


func debug_state() -> String:
	return "Cheep(%s d%d)" % [global_position.round(), dir]
