class_name PortFireball
extends CharacterBody2D
## Bola de fuego de Mario. Medido en melonDS (1-1, bloque 172):
## - Sale a 14,17 px delante de Mario y 9,12 px por encima de sus pies, a 3,625 px/f.
## - Gravedad 0,4375 px/f² con tope 4; al tocar suelo rebota (el paso siguiente sube 4 px).
## - Al chocar con una pared desaparece. Si toca un enemigo, este sale despedido como con un
##   caparazón (1 px/f, vy −3, gravedad 0,1875) y se suman 200 puntos.
## - Gráfico 2D `obj/I_fireball_ncg.bin` (16×16, teselas 0/4/8/12, 3 fotogramas cada una) con
##   chispas de 8×8 (teselas 16, 18, 20, 22) cada 3 fotogramas; paleta 0 de `obj/I_enemy_ncl.bin`.

const F := 60.0
const VX := 3.625
const G := 0.4375
const MAX_FALL := 4.0
const BOUNCE := -4.4375
const NCG := "/obj/I_fireball_ncg.bin"
const NCL := "/obj/I_enemy_ncl.bin"

var dir := 1
var vy := 2.5625
var _t := 0
var _spr := Sprite2D.new()
var _frames := []


func _ready() -> void:
	collision_layer = 0
	collision_mask = 1
	var cs := CollisionShape2D.new()
	var r := RectangleShape2D.new()
	r.size = Vector2(6, 6)
	cs.shape = r
	cs.position = Vector2(0, -3)
	add_child(cs)
	for t in [0, 4, 8, 12]:
		_frames.append(RomStore.get_obj_sprite(NCG, t, 2, 2, NCL, 0))
	_spr.centered = false
	_spr.position = Vector2(-8, -12)
	_spr.flip_h = dir > 0
	_spr.texture = _frames[0]
	add_child(_spr)
	add_to_group("fireballs")


func _physics_process(_delta: float) -> void:
	_t += 1
	_spr.texture = _frames[(_t / 3) % 4]
	if _t % 3 == 1:
		_spark()
	vy = minf(vy + G, MAX_FALL)
	var hit := move_and_collide(Vector2(dir * VX, 0))
	if hit:
		_die()
		return
	hit = move_and_collide(Vector2(0, vy))
	if hit and vy > 0.0:
		vy = BOUNCE
	elif hit:
		_die()
		return
	if _enemy_hit():
		return
	var cam := get_viewport().get_camera_2d()
	if cam and cam.has_method("ds_left"):
		var l: float = cam.ds_left()
		if global_position.x < l - 16.0 or global_position.x > l + 272.0 or global_position.y > 800.0:
			queue_free()


func _enemy_hit() -> bool:
	var me := Rect2(global_position.x - 4.0, global_position.y - 8.0, 8.0, 8.0)
	for e in get_tree().get_nodes_in_group("enemies"):
		if not (e is PortWalker) or not e.active or e.mode == PortWalker.Mode.DEAD:
			continue
		var er := Rect2(e.global_position.x - 7.0, e.global_position.y - 16.0, 14.0, 16.0)
		if me.intersects(er):
			var w := get_parent()
			if w and w.has_method("add_score"):
				w.add_score(200, e.global_position + Vector2(-8, -36))
			PortSound.se("SE_EMY_KAME_HIT_1")  # pendiente de medir el sonido exacto
			e.knock_out(dir)
			_die()
			return true
	return false


func _die() -> void:
	PortSound.se("SE_OBJ_FIREBALL_DISAPP")
	if get_parent():
		PortEffect.smoke(get_parent(), global_position + Vector2(0, -4))
	queue_free()


func _spark() -> void:
	var s := Spark.new()
	s.position = global_position + Vector2(-4, -8)
	get_parent().add_child(s)


class Spark extends Sprite2D:
	var _t := 0
	func _ready() -> void:
		centered = false
		texture = RomStore.get_obj_sprite(NCG, 16, 1, 1, NCL, 0)
	func _physics_process(_delta: float) -> void:
		_t += 1
		var k := 0 if _t < 1 else mini((_t - 1) / 3 + 1, 3)
		if _t >= 10:
			queue_free()
			return
		texture = RomStore.get_obj_sprite(NCG, 16 + 2 * k, 1, 1, NCL, 0)
		if _t % 3 == 0:
			position.y += 1.0
