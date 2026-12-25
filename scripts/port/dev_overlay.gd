class_name PortDevOverlay
extends CanvasLayer
## Modo desarrollador (F3). Con F3 apagado no dibuja ni procesa nada.
## F1: selector de niveles · F2: reiniciar zona · F3: este panel · F4: colisiones (recarga la zona)

static var enabled := false

var world: Node
var _label := Label.new()
var _markers := Node2D.new()


static func is_implemented(type: int) -> bool:
	return PortActors.is_implemented(type)


func _ready() -> void:
	layer = 50
	_label.position = Vector2(4, 22)
	_label.add_theme_font_size_override("font_size", 8)
	_label.add_theme_color_override("font_outline_color", Color.BLACK)
	_label.add_theme_constant_override("outline_size", 3)
	add_child(_label)
	world.add_child(_markers)
	_markers.z_index = 100
	for s in world.data.sprites:
		if is_implemented(s.type):
			continue
		var l := Label.new()
		l.text = str(s.type)
		l.add_theme_font_size_override("font_size", 8)
		l.add_theme_color_override("font_color", Color(1, 0.3, 0.3))
		l.add_theme_color_override("font_outline_color", Color.BLACK)
		l.add_theme_constant_override("outline_size", 3)
		l.position = Vector2(s.cell) * 16.0
		_markers.add_child(l)
	_apply()


func _apply() -> void:
	visible = enabled
	_markers.visible = enabled
	set_process(enabled)


func _process(_d: float) -> void:
	var m = world.mario
	var missing := {}
	for s in world.data.sprites:
		if not is_implemented(s.type):
			missing[s.type] = missing.get(s.type, 0) + 1
	_label.text = "%s_%d  FPS %d  frame %.2f ms  física %.2f ms\nnodos %d  memoria %.1f MB  objetos %d\nMario %.2f, %.2f\nactores sin hacer: %s\nF1 niveles · F2 reiniciar · F4 colisiones" % [
		world.level, world.area, Engine.get_frames_per_second(),
		Performance.get_monitor(Performance.TIME_PROCESS) * 1000.0,
		Performance.get_monitor(Performance.TIME_PHYSICS_PROCESS) * 1000.0,
		Performance.get_monitor(Performance.OBJECT_NODE_COUNT),
		Performance.get_monitor(Performance.MEMORY_STATIC) / 1048576.0,
		Performance.get_monitor(Performance.OBJECT_COUNT),
		m.global_position.x if m else 0.0, m.global_position.y if m else 0.0,
		", ".join(missing.keys().map(func(k): return "%d×%d" % [k, missing[k]])) if not missing.is_empty() else "ninguno"]


func _unhandled_key_input(event: InputEvent) -> void:
	if not (event is InputEventKey and event.pressed and not event.echo):
		return
	match event.keycode:
		KEY_F3:
			enabled = not enabled
			_apply()
		KEY_F1:
			get_tree().change_scene_to_file("res://scenes/port/level_select.tscn")
		KEY_F2:
			get_tree().reload_current_scene()
		KEY_F4:
			get_tree().debug_collisions_hint = not get_tree().debug_collisions_hint
			get_tree().reload_current_scene()
