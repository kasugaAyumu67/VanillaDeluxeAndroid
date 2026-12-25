class_name PortPipe
extends StaticBody2D
## Tubería del nivel como cuerpo propio (dibujo: texturas originales de `polygon_unit/I_dokan.nsbtx`).
## Mega Mario la rompe: trozos originales `obj/I_dokan_hahen_ncg.bin`.

const TILE := 16
var rect := Rect2i()


func setup(r: Rect2i, img: Image) -> void:
	rect = r
	collision_layer = 1
	position = Vector2(r.position * TILE)
	var cs := CollisionShape2D.new()
	var rs := RectangleShape2D.new()
	rs.size = Vector2(r.size * TILE)
	cs.shape = rs
	cs.position = rs.size / 2.0
	add_child(cs)
	var s := Sprite2D.new()
	s.texture = ImageTexture.create_from_image(img)
	s.centered = false
	add_child(s)


func smash() -> void:
	PortSound.se("SE_OBJ_DOKAN_BREAK")
	collision_layer = 0
	for c in get_children():
		if c is CollisionShape2D:
			c.disabled = true
	var tex := RomStore.get_obj_sprite("/obj/I_dokan_hahen_ncg.bin", 0, 2, 2, "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin", 0)
	var parent := get_parent()
	for k in rect.size.x * rect.size.y:
		var piece := Sprite2D.new()
		piece.texture = tex
		piece.global_position = global_position + Vector2((k % rect.size.x) * TILE + 8, (k / rect.size.x) * TILE + 8)
		parent.add_child(piece)
		var dir := -1.0 if k % 2 == 0 else 1.0
		var tw := piece.create_tween().set_parallel()
		tw.tween_property(piece, "position:x", piece.position.x + dir * 48.0, 0.9)
		tw.tween_property(piece, "rotation", dir * TAU * 2.0, 0.9)
		var y0 := piece.position.y
		tw.tween_method(func(t: float): piece.position.y = y0 - 60.0 * t * 2.0 + 300.0 * t * t, 0.0, 1.0, 0.9)
		tw.chain().tween_callback(piece.queue_free)
	queue_free()
