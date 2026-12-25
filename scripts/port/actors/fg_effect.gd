class_name PortFgEffect
extends Node2D
## Efectos de primer plano: 316/317 "Water FG effect" (reflejos del agua, `evf_sea1_a/b`) y
## 318/319/320 "Fire FG effect" (chispas, `evf_spark1_a/b/c`), texturas de /polygon_unit del ROM.
## Se dibujan repetidos sobre la vista que contiene al sprite, delante del nivel.
## Aproximado: el desplazamiento, la opacidad y el modo de mezcla no están medidos (los nybbles del
## sprite no están documentados); mezcla aditiva, reflejos a la deriva al 60 % y chispas subiendo.

const FILES := {
	316: ["/polygon_unit/evf_sea1_a.nsbtx", "m2i_evf_sea1", Vector2(0.25, 0.125)],
	317: ["/polygon_unit/evf_sea1_b.nsbtx", "m2i_evf_sea2", Vector2(-0.1875, 0.0625)],
	318: ["/polygon_unit/evf_spark1_a.nsbtx", "m2i_evf_spark1", Vector2(0.125, -0.5)],
	319: ["/polygon_unit/evf_spark1_b.nsbtx", "m2i_evf_spark2", Vector2(-0.125, -0.75)],
	320: ["/polygon_unit/evf_spark1_c.nsbtx", "m2i_evf_spark3", Vector2(0.0625, -1.0)],
}
var type := 316
var area := Rect2()
var _tex: Texture2D
static var _cache := {}


func setup(world: Node, s: Dictionary) -> void:
	type = s.type
	var p := Vector2(s.cell) * 16.0
	area = Rect2(Vector2.ZERO, Vector2(world.data.size_tiles) * 16.0)
	for v: Rect2 in world.data.get("views", []):
		if v.has_point(p):
			area = v
			break
	z_index = 20
	var mat := CanvasItemMaterial.new()
	mat.blend_mode = CanvasItemMaterial.BLEND_MODE_ADD
	material = mat


func _ready() -> void:
	var f: Array = FILES[type]
	if not _cache.has(f[0]) and RomStore.is_ready():
		var t: Dictionary = NitroModel.new().parse_btx(NdsRom.lz77(RomStore.get_file(f[0])))
		_cache[f[0]] = ImageTexture.create_from_image(t[f[1]]) if t.has(f[1]) else null
	_tex = _cache.get(f[0])


func _process(_d: float) -> void:
	queue_redraw()


func _draw() -> void:
	if _tex == null:
		return  # sin ROM no se dibuja nada inventado
	var cam := get_viewport().get_camera_2d()
	if cam == null:
		return
	var c := cam.get_screen_center_position()
	var vis := Rect2(c - Vector2(200, 120), Vector2(400, 240)).intersection(area)
	if vis.size == Vector2.ZERO:
		return
	var tw := float(_tex.get_width())
	var th := float(_tex.get_height())
	var sc: Vector2 = FILES[type][2] * Engine.get_physics_frames()
	var ox := fposmod(sc.x, tw)
	var oy := fposmod(sc.y, th)
	var mod := Color(1, 1, 1, 0.6 if type < 318 else 1.0)
	var y := floorf((vis.position.y - oy) / th) * th + oy
	while y < vis.end.y:
		var x := floorf((vis.position.x - ox) / tw) * tw + ox
		while x < vis.end.x:
			var r := Rect2(x, y, tw, th).intersection(vis)
			if r.size.x > 0 and r.size.y > 0:
				draw_texture_rect_region(_tex, Rect2(r.position - position, r.size), Rect2(r.position - Vector2(x, y), r.size), mod)
			x += tw
		y += th
