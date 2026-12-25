class_name PortGameOver
extends Control
## Letrero de Game Over (letra del Wii; sin ella, una etiqueta) sobre fondo negro que aparece poco a poco.

const K := preload("res://scripts/port/menu/menu_kit.gd")
const P := preload("res://scripts/port/menu/menu_paint.gd")
var _t := 0.0
var _view: TextureRect


func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	var k: float = PortCamera.GAME_SIZE.x / K.W
	var img := P.img(K.W, K.H, Color.BLACK)
	if K.wii():
		var t := K.text("GAME OVER", 1.4)
		P.comp(img, K.shadow(t, 6, 140), (K.W - t.get_width()) / 2, (K.H - t.get_height()) / 2)
	_view = TextureRect.new()
	_view.texture = ImageTexture.create_from_image(img)
	_view.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR_WITH_MIPMAPS
	_view.scale = Vector2(k, k)
	_view.position = Vector2(0, (PortCamera.GAME_SIZE.y - K.H * k) / 2.0)
	_view.modulate.a = 0.0
	add_child(_view)
	if not K.wii():
		var l := Label.new()
		l.text = "GAME OVER"
		l.position = PortCamera.GAME_SIZE / 2.0 - Vector2(40, 8)
		add_child(l)


func _process(delta: float) -> void:
	_t += delta
	_view.modulate.a = clampf(_t / 0.8, 0.0, 1.0)
