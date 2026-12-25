class_name PortRouletteBlock
extends PortBlock
## Sprite 228 «Roulette Block»: bloque que va mostrando objetos (champiñón, flor de fuego, estrella
## y el extra de N11: 0 caparazón azul, 1 minichampiñón); al golpearlo suelta el que se ve.
## Iconos: `obj/I_item_ncg.bin` del ROM (y los gráficos del caparazón/minichampiñón que ya usa
## PortItem). Cadencia del cambio aproximada (8 fotogramas, no medida).

const STEP := 8

var data := PackedByteArray()
var _items := ["mushroom", "flower", "star"]
var _icons := []
var _icon := Sprite2D.new()
var _i := 0
var _t := 0


func _ready() -> void:
	super._ready()
	if data.size() == 6:
		_items.append("mini" if PortPlatUtil.nyb(data, 11) == 1 else "shell")
	var ncl := "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin"
	for k in _items:
		match k:
			"mushroom": _icons.append(RomStore.get_obj_sprite("/obj/I_item_ncg.bin", 0, 4, 4, ncl, 0))
			"flower": _icons.append(RomStore.get_obj_sprite("/obj/I_item_ncg.bin", 20, 2, 2, ncl, 1))
			"star": _icons.append(RomStore.get_obj_sprite("/obj/I_item_ncg.bin", 16, 2, 2, ncl, 1))
			"mini": _icons.append(PortModAssets.tex("mini_mushroom.png"))
			"shell": _icons.append(PortModAssets.tex("blue_shell_item.png"))
	_sprite.visible = false
	_icon.position = Vector2(8, 8)
	_icon.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	add_child(_icon)
	_show()


func _show() -> void:
	_icon.texture = _icons[_i] if _i < _icons.size() else null


func _physics_process(_delta: float) -> void:
	if used:
		return
	_t += 1
	if _t % STEP == 0:
		_i = (_i + 1) % _items.size()
		_show()


func _give(_player) -> void:
	used = true
	_icon.visible = false
	_sprite.visible = true
	_sprite.texture = textures.used
	spawn_item.emit(_items[_i], global_position + Vector2(8, 0))
