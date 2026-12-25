class_name PortVine
extends Node2D
## Planta trepadora (sprite 315). Mario la agarra pulsando arriba y sube/baja por ella (Animator del
## MMIM: `climbing` / `climb-moving`). Longitud en px. Dibujo: textura original `tutaA_04` de
## `/enemy/W_tuta.nsbtx` (ROM), repetida a lo alto.

@export var length := 160.0
const HALF_W := 6.0
var _t := 0.0


func _ready() -> void:
	add_to_group("vines")
	z_index = -1
	texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST


## Zona agarrable en coordenadas globales (la base de la planta es `position`, crece hacia arriba).
func grab_rect() -> Rect2:
	return Rect2(global_position.x - HALF_W, global_position.y - length, HALF_W * 2.0, length)


static var _tex: Texture2D


static func _rom_tex() -> Texture2D:
	if _tex == null and RomStore.is_ready():
		var raw := RomStore.get_file("/enemy/W_tuta.nsbtx")
		var data := NdsRom.lz77(raw) if raw.size() > 0 and (raw[0] == 0x10 or raw.slice(0, 4).get_string_from_ascii() == "LZ77") else raw
		var t: Dictionary = NitroModel.new().parse_btx(data)
		if t.has("tutaA_04"):
			_tex = ImageTexture.create_from_image(t["tutaA_04"])
	return _tex


func _draw() -> void:
	var t := _rom_tex()
	if t == null:
		return  # sin ROM no se dibuja nada inventado
	var w := t.get_width()
	var h := t.get_height()
	var y := -length
	while y < 0.0:
		var seg := minf(h, -y)
		draw_texture_rect_region(t, Rect2(-w * 0.5, y, w, seg), Rect2(0, 0, w, seg))
		y += h
