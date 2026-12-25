class_name PortPSwitchBrick
extends PortBlock
## Sprite 88 «Brick Block containing P Switch»: ladrillo del tileset del nivel que al golpearlo
## deja un interruptor P (PortPSwitch) encima.


func _give(_player) -> void:
	used = true
	_sprite.visible = true
	_sprite.texture = textures.used
	PortSound.se("SE_OBJ_SWITCH_APP")
	var p := PortPSwitch.new()
	p.position = global_position + Vector2(8, 0)
	get_parent().call_deferred("add_child", p)
