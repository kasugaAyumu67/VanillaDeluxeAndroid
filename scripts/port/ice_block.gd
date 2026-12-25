class_name PortIceBlock
extends StaticBody2D
## Enemigo congelado por una bola de hielo (como en Mario vs Luigi / NSMB Wii): bloque de hielo sólido
## sobre el que se puede saltar. Como en MvL: se rompe con un golpe de trasero o golpeándolo desde
## abajo (aquí también con el coletazo; el enemigo muere, +200) y la bola de fuego no le hace nada; si
## no, a los 3 s se rompe solo y suelta al enemigo vivo. Tamaño 0,65 unidades de MvL (≈ 20 px).
## Gráficos de la copia del jugador de Mario vs Luigi (`frozencube`, `ice-break`).

const MELT := 180       # fotogramas congelado: AutoBreakFrames del Goomba en Mario vs Luigi (180 = 3 s)
const SHAKE := 60       # tiembla antes de soltarlo (a ojo)
var enemy: PortWalker
var _t := 0
var _cube := Sprite2D.new()
var _size := Vector2(20, 20)


static func freeze(e: PortWalker) -> void:
	var w := e.get_parent()
	if w == null:
		return
	var b := PortIceBlock.new()
	b.enemy = e
	b.position = e.global_position
	if e.species != "goomba":
		b._size = Vector2(20, 30)
	w.add_child(b)
	e.reparent(b)
	e.position = Vector2.ZERO
	e.process_mode = Node.PROCESS_MODE_DISABLED
	e.modulate = Color(0.75, 0.9, 1.0)
	e.remove_from_group("enemies")
	PortCatalog.sfx("congelar")


func _ready() -> void:
	collision_layer = 1
	collision_mask = 0
	add_to_group("ice_blocks")
	var cs := CollisionShape2D.new()
	var r := RectangleShape2D.new()
	r.size = _size
	cs.shape = r
	cs.position = Vector2(0, -_size.y / 2.0)
	add_child(cs)
	var t := PortModAssets.tex("frozencube.png")
	if t:
		_cube.texture = t
		_cube.scale = _size / t.get_size()
	_cube.position = Vector2(0, -_size.y / 2.0)
	_cube.z_index = 1
	_cube.modulate.a = 0.7  # el enemigo se ve dentro del hielo
	add_child(_cube)


func _physics_process(_d: float) -> void:
	_t += 1
	_cube.offset.x = (1.0 if (_t / 2) % 2 == 0 else -1.0) / _cube.scale.x if _t > MELT - SHAKE else 0.0
	if _t >= MELT:
		release()
		return
	for m in get_tree().get_nodes_in_group("player"):
		if m is PortMario:
			var dx := absf(m.global_position.x - global_position.x)
			if m.leaf and m.tail_t > 0 and dx < _size.x / 2.0 + PortMario.TAIL_REACH and absf(m.global_position.y - global_position.y) < 16.0:
				shatter()
				return


func hit_from_below(_player: PortMario) -> void:
	shatter()


func hit_from_above(_player: PortMario) -> void:  # golpe de trasero
	shatter()


func shatter() -> void:
	var w := get_parent()
	PortCatalog.sfx("hielo_romper")
	if w and w.has_method("add_score"):
		w.add_score(200, global_position + Vector2(-8, -36))
	# (Partículas de rotura de MvL pendientes de portar desde su ParticleSystem; no se dibujan trozos inventados.)
	if enemy:
		enemy.queue_free()
	queue_free()


func release() -> void:
	PortCatalog.sfx("hielo_derretir")
	var w := get_parent()
	if enemy and w:
		enemy.reparent(w)
		enemy.modulate = Color.WHITE
		enemy.process_mode = Node.PROCESS_MODE_INHERIT
		enemy.add_to_group("enemies")
	enemy = null
	queue_free()
