extends Control
## Pantalla inicial: el jugador elige su propio ROM de New Super Mario Bros. (USA).

var info := Label.new()
var pick := Button.new()
var play := Button.new()
var forget := Button.new()


func _ready() -> void:
	# Con el ROM ya guardado se entra directo al juego: esta pantalla solo existe para pedirlo.
	if RomStore.is_ready():
		_play.call_deferred()
		return
	set_anchors_preset(Control.PRESET_FULL_RECT)
	var bg := ColorRect.new()
	bg.color = Color("#141a2e")
	bg.set_anchors_preset(Control.PRESET_FULL_RECT)
	add_child(bg)
	var box := VBoxContainer.new()
	box.set_anchors_preset(Control.PRESET_CENTER)
	box.custom_minimum_size = Vector2(340, 0)
	box.position = Vector2(-170, -95)
	box.add_theme_constant_override("separation", 6)
	add_child(box)
	var title := Label.new()
	title.text = "Vanilla Deluxe — port a Godot"
	title.add_theme_font_size_override("font_size", 16)
	title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	box.add_child(title)
	info.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	info.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	info.add_theme_font_size_override("font_size", 9)
	box.add_child(info)
	pick.text = "Elegir mi ROM (.nds)"
	play.text = "Jugar 1-1"
	forget.text = "Olvidar el ROM guardado"
	for b in [pick, play, forget]:
		b.add_theme_font_size_override("font_size", 10)
		b.custom_minimum_size = Vector2(0, 20)
		box.add_child(b)
	pick.pressed.connect(RomStore.open_picker)
	play.pressed.connect(_play)
	forget.pressed.connect(func():
		RomStore.forget_rom()
		_refresh(""))
	RomStore.rom_loaded.connect(func(): _refresh(RomStore.warning))
	RomStore.rom_failed.connect(func(m): _refresh(m))
	RomStore.status.connect(func(m): info.text = m)
	_refresh("")


func _refresh(extra: String) -> void:
	var ready := RomStore.is_ready()
	play.visible = ready
	forget.visible = ready
	if ready:
		info.text = "ROM listo. Los datos se guardan solo en este dispositivo."
		play.grab_focus()
	else:
		info.text = "Este juego no incluye recursos de Nintendo. Elige tu copia de New Super Mario Bros. (EE. UU., A2DE) o arrástrala a la ventana. Se procesa en tu equipo y no se sube a ningún sitio."
		pick.grab_focus()
	if extra != "":
		info.text += "\n\n" + extra


func _play() -> void:
	# Menú principal (estilo Wii, necesita los archivos del Wii); NOMENU=1 entra directo al juego.
	if OS.get_environment("NOMENU") != "" or not PortWiiAssets.available():
		get_tree().change_scene_to_file("res://scenes/port/world_1_1.tscn")
	else:
		get_tree().change_scene_to_file("res://scenes/port/main_menu.tscn")


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("jump") and RomStore.is_ready():
		_play()
