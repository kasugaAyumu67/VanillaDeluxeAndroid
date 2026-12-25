class_name PortTightrope
extends StaticBody2D
## Sprite 142 «Tightrope»: cuerda floja de N4 casillas de largo y N5 (con signo) de desnivel.
## Gráficos del ROM: `enemy/rope.nsbtx` (cuerda) y `enemy/rope_end.nsbmd` (amarres).
## Se puede pisar desde arriba; se hunde un poco bajo Mario (aproximado, no medido).

var data := PackedByteArray()
var _a := Vector2.ZERO
var _b := Vector2.ZERO
var _sag := 0.0
var _rope: Texture2D
var _end: Texture2D
var _seg := SegmentShape2D.new()
var _mx := 0.0
var _walk := 0


func _ready() -> void:
	collision_layer = 1
	collision_mask = 0
	var length: int = PortPlatUtil.nyb(data, 4)
	var height: int = PortPlatUtil.signed4(PortPlatUtil.nyb(data, 5))
	_a = Vector2(0, -8)
	_b = _a + Vector2(maxf(1.0, length) * 16.0, -height * 16.0)  # positivo = sube (encaja con los salientes de A08_1)
	_rope = PortPlatUtil.first_tex("/enemy/rope.nsbtx")
	_end = PortPlatUtil.first_tex("/enemy/rope_end.nsbmd")
	_seg.a = _a
	_seg.b = _b
	var cs := CollisionShape2D.new()
	cs.shape = _seg
	cs.one_way_collision = true
	add_child(cs)


func _physics_process(_delta: float) -> void:
	var m := PortPlatUtil.mario_of(self)
	var target := 0.0
	if PortPlatUtil.stands_on(m, self):
		target = 4.0
		_mx = m.global_position.x - global_position.x
		if absf(m.velocity.x) > 10.0:
			_walk += 1
			if _walk % 16 == 1:
				PortSound.se("SE_PLY_WALK_ON_ROPE")
	_sag = move_toward(_sag, target, 0.5)
	queue_redraw()


func _draw() -> void:
	var span := _b - _a
	var k := clampf(_mx / span.x, 0.0, 1.0) if span.x != 0.0 else 0.5
	var mid := _a + span * k + Vector2(0, _sag)
	for seg in [[_a, mid], [mid, _b]]:
		var p: Vector2 = seg[0]
		var q: Vector2 = seg[1]
		var d := q - p
		if _rope and d.length() > 0.5:
			draw_set_transform(p, d.angle(), Vector2.ONE)
			draw_texture_rect_region(_rope, Rect2(0, -_rope.get_height() / 2.0, d.length(), _rope.get_height()),
				Rect2(0, 0, d.length(), _rope.get_height()))
	draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
	if _end:
		for p in [_a, _b]:
			draw_texture(_end, p - _end.get_size() / 2.0)


func _notification(what: int) -> void:
	if what == NOTIFICATION_READY:
		texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED
		texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
