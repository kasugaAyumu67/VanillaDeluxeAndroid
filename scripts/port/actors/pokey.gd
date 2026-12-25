class_name PortPokey
extends PortGenericEnemy
## Pokey (sprite 136): pila de cuerpos `enemy/sanbo_body.nsbmd` con la cabeza `sanbo_head.nsbmd`
## encima. Altura = nybble 11 casillas (3-7 en el mundo 2). Camina despacio hacia los lados; no se
## puede pisar (pinchos). Aproximado: velocidad, que cualquier golpe lo derribe entero (en el original
## los proyectiles quitan segmentos) y el balanceo de los segmentos, que no está.

var segs := 3


func _setup() -> void:
	segs = clampi(PortActors.nybble(sprite_data, 11), 1, 8) if sprite_data.size() == 6 else 3
	p = {"motion": "walk", "speed": 0.375, "stompable": false, "face": false,
		"hitbox": [-8, -segs * 16, 16, segs * 16], "sound": "SE_EMY_SB_DOWN"}
	super._setup()
	for i in segs:
		var head := i == segs - 1
		var v := add_model("/enemy/sanbo_head.nsbmd" if head else "/enemy/sanbo_body.nsbmd", "", "", 1.0)
		if v:
			v.position.y = -i * 16.0
	if get_child_count() > 0:
		view = get_child(get_child_count() - 1) as PortNitroSprite


func debug_state() -> String:
	return "Pokey(%d %s)" % [segs, global_position.round()]
