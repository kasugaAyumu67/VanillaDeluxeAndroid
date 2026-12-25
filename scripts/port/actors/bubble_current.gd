class_name PortBubbleCurrent
extends Node2D
## Corriente de burbujas bajo el agua (sprite 48 hacia arriba, 49 hacia abajo): una columna que
## empuja a Mario verticalmente. Las burbujas son la textura `bubble` de /enemy/bubble.nsbmd (ROM).
## Aproximado (sin medir): columna de 32 px de ancho hasta 8 casillas de largo (cortada por la
## superficie del agua o el borde de la vista), empuje de 0,5 px/f² hasta 2 px/f, y burbujas que
## salen cada 12 fotogramas.

var up := true
var col := Rect2()
var _bubbles: Array = []   # [pos, vel x fase]
static var _tex: Texture2D


func setup(world: Node, s: Dictionary, is_up: bool) -> void:
	up = is_up
	var p := Vector2(s.cell) * 16.0 + Vector2(8, 0)
	var length := 8 * 16.0
	var view := Rect2(Vector2.ZERO, Vector2(world.data.size_tiles) * 16.0)
	for v: Rect2 in world.data.get("views", []):
		if v.has_point(p):
			view = v
			break
	if up:
		var top := maxf(p.y + 16.0 - length, view.position.y)
		for z: Rect2 in world.data.get("water", []):
			if z.has_point(p):
				top = maxf(top, z.position.y)
		col = Rect2(p.x - 16.0, top, 32.0, p.y + 16.0 - top)
	else:
		col = Rect2(p.x - 16.0, p.y, 32.0, minf(length, view.end.y - p.y))
	z_index = 4


static func texture() -> Texture2D:
	if _tex == null and RomStore.is_ready():
		var d := NdsRom.lz77(RomStore.get_file("/enemy/bubble.nsbmd"))
		_tex = PortBubbleCurrent.btx_from_bmd(d, "bubble")
	return _tex


## Textura `name` de la sección TEX0 de un NSBMD.
static func btx_from_bmd(d: PackedByteArray, name: String) -> Texture2D:
	if d.size() < 16 or d.slice(0, 4).get_string_from_ascii() != "BMD0":
		return null
	for i in NdsRom.u16(d, 14):
		var so := NdsRom.u32(d, 16 + 4 * i)
		if d.slice(so, so + 4).get_string_from_ascii() == "TEX0":
			var b := d.duplicate()
			b[0] = 66; b[1] = 84; b[2] = 88; b[3] = 48  # "BTX0" con la sección en +16
			b.encode_u32(16, so)
			var t: Dictionary = NitroModel.new().parse_btx(b)
			return ImageTexture.create_from_image(t[name]) if t.has(name) else null
	return null


func _physics_process(_d: float) -> void:
	var f := Engine.get_physics_frames()
	if f % 12 == 0:
		_bubbles.append([Vector2(col.position.x + 8.0 + (f / 12 % 3) * 8.0, col.end.y - 4.0 if up else col.position.y + 4.0), float(f % 7)])
	var dir := -1.0 if up else 1.0
	for b in _bubbles:
		b[0].y += dir * 1.5
		b[0].x += sin((Engine.get_physics_frames() + b[1] * 9.0) * 0.15) * 0.4
	_bubbles = _bubbles.filter(func(b): return col.grow(4.0).has_point(b[0]))
	queue_redraw()
	var m = get_parent().get("mario")
	if m == null or m.state == PortMario.State.DEAD or not m.in_water:
		return
	if col.has_point(m.global_position + Vector2(0, -8)):
		var vmax := 2.0 * PortMario.F
		m.velocity.y = clampf(m.velocity.y + dir * 0.5 * PortMario.F, -vmax, vmax) if dir < 0 else minf(m.velocity.y + 0.5 * PortMario.F, vmax)


func _draw() -> void:
	var t := texture()
	if t == null:
		return  # sin ROM no se dibuja nada inventado
	for b in _bubbles:
		draw_texture_rect(t, Rect2(b[0] - position - Vector2(4, 4), Vector2(8, 8)), false)
