class_name PortPauseMenu
extends Control
## Pausa en el nivel (Esc / Start): Continue o Exit (vuelve al menú guardando vidas y monedas).
## Hecha con las piezas del menú (barras y letra del Wii) a 1280×720 y escalada al juego.

const K := preload("res://scripts/port/menu/menu_kit.gd")
const P := preload("res://scripts/port/menu/menu_paint.gd")
const ITEMS := [["Continue", Color8(70, 180, 40)], ["Exit", Color8(200, 60, 50)]]

var sel := 0
var _view: TextureRect
var _t := 0.0


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	visible = false
	_view = TextureRect.new()
	_view.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	_view.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(_view)


func _process(delta: float) -> void:
	_t += delta
	if Input.is_action_just_pressed("pause"):
		if get_tree().paused and visible:
			_close()
		elif not get_tree().paused:
			_open()
		return
	if not visible:
		return
	if Input.is_action_just_pressed("move_up") or Input.is_action_just_pressed("move_down"):
		sel = 1 - sel
		_build()
	elif Input.is_action_just_pressed("jump"):
		if sel == 0:
			_close()
		else:
			_exit()
	elif Input.is_action_just_pressed("run"):
		_close()
	if _view:
		_view.modulate = Color(1, 1, 1, 1)


func _open() -> void:
	if not K.wii():
		get_tree().paused = true   # sin los archivos del Wii: pausa sencilla
		return
	sel = 0
	_build()
	visible = true
	get_tree().paused = true


func _close() -> void:
	visible = false
	get_tree().paused = false


func _exit() -> void:
	var W := preload("res://scripts/port/world_1_1.gd")
	var game = get_node_or_null("/root/PortGame")
	if game:
		game.store_progress(W.lives, W.coins, W.score)
	get_tree().paused = false
	get_tree().change_scene_to_file("res://scenes/port/main_menu.tscn")


func _build() -> void:
	const PW := 560
	const PH := 330
	var img := P.img(K.W, K.H, Color(0, 0, 0, 0.45))
	var panel := K.bar(PW, PH, K.DARK, 235)
	var title := K.text("Paused", 0.9)
	P.comp(panel, K.shadow(title, 5, 120), (PW - title.get_width()) / 2, 26)
	for i in ITEMS.size():
		var w := 400
		var h := 70
		var b := K.gloss(K.bar(w, h, ITEMS[i][1], 240))
		var t := K.textc(ITEMS[i][0], 0.58, K.GOLD if i == sel else K.WHITE2)
		P.comp(b, t, (w - t.get_width()) / 2, (h - t.get_height()) / 2)
		var o := P.img(w + 16, h + 16)
		if i == sel:
			P.comp(o, K.bar(w + 16, h + 16, Color8(255, 214, 20)), 0, 0)
		P.comp(o, b, 8, 8)
		P.comp(panel, o, (PW - o.get_width()) / 2, 120 + i * 96)
	P.comp(img, K.shadow(panel, 8, 100), (K.W - PW) / 2, (K.H - PH) / 2)
	_view.texture = ImageTexture.create_from_image(img)
	# el diseño es de 1280 de ancho: se escala al ancho del juego
	var gw: float = PortCamera.GAME_SIZE.x
	var k := gw / K.W
	_view.scale = Vector2(k, k)
	_view.position = Vector2(0, (PortCamera.GAME_SIZE.y - K.H * k) / 2.0)
