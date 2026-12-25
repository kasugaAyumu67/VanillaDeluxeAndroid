class_name PortPipeGenerator
extends Node2D
## Generador de enemigos en tubería (sprite 287). Datos (spritedb de NSMBHD): nibble 10 (byte 2 alto)
## = enemigo (0 Goomba, 1 Bob-omb); nibble 11 (byte 2 bajo) = dirección (0 arriba, 1 abajo,
## 2 izquierda, 3 derecha). Saca Goombas normales (PortWalker) por la boca de la tubería más cercana.
## Esperas 113, 113 y 226 f como el original (constantes de su código); APROXIMADO: el resto, mientras la boca está en pantalla, como mucho 3 vivos a la
## vez; sale a 0,5 px/f por detrás de la tubería durante 16 px (32 hacia arriba) y luego anda.
## Bob-omb: no implementado (no se usa en el mundo 1); con enemigo 1 no saca nada.

## Esperas del original entre Goombas (PipeEnemySpawner.goombaCooldowns, NSMB-Code-Reference).
const COOLDOWNS := [113, 113, 226]
var _n := 0
const MAX_ALIVE := 3
var enemy := 0
var direction := 3
var mouth := Vector2.ZERO  # punto de los pies del enemigo al empezar a salir
var _t := 90
var _alive: Array = []
var _emerging: Array = []  # [walker, recorrido restante, paso]


func setup(data: PackedByteArray, pipes: Array, cell: Vector2i) -> void:
	enemy = data[2] >> 4
	direction = data[2] & 15
	# Tubería más cercana al sprite.
	var best = null
	var bd := INF
	for g in pipes:
		var r: Rect2i = g.rect
		var d := Vector2(r.get_center()).distance_to(Vector2(cell) + Vector2(0.5, 0.5))
		if d < bd:
			bd = d
			best = r
	var c := Vector2(cell) * 16.0 + Vector2(8, 16)
	if best != null and bd < 4.0:
		var r: Rect2 = Rect2(Vector2(best.position) * 16.0, Vector2(best.size) * 16.0)
		match direction:
			0: c = Vector2(r.get_center().x, r.position.y)
			1: c = Vector2(r.get_center().x, r.end.y + 16.0)
			2: c = Vector2(r.position.x + 8.0, r.end.y)
			3: c = Vector2(r.end.x - 8.0, r.end.y)
	mouth = c
	position = c


func _physics_process(_d: float) -> void:
	_alive = _alive.filter(func(e): return is_instance_valid(e) and e.mode != PortWalker.Mode.DEAD)
	for em in _emerging.duplicate():
		var w: PortWalker = em[0]
		if not is_instance_valid(w):
			_emerging.erase(em)
			continue
		w.position += em[2]
		em[1] -= 0.5
		if em[1] <= 0.0:
			_emerging.erase(em)
			w.z_index = 0
			w._spawn_pos = w.position
			w.process_mode = Node.PROCESS_MODE_INHERIT
	if enemy != 0:
		return
	var wd := get_parent()
	var m = wd.get("mario") if wd else null
	if m == null or not is_instance_valid(m):
		return
	var cam := get_viewport().get_camera_2d()
	var l: float = cam.ds_left() if cam and cam.has_method("ds_left") else -INF
	if mouth.x < l - 16.0 or mouth.x > l + 272.0:
		return
	_t += 1
	if _t < COOLDOWNS[_n % 3] or _alive.size() >= MAX_ALIVE:
		return
	_t = 0
	_n += 1
	var g := PortWalker.new()
	g.species = "goomba"
	var step := Vector2.ZERO
	var dist := 16.0
	match direction:
		0:
			step = Vector2(0, -0.5); dist = 32.0
			g.position = mouth + Vector2(0, 16)
		1:
			step = Vector2(0, 0.5)
			g.position = mouth + Vector2(0, -16)
		2:
			step = Vector2(-0.5, 0)
			g.position = mouth + Vector2(16, 0)
		3:
			step = Vector2(0.5, 0)
			g.position = mouth + Vector2(-16, 0)
	g.z_index = -1
	wd.add_child(g)
	g.active = true
	g.dir = 1 if direction == 3 else (-1 if direction == 2 else (1 if m.global_position.x > mouth.x else -1))
	g.process_mode = Node.PROCESS_MODE_DISABLED
	g._update_views(0.0)
	_alive.append(g)
	_emerging.append([g, dist, step])
