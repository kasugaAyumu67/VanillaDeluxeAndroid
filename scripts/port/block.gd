class_name PortBlock
extends StaticBody2D
## Bloque "?", ladrillo o bloque oculto. Las texturas vienen del ROM del jugador.

signal spawn_item(kind: String, at: Vector2)
signal coin_collected
signal broken(at: Vector2)

enum Kind { QUESTION, BRICK, HIDDEN }

var kind := Kind.QUESTION
var contents := "coin"
var used := false
var textures := {}
var _sprite := Sprite2D.new()
var _shape := CollisionShape2D.new()
var _bump := 0.0


func setup(k: Kind, what: String, tex: Dictionary) -> void:
	kind = k
	contents = what
	textures = tex


func _ready() -> void:
	collision_layer = 1
	collision_mask = 0
	var r := RectangleShape2D.new()
	r.size = Vector2(16, 16)
	_shape.shape = r
	_shape.position = Vector2(8, 8)
	add_child(_shape)
	_sprite.centered = false
	add_child(_sprite)
	match kind:
		Kind.QUESTION: _sprite.texture = textures.qblock
		Kind.BRICK: _sprite.texture = textures.brick
		Kind.HIDDEN:
			_sprite.visible = false
			# Solo se puede golpear desde abajo: colisión de un sentido invertida.
			_shape.one_way_collision = true
			_shape.rotation = PI
	add_to_group("blocks")


func _process(delta: float) -> void:
	if not used and kind != Kind.HIDDEN:
		var key := "qblock_anim" if kind == Kind.QUESTION else "brick_anim"
		if textures.has(key):
			var a: Dictionary = textures[key]
			_sprite.texture = a.frames[PortTileAnim.frame_for(a.durations, Engine.get_physics_frames())]
	if _bump > 0.0:
		_bump = maxf(0.0, _bump - delta)
		_sprite.position.y = -sin((1.0 - _bump / 0.15) * PI) * 5.0


func hit_from_below(player: PortMario) -> void:
	if used:
		return
	_bump = 0.15
	PortSound.se("SE_PLY_HIT_BLOCK")
	_hit_enemies_on_top()
	_bump_coin_on_top()
	match kind:
		Kind.BRICK:
			if contents == "":
				if player.size == PortMario.Size.BIG:
					_break()
				return
			_give(player)
		_:
			_give(player)


func hit_from_above(player: PortMario) -> void:
	if kind == Kind.BRICK and contents == "" and player.size == PortMario.Size.BIG:
		_break()
	elif not used and kind != Kind.HIDDEN:
		hit_from_below(player)


func _give(player: PortMario) -> void:
	used = true
	_sprite.visible = true
	_sprite.texture = textures.used
	if kind == Kind.HIDDEN:
		_shape.one_way_collision = false
		_shape.rotation = 0.0
	if contents == "coin":
		_coin_pop()
		# Medido: la moneda del bloque se cuenta cuando termina de saltar (29 fotogramas después).
		for i in 29:
			await get_tree().physics_frame
		coin_collected.emit()
	else:
		# Medido: el bloque del champiñón da la flor de fuego si Mario ya es grande.
		var c := contents
		if c == "mushroom" and player != null and player.size == PortMario.Size.BIG:
			c = "flower"
		spawn_item.emit(c, global_position + Vector2(8, 0))


## Golpe de Mega Mario: los ladrillos se rompen y los bloques con contenido lo sueltan.
func smash() -> void:
	if kind == Kind.HIDDEN and used == false:
		return
	if not used and contents != "":
		_give(null)
	_break()


func _coin_pop() -> void:
	var s := Sprite2D.new()
	s.texture = textures.coin
	s.position = Vector2(8, -8)
	add_child(s)
	var tw := create_tween()
	tw.tween_property(s, "position:y", -48.0, 0.25).set_ease(Tween.EASE_OUT)
	tw.tween_property(s, "position:y", -24.0, 0.15)
	tw.tween_callback(s.queue_free)


func _break() -> void:
	PortSound.se("SE_OBJ_BLOCK_BREAK")
	# Deja de chocar en el acto (Mega Mario lo atraviesa en el mismo fotograma).
	collision_layer = 0
	for c in get_children():
		if c is CollisionShape2D:
			c.disabled = true
	broken.emit(global_position + Vector2(8, 8))
	# Trozos originales: sprite `obj/A_block_hahen_ncg.bin` (tiles 0-3) con la paleta común.
	var tex := RomStore.get_obj_sprite("/obj/A_block_hahen_ncg.bin", 0, 2, 2, "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin", 0)
	for k in 4:
		var piece := Sprite2D.new()
		piece.texture = tex
		piece.scale = Vector2(0.5, 0.5)
		piece.global_position = global_position + Vector2(4 + (k % 2) * 8, 4 + (k / 2) * 8)
		get_parent().add_child(piece)
		var dir := -1.0 if k % 2 == 0 else 1.0
		var up := -40.0 if k < 2 else -20.0
		var tw := piece.create_tween().set_parallel()
		tw.tween_property(piece, "position:x", piece.position.x + dir * 40.0, 0.8)
		tw.tween_property(piece, "rotation", dir * TAU * 2.0, 0.8)
		var y0 := piece.position.y
		tw.tween_method(func(t: float): piece.position.y = y0 + up * t * 2.0 + 260.0 * t * t, 0.0, 1.0, 0.8)
		tw.chain().tween_callback(piece.queue_free)
	_hit_enemies_on_top()
	queue_free()


## Medido (partida 5, sala secundaria): una moneda justo encima del bloque golpeado salta y se
## cuenta 29 fotogramas después, como la moneda de un bloque.
func _bump_coin_on_top() -> void:
	for c in get_tree().get_nodes_in_group("coins"):
		if c.is_queued_for_deletion():
			continue
		if (c.global_position - (global_position + Vector2(0, -16))).length() < 0.5:
			c.remove_from_group("coins")
			c.visible = false
			_coin_pop()
			for i in 29:
				await get_tree().physics_frame
			if is_instance_valid(c):
				PortEffect.sparkle(get_parent(), c.global_position + Vector2(8, -16))
				c.collected.emit()
				c.queue_free()
			return


func _hit_enemies_on_top() -> void:
	for e in get_tree().get_nodes_in_group("enemies"):
		var p: Vector2 = e.global_position
		if absf(p.x - (global_position.x + 8)) < 14 and absf(p.y - global_position.y) < 4:
			e.knock_out()
