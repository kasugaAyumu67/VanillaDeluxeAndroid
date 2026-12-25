class_name PortBounceBubble
extends Node2D
## Burbuja rebotadora bajo el agua (sprite 268): Mario rebota al tocarla. Modelo original
## /enemy/W_awa.nsbmd (ROM) mostrado con PortNitroSprite a escala 1:1.
## Nybbles 10-11: desplazamiento horizontal (0 nada; múltiplos de 16 a la derecha, +1 a la
## izquierda, 2 px por paso).
## Aproximado (sin medir): radio de choque 14 px, rebote a 3 px/f alejándose del centro y leve
## latido del dibujo al rebotar. Sin sonido (no se ha identificado el suyo en el ROM).

const RADIUS := 14.0
var _view: PortNitroSprite
var _squash := 0.0
var _cool := 0


func setup(s: Dictionary) -> void:
	var sh := PortActors.nybble(s.data, 10) * 16 + PortActors.nybble(s.data, 11)
	var dx := 0.0
	if sh != 0:
		dx = (sh >> 4) * 2.0 * (-1.0 if sh & 1 else 1.0)
	position = Vector2(s.cell) * 16.0 + Vector2(8 + dx, 8)


func _ready() -> void:
	var m := RomStore.get_model("/enemy/W_awa.nsbmd") if RomStore.is_ready() else null
	if m:
		_view = PortNitroSprite.new()
		_view.setup(m, null)
		_view.yaw = 0.0
		_view.modulate.a = 0.75  # el original es translúcido; opacidad sin medir
		add_child(_view)
		_view.position = Vector2(0, RADIUS + 2.0)


func _physics_process(_d: float) -> void:
	_cool = maxi(_cool - 1, 0)
	_squash = maxf(_squash - 0.05, 0.0)
	if _view:
		_view.scale = Vector2(1.0 + _squash * 0.2, 1.0 - _squash * 0.2)
	var m = get_parent().get("mario")
	if m == null or m.state == PortMario.State.DEAD or _cool > 0:
		return
	var c: Vector2 = m.global_position + Vector2(0, -m.height() * 0.5)
	var d: Vector2 = c - global_position
	if d.length() < RADIUS + m.height() * 0.5:
		var n := d.normalized() if d.length() > 0.01 else Vector2.UP
		m.velocity = n * 3.0 * PortMario.F
		_squash = 1.0
		_cool = 10
