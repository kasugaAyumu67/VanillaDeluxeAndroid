class_name TouchControls
extends CanvasLayer
## Controles táctiles en pantalla, con las imágenes de la referencia (assets/touch/).
## Solo los crea mobile_shell.gd, en Android e iOS. Cada botón mantiene pulsada su acción de InputMap,
## así que el juego los lee igual que a un mando.
## «Diseño» (arriba al centro) abre el editor: arrastrar para mover, tocar un botón para elegirlo,
## deslizadores para tamaño y opacidad. Se guarda en user://touch_layout.json.
## Posiciones: fracción de la pantalla (x sobre el ancho, y sobre la altura). Tamaños: fracción de la altura.

const SAVE_PATH := "user://touch_layout.json"
const SIZE := {"dpad": 0.30, "run": 0.15, "jump": 0.15, "pause": 0.09}
const DEFAULTS := {
	"dpad": {"pos": [0.05, 0.60], "size": 1.0, "opacity": 0.6},
	"run": {"pos": [0.81, 0.60], "size": 1.0, "opacity": 0.6},
	"jump": {"pos": [0.87, 0.74], "size": 1.0, "opacity": 0.6},
	"pause": {"pos": [0.93, 0.04], "size": 1.0, "opacity": 0.6},
}
const TEXTURES := {
	"dpad": preload("res://assets/touch/cruceta.png"),
	"run": preload("res://assets/touch/boton_y.png"),
	"jump": preload("res://assets/touch/boton_a.png"),
	"pause": preload("res://assets/touch/pausa.png"),
}
const NAMES := {"dpad": "Cruceta", "run": "Y (correr)", "jump": "A (saltar)", "pause": "Pausa"}
const ACTIONS := {"run": "run", "jump": "jump", "pause": "pause"}

var editing := false
var _root: Control
var _pads := {}
var _layout := {}
var _selected: Pad = null
var _toggle: Button
var _panel: PanelContainer
var _title: Label
var _size_slider: HSlider
var _opacity_slider: HSlider


## Un botón o la cruceta. Pulsar la pantalla mantiene su acción; en el editor se arrastra.
class Pad extends Control:
	var id := ""
	var action := ""
	var texture: Texture2D
	var opacity := 0.6
	var selected := false
	var editor: TouchControls
	var _touch := -1
	var _held := {}

	func setup(p_id: String, p_action: String, p_texture: Texture2D, p_editor: TouchControls) -> void:
		id = p_id
		action = p_action
		texture = p_texture
		editor = p_editor
		mouse_filter = Control.MOUSE_FILTER_STOP

	func _draw() -> void:
		draw_texture_rect(texture, Rect2(Vector2.ZERO, size), false, Color(1, 1, 1, opacity))
		if id == "dpad":
			var t := size.x / 3.0
			var lit := Color(1, 1, 1, 0.35)
			if _held.has("move_up"):
				draw_rect(Rect2(t, 0, t, t), lit)
			if _held.has("move_down"):
				draw_rect(Rect2(t, 2.0 * t, t, t), lit)
			if _held.has("move_left"):
				draw_rect(Rect2(0, t, t, t), lit)
			if _held.has("move_right"):
				draw_rect(Rect2(2.0 * t, t, t, t), lit)
		elif not _held.is_empty():
			draw_circle(size * 0.5, size.x * 0.5, Color(1, 1, 1, 0.3))
		if selected:
			draw_rect(Rect2(Vector2.ZERO, size), Color(1.0, 0.9, 0.2, 0.9), false, 3.0)

	func _gui_input(event: InputEvent) -> void:
		if editor.editing:
			_edit_input(event)
		else:
			_play_input(event)

	func _play_input(event: InputEvent) -> void:
		if event is InputEventScreenTouch:
			if event.pressed and _touch == -1:
				_touch = event.index
				_aim(event.position)
				accept_event()
			elif not event.pressed and event.index == _touch:
				_touch = -1
				hold({})
				accept_event()
		elif event is InputEventScreenDrag and event.index == _touch:
			_aim(event.position)
			accept_event()

	func _edit_input(event: InputEvent) -> void:
		if event is InputEventScreenTouch:
			if event.pressed and _touch == -1:
				_touch = event.index
				editor.select(self)
				accept_event()
			elif not event.pressed and event.index == _touch:
				_touch = -1
				editor.store(self)
				accept_event()
		elif event is InputEventScreenDrag and event.index == _touch:
			position = (position + event.relative).clamp(Vector2.ZERO, get_parent_area_size() - size)
			accept_event()

	## Cruceta: según dónde esté el dedo, izquierda/derecha y arriba/abajo (zona muerta de 0,3).
	func _aim(at: Vector2) -> void:
		if id != "dpad":
			hold({action: true})
			return
		var v := (at - size * 0.5) / (size * 0.5)
		var want := {}
		if v.x < -0.3:
			want["move_left"] = true
		elif v.x > 0.3:
			want["move_right"] = true
		if v.y < -0.3:
			want["move_up"] = true
		elif v.y > 0.3:
			want["move_down"] = true
		hold(want)

	func hold(want: Dictionary) -> void:
		for a in _held.keys():
			if not want.has(a) and InputMap.has_action(a):
				Input.action_release(a)
		for a in want.keys():
			if not _held.has(a) and InputMap.has_action(a):
				Input.action_press(a)
		_held = want
		queue_redraw()


func _ready() -> void:
	layer = 100
	_root = Control.new()
	_root.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(_root)
	_load()
	for id in DEFAULTS.keys():
		var p := Pad.new()
		p.setup(id, ACTIONS.get(id, ""), TEXTURES[id], self)
		_root.add_child(p)
		_pads[id] = p
	_build_editor()
	get_viewport().size_changed.connect(_place)
	_place()


func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT or what == NOTIFICATION_APPLICATION_PAUSED:
		release_all()


func release_all() -> void:
	for id in _pads:
		_pads[id].hold({})


func toggle_edit() -> void:
	editing = not editing
	release_all()
	_panel.visible = editing
	_toggle.text = "Listo" if editing else "Diseño"
	select(null)
	if not editing:
		_save()


func select(p: Pad) -> void:
	if _selected:
		_selected.selected = false
		_selected.queue_redraw()
	_selected = p
	if p:
		p.selected = true
		p.queue_redraw()
		var cfg: Dictionary = _layout[p.id]
		_title.text = NAMES[p.id]
		_size_slider.set_value_no_signal(float(cfg.size))
		_opacity_slider.set_value_no_signal(float(cfg.opacity))
	else:
		_title.text = "Toca un botón para elegirlo"


## Guarda la posición de un botón arrastrado, como fracción de la pantalla.
func store(p: Pad) -> void:
	var vs := get_viewport().get_visible_rect().size
	var cfg: Dictionary = _layout[p.id]
	cfg.pos = [snappedf(p.position.x / vs.x, 0.001), snappedf(p.position.y / vs.y, 0.001)]
	_save()


func _place() -> void:
	var vs := get_viewport().get_visible_rect().size
	for id in _pads:
		var p: Pad = _pads[id]
		var cfg: Dictionary = _layout[id]
		var s := vs.y * SIZE[id] * clampf(float(cfg.size), 0.5, 2.0)
		p.size = Vector2(s, s)
		p.opacity = clampf(float(cfg.opacity), 0.1, 1.0)
		var at := Vector2(float(cfg.pos[0]), float(cfg.pos[1])) * vs
		p.position = at.clamp(Vector2.ZERO, vs - p.size)
		p.queue_redraw()
	if _panel:
		_panel.position = Vector2((vs.x - _panel.size.x) * 0.5, vs.y - _panel.size.y - 8.0)


func _build_editor() -> void:
	_toggle = Button.new()
	_toggle.text = "Diseño"
	_toggle.set_anchors_and_offsets_preset(Control.PRESET_CENTER_TOP)
	_toggle.grow_horizontal = Control.GROW_DIRECTION_BOTH
	_toggle.offset_top = 6.0
	_toggle.modulate = Color(1, 1, 1, 0.85)
	_toggle.pressed.connect(toggle_edit)
	_root.add_child(_toggle)

	_panel = PanelContainer.new()
	_panel.visible = false
	_root.add_child(_panel)
	var box := VBoxContainer.new()
	_panel.add_child(box)
	_title = Label.new()
	box.add_child(_title)

	_size_slider = HSlider.new()
	_size_slider.min_value = 0.5
	_size_slider.max_value = 2.0
	_size_slider.step = 0.05
	_size_slider.custom_minimum_size = Vector2(320, 0)
	_size_slider.value_changed.connect(_on_size)
	box.add_child(_row("Tamaño", _size_slider))

	_opacity_slider = HSlider.new()
	_opacity_slider.min_value = 0.1
	_opacity_slider.max_value = 1.0
	_opacity_slider.step = 0.05
	_opacity_slider.custom_minimum_size = Vector2(320, 0)
	_opacity_slider.value_changed.connect(_on_opacity)
	box.add_child(_row("Opacidad", _opacity_slider))

	var reset := Button.new()
	reset.text = "Restablecer"
	reset.pressed.connect(_reset)
	box.add_child(reset)


func _row(label: String, control: Control) -> HBoxContainer:
	var row := HBoxContainer.new()
	var l := Label.new()
	l.text = label
	l.custom_minimum_size = Vector2(110, 0)
	row.add_child(l)
	control.size_flags_horizontal = Control.SIZE_EXPAND_FILL
	row.add_child(control)
	return row


func _on_size(v: float) -> void:
	if _selected:
		_layout[_selected.id].size = v
		_place()
		_save()


func _on_opacity(v: float) -> void:
	if _selected:
		_layout[_selected.id].opacity = v
		_place()
		_save()


func _reset() -> void:
	_layout = DEFAULTS.duplicate(true)
	_place()
	_save()
	select(_selected)


func _load() -> void:
	_layout = DEFAULTS.duplicate(true)
	if not FileAccess.file_exists(SAVE_PATH):
		return
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(SAVE_PATH))
	if parsed is Dictionary:
		for id in parsed:
			if _layout.has(id) and parsed[id] is Dictionary:
				_layout[id].merge(parsed[id], true)


func _save() -> void:
	var f := FileAccess.open(SAVE_PATH, FileAccess.WRITE)
	if f:
		f.store_string(JSON.stringify(_layout, "\t"))
