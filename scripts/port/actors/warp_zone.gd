class_name PortWarpZone
extends Node2D
## Salida especial (sprite 155, "Special exit controller (warp entrance)"): zona invisible que lleva a
## una entrada de otra zona (o de la misma) al meterse Mario en ella. Nybbles (Sprite DB): 6 zona de
## destino (0 = esta), 7 modo, 9 largo y 10 alto (casillas), 11 entrada de destino.
## Ejemplos: en el 1-1 la planta trepadora sube a A01_2 (modo 1, "trepando"); al caer por el fondo
## de las zonas de bonus se vuelve a la zona principal.
## Aproximado: sin los activadores (nybbles 0-3), sin la transición ondulada (modo 8) y sin la
## animación de llegada trepando: la transición es la de las tuberías y Mario aparece en la entrada.

var rect := Rect2()
var dest_area := 0
var dest_id := 0
var _fired := false


func setup(s: Dictionary) -> void:
	var p := Vector2(s.cell) * 16.0
	var w := maxi(PortActors.nybble(s.data, 9), 1)
	var h := maxi(PortActors.nybble(s.data, 10), 1)
	rect = Rect2(p, Vector2(w, h) * 16.0)
	dest_area = PortActors.nybble(s.data, 6)
	dest_id = PortActors.nybble(s.data, 11)


func _physics_process(_d: float) -> void:
	if _fired:
		return
	var world := get_parent()
	var m = world.get("mario")
	if m == null or m.state == PortMario.State.DEAD:
		return
	if rect.has_point(m.global_position + Vector2(0, -4)):
		_fired = true
		world.warp_to(dest_area, dest_id)
