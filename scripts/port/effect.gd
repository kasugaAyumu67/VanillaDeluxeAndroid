class_name PortEffect
extends Sprite2D
## Efectos con los gráficos originales: humo `obj/I_kemuri_l_ncg.bin` (4 fotogramas de 32×32,
## paleta de objetos 1) y destello `obj/I_obj_kira_ncg.bin` (8×8, paleta 3), 8 bpp.

const KEMURI := "/obj/I_kemuri_l_ncg.bin"
const KIRA := "/obj/I_obj_kira_ncg.bin"
const NCL := "/obj/I_enemy_ncl.bin"
const STEP := 4  # fotogramas de juego por imagen
var _frames := []
var _t := 0


static func smoke(parent: Node, at: Vector2) -> void:
	var e := PortEffect.new()
	for f in 4:
		e._frames.append(RomStore.get_obj_sprite(KEMURI, f * 16, 4, 4, NCL, 1))
	e.position = at
	parent.add_child(e)


static func sparkle(parent: Node, at: Vector2) -> void:
	for k in 4:
		var e := PortEffect.new()
		for f in 6:
			e._frames.append(RomStore.get_obj_sprite(KIRA, f, 1, 1, NCL, 3))
		e.position = at + Vector2([-8, 8, -6, 6][k], [-6, -4, 6, 8][k])
		e._t = -k * 2
		parent.add_child(e)


func _ready() -> void:
	z_index = 5
	if not _frames.is_empty():
		texture = _frames[0]
	visible = _t >= 0


func _physics_process(_d: float) -> void:
	_t += 1
	visible = _t >= 0
	var i := _t / STEP
	if i >= _frames.size():
		queue_free()
	elif _t >= 0:
		texture = _frames[i]
