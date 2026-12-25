@tool
extends EditorPlugin
## Panel "VD" en el editor:
## - Probar una zona (nivel, área y posición de Mario) con la ROM elegida, sin tocar código.
## - Resumen del registro de sprites (cuántos jugables/pendientes) y lista de pendientes.
## Usa port_tests/plat_check.tscn, la misma escena que las pruebas automáticas.

const KEY := "vd_herramientas/"
var dock: VBoxContainer
var f_rom: LineEdit
var f_lv: LineEdit
var f_area: SpinBox
var f_x: LineEdit
var f_y: LineEdit
var info: RichTextLabel


func _enter_tree() -> void:
	dock = VBoxContainer.new()
	dock.name = "VD"
	f_rom = _field("ROM (.nds)", _cfg_get("rom", ""))
	var pick := Button.new()
	pick.text = "Elegir ROM…"
	pick.pressed.connect(_pick_rom)
	dock.add_child(pick)
	f_lv = _field("Nivel (A01, B03…)", _cfg_get("lv", "A01"))
	var h := HBoxContainer.new()
	var l := Label.new()
	l.text = "Área"
	h.add_child(l)
	f_area = SpinBox.new()
	f_area.min_value = 1
	f_area.max_value = 9
	f_area.value = int(_cfg_get("area", 1))
	h.add_child(f_area)
	dock.add_child(h)
	f_x = _field("X de Mario (px, vacío = inicio)", _cfg_get("x", ""))
	f_y = _field("Y de Mario (px)", _cfg_get("y", ""))
	var run := Button.new()
	run.text = "▶ Probar zona"
	run.pressed.connect(_run)
	dock.add_child(run)
	var reg := Button.new()
	reg.text = "Estado del registro de sprites"
	reg.pressed.connect(_registro)
	dock.add_child(reg)
	info = RichTextLabel.new()
	info.fit_content = true
	info.selection_enabled = true
	info.custom_minimum_size = Vector2(0, 260)
	dock.add_child(info)
	add_control_to_dock(DOCK_SLOT_RIGHT_UL, dock)


func _exit_tree() -> void:
	remove_control_from_docks(dock)
	dock.queue_free()


func _field(label: String, value: String) -> LineEdit:
	var l := Label.new()
	l.text = label
	dock.add_child(l)
	var e := LineEdit.new()
	e.text = value
	dock.add_child(e)
	return e


func _cfg_get(k: String, d):
	var es := EditorInterface.get_editor_settings()
	return es.get_setting(KEY + k) if es.has_setting(KEY + k) else d


func _cfg_set(k: String, v) -> void:
	EditorInterface.get_editor_settings().set_setting(KEY + k, v)


func _pick_rom() -> void:
	var fd := EditorFileDialog.new()
	fd.file_mode = EditorFileDialog.FILE_MODE_OPEN_FILE
	fd.access = EditorFileDialog.ACCESS_FILESYSTEM
	fd.add_filter("*.nds", "ROM de NDS")
	fd.file_selected.connect(func(p): f_rom.text = p; fd.queue_free())
	EditorInterface.get_base_control().add_child(fd)
	fd.popup_file_dialog()


func _run() -> void:
	_cfg_set("rom", f_rom.text)
	_cfg_set("lv", f_lv.text)
	_cfg_set("area", f_area.value)
	_cfg_set("x", f_x.text)
	_cfg_set("y", f_y.text)
	# El juego que lanza el editor hereda estas variables de entorno.
	OS.set_environment("FIXTURE", f_rom.text)
	OS.set_environment("LEVEL", f_lv.text.strip_edges().to_upper())
	OS.set_environment("AREA", str(int(f_area.value)))
	OS.set_environment("X", f_x.text.strip_edges())
	OS.set_environment("Y", f_y.text.strip_edges())
	OS.set_environment("FRAMES", "")
	EditorInterface.play_custom_scene("res://port_tests/plat_check.tscn")


func _registro() -> void:
	var d = JSON.parse_string(FileAccess.get_file_as_string("res://data/actor_registry.json"))
	if not d is Dictionary:
		info.text = "No se pudo leer data/actor_registry.json"
		return
	var cuenta := {}
	var pend := []
	for k in d:
		var e = d[k]
		if not e is Dictionary:
			continue
		var st: String = e.get("status", "?")
		cuenta[st] = cuenta.get(st, 0) + 1
		if st in ["pendiente", "importado"]:
			pend.append("%s %s (%s)" % [k, e.get("name", "?"), st])
	var t := "[b]Registro[/b]\n"
	for st in cuenta:
		t += "%s: %d\n" % [st, cuenta[st]]
	t += "\n[b]Pendientes[/b]\n" + "\n".join(pend)
	info.text = t
