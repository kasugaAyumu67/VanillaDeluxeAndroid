class_name PortPSwitch
extends StaticBody2D
## Sprite 66 «P Switch» (y el que sale del ladrillo del sprite 88). Gráfico OBJ del ROM
## `obj/I_switch_ncg.bin` (tiles 4-7 sin pulsar, 12-15 pulsado) con la paleta común.
## Al pisarlo (o golpearlo desde abajo si está boca abajo, N11) cambia ladrillos vacíos por monedas
## y monedas por ladrillos durante un tiempo, con la música BGM_SWITCH. N10: medio bloque a la
## derecha. Duración aproximada (600 fotogramas, no medida).

const DURATION := 600
const NCL := "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin"

var data := PackedByteArray()
var upside_down := false
var pressed := false
var _sprite := Sprite2D.new()
var _shape := CollisionShape2D.new()
var _gone := 0


func _ready() -> void:
	process_physics_priority = 20
	collision_layer = 1
	collision_mask = 0
	if data.size() == 6:
		upside_down = (PortPlatUtil.nyb(data, 11) & 1) == 1
		if PortPlatUtil.nyb(data, 10) & 1:
			position.x += 8.0
	_sprite.texture = RomStore.get_obj_sprite("/obj/I_switch_ncg.bin", 4, 2, 2, NCL, 0)
	_sprite.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	_sprite.position = Vector2(0, -8)
	_sprite.flip_v = upside_down
	add_child(_sprite)
	var r := RectangleShape2D.new()
	r.size = Vector2(16, 16)
	_shape.shape = r
	_shape.position = Vector2(0, -8)
	add_child(_shape)
	if upside_down:
		position.y -= 16.0
		_sprite.position.y = 8.0
		_shape.position.y = 8.0


func hit_from_below(_player) -> void:
	if upside_down:
		press()


func _physics_process(_delta: float) -> void:
	if pressed:
		if _gone > 0:
			_gone -= 1
			if _gone == 0:
				queue_free()
		return
	if not upside_down:
		var m := PortPlatUtil.mario_of(self)
		if PortPlatUtil.stands_on(m, self) and m.velocity.y >= 0.0:
			press()
			m.stomp_bounce()


func press() -> void:
	if pressed:
		return
	pressed = true
	PortSound.se("SE_OBJ_STEP_ON_SWITCH")
	_sprite.texture = RomStore.get_obj_sprite("/obj/I_switch_ncg.bin", 12, 2, 2, NCL, 0)
	_shape.set_deferred("disabled", true)
	_gone = 60
	var w := get_parent()
	PortPSwitch.activate(w)


## Cambia ladrillos vacíos <-> monedas en todo el nivel y lo deshace al acabar el tiempo.
static func activate(w: Node) -> void:
	if w.get_meta("pswitch_on", false):
		return
	w.set_meta("pswitch_on", true)
	var tex := PortPlatUtil.block_textures(w)
	var to_coins := []
	var to_bricks := []
	for b in w.get_tree().get_nodes_in_group("blocks"):
		if b is PortBlock and b.kind == PortBlock.Kind.BRICK and b.contents == "" and not b.used \
				and b.collision_layer != 0:
			to_coins.append(b)
	for c in w.get_tree().get_nodes_in_group("coins"):
		if c is PortCoin and not c.is_queued_for_deletion() and c.visible:
			to_bricks.append(c)
	var made_coins := []
	for b in to_coins:
		b.visible = false
		b.collision_layer = 0
		b.remove_from_group("blocks")
		if w.has_method("spawn_coin_at"):
			var before := w.get_tree().get_nodes_in_group("coins").size()
			w.spawn_coin_at(Vector2i((b.global_position / 16.0).round()))
			var cs := w.get_tree().get_nodes_in_group("coins")
			if cs.size() > before:
				made_coins.append(cs[cs.size() - 1])
	var made_bricks := []
	for c in to_bricks:
		c.visible = false
		c.process_mode = Node.PROCESS_MODE_DISABLED
		c.remove_from_group("coins")
		var nb := PortBlock.new()
		nb.setup(PortBlock.Kind.BRICK, "", tex)
		nb.position = c.global_position
		w.add_child(nb)
		made_bricks.append(nb)
	if "sound" in w and w.sound:
		w.sound.play_bgm("BGM_SWITCH")
	for t in DURATION:
		if not is_instance_valid(w) or not w.is_inside_tree():
			return
		if t >= DURATION - 180 and (DURATION - t) % 60 == 0:
			PortSound.se("SE_SYS_SWITCH_CT_LAST" if DURATION - t <= 60 else "SE_SYS_SWITCH_CT")
		await w.get_tree().physics_frame
	# Vuelta atrás: las monedas que no se cogieron vuelven a ser ladrillos y al revés.
	for i in to_coins.size():
		var b = to_coins[i]
		var c = made_coins[i] if i < made_coins.size() else null
		var alive: bool = c != null and is_instance_valid(c) and not c.is_queued_for_deletion()
		if alive:
			c.queue_free()
		if is_instance_valid(b) and alive:
			b.visible = true
			b.collision_layer = 1
			b.add_to_group("blocks")
		elif is_instance_valid(b):
			b.queue_free()
	for i in to_bricks.size():
		var nb = made_bricks[i]
		var c = to_bricks[i]
		if is_instance_valid(nb) and nb.collision_layer != 0 and is_instance_valid(c):
			c.visible = true
			c.process_mode = Node.PROCESS_MODE_INHERIT
			c.add_to_group("coins")
		elif is_instance_valid(c):
			c.queue_free()
		if is_instance_valid(nb):
			nb.queue_free()
	if "sound" in w and w.sound and w.has_method("_area_bgm"):
		w.sound.play_bgm(w._area_bgm())
	w.set_meta("pswitch_on", false)
