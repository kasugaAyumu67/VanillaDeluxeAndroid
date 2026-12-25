class_name PortRedRing
extends Node2D
## Anillo rojo (sprite 34) y sus monedas rojas (sprite 106), unidos por el byte 0 de los datos.
## Medido en el original (A01_2, tools/emu):
## - El anillo es el modelo 3D `enemy/obj_e3_ring.nsbmd`; su actor está en (x·16+8, y·16+16) y el
##   centro del aro 24 px más arriba.
## - Al cruzarlo: +1000 puntos (sin cartel) y aparecen las monedas rojas del grupo.
## - Moneda roja: sprite 2D 16×16 de `obj/A_block_ncg.bin` (teselas 84, 88, 92, 96; 8 fotogramas
##   cada una), paleta 1 de `BG_ncl/d_2d_A_J_jyotyu_ncl.bin`, en la casilla del sprite.
##   Al cogerla suma 1 al contador de monedas y no da puntos.
## Pendiente de medir: sonido del anillo, premio al juntar las 8, caja exacta del anillo.

const RING_HALF := Vector2(8, 24)
## El modelo trae 4 variantes (w_ring.1..4, elegidas por su .nsbtp); el anillo rojo usa la 2.
const RING_LOOK := {"w_ring.1": "w_ring.2"}

var group := 0
var coins: Array = []
var _used := false
var _fade := 0
var _view: PortNitroSprite


func _ready() -> void:
	var m := RomStore.get_model("/enemy/obj_e3_ring.nsbmd", 0, RING_LOOK)
	if m:
		_view = PortNitroSprite.new()
		_view.setup(m, null, 38.0)  # medido: el aro mide ≈38 px de alto
		_view.yaw = 0.75  # aproximado de la captura: el aro se ve de lado (≈29×38 px)
		_view.position = Vector2(0, -5)  # apoyado por abajo: centro 24 px sobre el actor
		add_child(_view)


func _physics_process(_delta: float) -> void:
	if _used:
		_fade += 1
		modulate.a = maxf(0.0, 1.0 - _fade / 30.0)
		if _fade >= 30:
			queue_free()
		return
	var w := get_parent()
	var m = w.get("mario") if w else null
	if m == null or not is_instance_valid(m) or m.state == PortMario.State.DEAD:
		return
	var h: float = m.height()
	var mr := Rect2(m.global_position.x - 5.0, m.global_position.y - h, 10.0, h)
	var c := global_position + Vector2(0, -24)
	if mr.intersects(Rect2(c - RING_HALF, RING_HALF * 2.0)):
		_used = true
		if w.has_method("add_score"):
			w.add_score(1000)
		for k in coins:
			if is_instance_valid(k):
				k.appear()


class RedCoin extends Node2D:
	var ring: PortRedRing
	var _spr := Sprite2D.new()
	var _frames := []
	var _on := false

	func _ready() -> void:
		visible = false
		_spr.centered = false
		add_child(_spr)
		for t in [84, 88, 92, 96]:
			_frames.append(RomStore.get_obj_sprite("/obj/A_block_ncg.bin", t, 2, 2, "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin", 1))
		_spr.texture = _frames[0]

	func appear() -> void:
		_on = true
		visible = true

	func _physics_process(_delta: float) -> void:
		if not _on:
			return
		_spr.texture = _frames[(Engine.get_physics_frames() / 8) % 4]
		var w := get_parent()
		var m = w.get("mario") if w else null
		if m == null or not is_instance_valid(m) or m.state == PortMario.State.DEAD:
			return
		var h: float = m.height()
		var mr := Rect2(m.global_position.x - 5.0, m.global_position.y - h, 10.0, h)
		if mr.intersects(Rect2(global_position + Vector2(2, 1), Vector2(12, 14))):
			PortSound.se("SE_OBJ_GET_RED_COIN")
			if "coins" in w:
				w.coins += 1
				if w.coins >= 100:
					w.coins -= 100
					w.lives += 1
			queue_free()
