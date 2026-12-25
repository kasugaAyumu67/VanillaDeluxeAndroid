extends Control
## Selector de mundos, niveles y zonas: lista todos los cursos del ROM y los carga con el mismo
## motor. Muestra el estado del inventario (generated/inventory.json) si existe.

var _list := ItemList.new()
var _info := Label.new()
var _names := PackedStringArray()
var _inv := {}


func _ready() -> void:
	if not RomStore.is_ready():
		get_tree().change_scene_to_file.call_deferred("res://scenes/port/rom_loader.tscn")
		return
	var txt := FileAccess.get_file_as_string("res://generated/inventory.json")
	var d = JSON.parse_string(txt) if txt != "" else null
	_inv = d.areas if d is Dictionary and d.has("areas") else {}
	set_anchors_preset(Control.PRESET_FULL_RECT)
	var bg := ColorRect.new()
	bg.color = Color(0.08, 0.08, 0.12)
	bg.set_anchors_preset(Control.PRESET_FULL_RECT)
	add_child(bg)
	var title := Label.new()
	title.text = "Selector de niveles  ·  Intro: cargar  ·  Esc: volver"
	title.position = Vector2(8, 4)
	title.add_theme_font_size_override("font_size", 10)
	add_child(title)
	_list.position = Vector2(8, 22)
	_list.size = Vector2(170, 370)
	_list.add_theme_font_size_override("font_size", 9)
	add_child(_list)
	_info.position = Vector2(186, 22)
	_info.size = Vector2(190, 370)
	_info.autowrap_mode = TextServer.AUTOWRAP_WORD
	_info.add_theme_font_size_override("font_size", 9)
	add_child(_info)
	_names = RomStore.course_names()
	for n in _names:
		var st: String = _inv.get(n, {}).get("state", "?")
		_list.add_item("%s  %s  [%s]" % [_pretty(n), n, st])
	_list.item_selected.connect(_show)
	_list.item_activated.connect(_load)
	var cur := "%s_%d" % [WorldScript.level, WorldScript.area]
	var i := _names.find(cur)
	_list.select(maxi(i, 0))
	_list.ensure_current_is_visible()
	_show(maxi(i, 0))
	_list.grab_focus()


const WorldScript := preload("res://scripts/port/world_1_1.gd")


static func _pretty(n: String) -> String:
	# A01 = mundo 1, nivel 1 (las letras A–H son los mundos 1–8; las demás, extras)
	var w := n.unicode_at(0) - 65 + 1
	var l := int(n.substr(1, 2))
	return ("%d-%d" % [w, l]) if w >= 1 and w <= 8 else n.substr(0, 3)


func _show(i: int) -> void:
	var n := _names[i]
	var a: Dictionary = _inv.get(n, {})
	var cfg := NsmbLevelBuilder.config_for(n)
	_info.text = "%s (%s)\nEstado: %s\nTileset: %s\nActores: %d\nSin implementar: %s\nAproximaciones: %s" % [
		n, _pretty(n), a.get("state", "sin inventario"),
		String(cfg.tilesets[1].unt).get_file() if cfg.has("tilesets") else "—",
		a.get("sprites", {}).values().reduce(func(x, y): return x + y, 0) if a.has("sprites") else 0,
		" ".join(a.get("missing", []).map(func(x): return str(int(x)))) if a.has("missing") else "?",
		", ".join(cfg.get("heuristics", [])) if not cfg.get("heuristics", []).is_empty() else "ninguna"]


func _load(i: int) -> void:
	var n := _names[i]
	WorldScript.level = n.substr(0, 3)
	WorldScript.area = int(n.substr(4))
	WorldScript.entry = -1
	WorldScript.checkpoint = Vector2.ZERO
	WorldScript.reload_reason = ""
	get_tree().change_scene_to_file("res://scenes/port/world_1_1.tscn")


func _unhandled_key_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and event.keycode == KEY_ESCAPE:
		get_tree().change_scene_to_file("res://scenes/port/world_1_1.tscn")
