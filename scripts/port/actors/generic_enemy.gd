class_name PortGenericEnemy
extends PortEnemy
## Enemigo configurable solo con datos (kind "generic_enemy" en data/actor_registry.json).
## Sirve para los enemigos sencillos de los mundos 2-8 sin escribir un script por sprite:
## basta una entrada con el modelo del ROM y el tipo de movimiento. Los que tengan reglas propias
## (jefes, enemigos con fases) siguen teniendo su clase.
##
## params (todos opcionales salvo `model`):
##   model, anim, play        modelo .nsbmd del ROM, animación .nsbca y clip inicial
##   scale                    escala del modelo (1 = tamaño normal del port)
##   motion                   "walk" | "patrol" | "vpatrol" | "float" | "chase" | "hop" | "static"
##   speed                    px/fotograma (walk, patrol, vpatrol, chase)
##   range                    px a cada lado del punto de aparición (patrol, vpatrol)
##   amp, period              amplitud (px) y periodo (fotogramas) de float
##   hop_vy, hop_wait         impulso y espera entre saltos (hop)
##   ledge                    true: se da la vuelta en los bordes (walk)
##   chase_y                  true: también sigue la altura de Mario (chase)
##   face                     true: gira el modelo hacia donde va (yaw ±90°)
##   stompable, immune        se puede pisar / inmune a proyectiles
##   hitbox                   [x, y, ancho, alto] respecto al origen (pies)
##   points                   puntos al derrotarlo (por defecto los del pisotón)
##   sound                    sonido del ROM al derrotarlo
##   dir_nybble               nybble (numeración Sprite DB) que, si vale 1, hace que empiece a la derecha
## Todo valor no medido es APROXIMADO; anótalo en el "note" de la entrada.

const G := 0.1875
const MAX_FALL := 4.0

var p: Dictionary = {}
var sprite_data := PackedByteArray()
var _gvy := 0.0
var _gt := 0
var _hop_t := 0


func configure(params: Dictionary, data: PackedByteArray) -> void:
	p = params
	sprite_data = data


func _setup() -> void:
	stompable = bool(p.get("stompable", true))
	projectile_immune = bool(p.get("immune", false))
	var hb: Array = p.get("hitbox", [])
	if hb.size() == 4:
		hit_box = Rect2(hb[0], hb[1], hb[2], hb[3])
	var dn := int(p.get("dir_nybble", -1))
	if dn >= 0 and sprite_data.size() == 6 and PortActors.nybble(sprite_data, dn) == 1:
		dir = 1
	if p.has("model"):
		view = add_model(p.model, p.get("anim", ""), p.get("play", ""), float(p.get("scale", 1.0)))
	_face()


func _face() -> void:
	if view and bool(p.get("face", true)):
		view.yaw = PI / 2.0 * dir


func _on_activate() -> void:
	_face()


func _turn() -> void:
	dir = -dir
	_face()


func _wall_ahead() -> bool:
	var a := global_position + Vector2(0, -6)
	var q := PhysicsRayQueryParameters2D.create(a, a + Vector2(dir * 9.0, 0), 1)
	return not get_world_2d().direct_space_state.intersect_ray(q).is_empty()


func _gravity_step() -> bool:
	_gvy = minf(_gvy + G, MAX_FALL)
	var g := ground_below(global_position + Vector2(0, -8), 8.0 + maxf(_gvy, 0.0) + 1.0)
	if _gvy >= 0.0 and g != INF:
		position.y += g - global_position.y
		_gvy = 0.0
		return true
	position.y += _gvy
	return false


func _step() -> void:
	_gt += 1
	var sp := float(p.get("speed", 0.5))
	var rng := float(p.get("range", 48.0))
	match String(p.get("motion", "walk")):
		"walk":
			if _wall_ahead():
				_turn()
			var on_floor := _gravity_step()
			if on_floor and bool(p.get("ledge", false)) and ground_below(global_position + Vector2(dir * 8.0, -2), 12.0) == INF:
				_turn()
			position.x += dir * sp
		"patrol":
			position.x += dir * sp
			if (position.x - _spawn_pos.x) * dir > rng:
				_turn()
		"vpatrol":
			position.y += dir * sp
			if (position.y - _spawn_pos.y) * dir > rng:
				dir = -dir
		"float":
			var per := maxf(1.0, float(p.get("period", 120)))
			position.y = _spawn_pos.y + sin(TAU * _gt / per) * float(p.get("amp", 16.0))
		"chase":
			var m := mario()
			if m:
				var want := 1 if m.global_position.x > global_position.x else -1
				if want != dir:
					dir = want
					_face()
				if bool(p.get("chase_y", false)):
					position.y = move_toward(position.y, m.global_position.y, sp * 0.5)
			position.x += dir * sp
		"hop":
			var on_floor := _gravity_step()
			if on_floor:
				_hop_t += 1
				if _hop_t >= int(p.get("hop_wait", 60)):
					_hop_t = 0
					_gvy = float(p.get("hop_vy", -4.0))
					position.y += _gvy
			else:
				position.x += dir * sp
				if _wall_ahead():
					_turn()
		_:
			pass
	if PortActors.below_level(self):
		queue_free()


func _stomped(m: PortMario) -> void:
	m.stomp_bounce()
	_award(int(p.get("points", m.stomp_points())))
	defeat(0)


func _on_defeat() -> void:
	if p.has("sound"):
		PortSound.se(p.sound)


func debug_state() -> String:
	return "Genérico(%s %s d%d)" % [p.get("motion", "walk"), global_position.round(), dir]
