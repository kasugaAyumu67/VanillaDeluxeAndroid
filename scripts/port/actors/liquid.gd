class_name PortLiquid
extends Node2D
## Agua (sprite 231) y lava (sprite 234). La superficie está en la Y del sprite y el líquido llena hacia
## abajo la vista (bloque 7) que lo contiene. La física del agua la lleva Mario (water_zones, desde el
## constructor del nivel); la lava mata a Mario al meter los pies.
## Dibujo, todo del ROM: superficie animada `suimen_texanim1` / `yogan_texanim1` (8 cuadros de
## 16×16, /enemy) y cuerpo `I_mizu_suichu` (/polygon_unit) en el agua; en la lava el cuerpo repite la
## última fila de su textura de superficie. Opacidad del agua: nybbles 6-7 (mod 32, sobre 31).
## Aproximado: el agua y la lava no suben ni bajan (velocidad, retardos y activadores sin hacer) y el
## cuadro de la animación cambia cada 8 fotogramas (sin medir).

var lava := false
var rect := Rect2()
var alpha := 1.0
static var _cache := {}


func setup(world: Node, s: Dictionary, is_lava: bool) -> void:
	lava = is_lava
	var p := Vector2(s.cell) * 16.0
	var views: Array = world.data.get("views", [])
	var size_px := Vector2(world.data.size_tiles) * 16.0
	rect = Rect2(0, p.y, size_px.x, maxf(size_px.y - p.y, 16.0))
	for v: Rect2 in views:
		if v.has_point(p):
			rect = Rect2(v.position.x, p.y, v.size.x, v.end.y - p.y)
			break
	var op := (PortActors.nybble(s.data, 6) * 16 + PortActors.nybble(s.data, 7)) % 32
	alpha = 1.0 if lava or op == 0 else op / 31.0
	z_index = 5  # delante del terreno y de Mario, como el agua del original


static func _frames(path: String, prefix: String) -> Array:
	var key := path
	if not _cache.has(key):
		var out := []
		if RomStore.is_ready():
			var t: Dictionary = NitroModel.new().parse_btx(NdsRom.lz77(RomStore.get_file(path)))
			for i in 8:
				var k := "%s.%d" % [prefix, i]
				if t.has(k):
					out.append(ImageTexture.create_from_image(t[k]))
			_cache[key] = out
		else:
			return out
	return _cache[key]


static func _body_tex(lava_body: bool) -> Texture2D:
	var key := "body_lava" if lava_body else "body_water"
	if not _cache.has(key) and RomStore.is_ready():
		if lava_body:
			var fr := _frames("/enemy/yogan_texanim1.nsbtx", "m2i_yogan1")
			if fr.is_empty():
				return null
			var img: Image = (fr[0] as Texture2D).get_image()
			var row := img.get_region(Rect2i(0, img.get_height() - 1, img.get_width(), 1))
			_cache[key] = ImageTexture.create_from_image(row)
		else:
			var t: Dictionary = NitroModel.new().parse_btx(NdsRom.lz77(RomStore.get_file("/polygon_unit/I_mizu.nsbtx")))
			_cache[key] = ImageTexture.create_from_image(t["I_mizu_suichu"]) if t.has("I_mizu_suichu") else null
	return _cache.get(key)


func _physics_process(_d: float) -> void:
	queue_redraw()
	if not lava:
		return
	var w := get_parent()
	var m = w.get("mario")
	if m == null or m.state == PortMario.State.DEAD:
		return
	if rect.has_point(m.global_position - Vector2(0, 4)):
		m.kill()


func _draw() -> void:
	var fr := _frames("/enemy/yogan_texanim1.nsbtx", "m2i_yogan1") if lava else _frames("/enemy/suimen_texanim1.nsbtx", "m2i_suimen1")
	if fr.is_empty():
		return  # sin ROM no se dibuja nada inventado
	var mod := Color(1, 1, 1, alpha)
	var cam := get_viewport().get_camera_2d()
	var x0 := rect.position.x
	var x1 := rect.end.x
	if cam:
		var c := cam.get_screen_center_position()
		x0 = maxf(x0, floorf((c.x - 260.0 - rect.position.x) / 16.0) * 16.0 + rect.position.x)
		x1 = minf(x1, c.x + 260.0)
	var t: Texture2D = fr[(Engine.get_physics_frames() / 8) % fr.size()]
	var x := x0
	while x < x1:
		draw_texture(t, Vector2(x, rect.position.y) - position, mod)
		x += 16.0
	var body := _body_tex(lava)
	if body and rect.size.y > 16.0:
		var r := Rect2(Vector2(x0, rect.position.y + 16.0) - position, Vector2(x1 - x0, rect.size.y - 16.0))
		draw_texture_rect(body, r, true, mod)
