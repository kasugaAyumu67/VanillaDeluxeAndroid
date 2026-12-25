extends Node
## Solo móvil (Android e iOS): el mundo se ve ancho sin estirarse, la pantalla queda en horizontal
## y aparecen los controles táctiles. En PC no hace nada.


func _ready() -> void:
	if not OS.has_feature("mobile"):
		return
	var root := get_tree().root
	root.content_scale_aspect = Window.CONTENT_SCALE_ASPECT_EXPAND
	root.content_scale_stretch = Window.CONTENT_SCALE_STRETCH_FRACTIONAL
	DisplayServer.screen_set_orientation(DisplayServer.SCREEN_LANDSCAPE)
	add_child(TouchControls.new())
