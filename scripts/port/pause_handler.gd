class_name PortPauseHandler
extends Node
## Pausa con Esc / Start. Sigue funcionando mientras el árbol está en pausa.


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS


func _process(_delta: float) -> void:
	if Input.is_action_just_pressed("pause"):
		get_tree().paused = not get_tree().paused
