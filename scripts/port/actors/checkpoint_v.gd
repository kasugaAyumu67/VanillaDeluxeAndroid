class_name PortCheckpointV
extends Node
## Punto intermedio vertical (sprite 131, torres que se suben): invisible, como el horizontal del DS.
## Se activa al pisar suelo con los pies como mucho 1 casilla bajo el sprite (aproximado: no está
## medido; se usa la misma regla que el punto intermedio horizontal, girada).

var y := 0.0


func _physics_process(_d: float) -> void:
	var w := get_parent()
	var m = w.get("mario")
	if m == null or w.checkpoint != Vector2.ZERO:
		return
	if m.state == PortMario.State.NORMAL and m.is_on_floor() and m.global_position.y <= y:
		w.checkpoint = m.global_position
