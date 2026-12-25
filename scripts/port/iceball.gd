class_name PortIceball
extends CharacterBody2D
## Bola de hielo del MMIM (prefab `IceBall`, script FireballMover; gráficos iceball_0..3 de la copia del
## jugador, clip `iceballirl` de 0,333 s). Rigidbody2D: gravedad 9,81·2,2 u/s², paso 1/60, 1 u = 32 px.
## Start: speed = 4,25 + |vx de Mario|/3; velocidad (speed·dir, −speed).
## FixedUpdate: vx = speed·dir; vy = max(vy, −6,25).
## HandleCollision: en el suelo sin breakOnImpact → vy = bounceHeight (6); en el aire con vy > 1,5 →
## breakOnImpact. Se destruye contra pared o techo, o al tocar el suelo con breakOnImpact.
## Caja de mundo 0,11·2,75 u desplazada 0,055·2,75 u hacia arriba.

const U := 32.0
const DT := 1.0 / 60.0
const SPEED := 4.25
const G := 9.81 * 2.2
const BOUNCE := 6.0
const TERMINAL := 6.25
const BOX := 0.11 * 2.75 * U
const BOX_DY := 0.055 * 2.75 * U

var dir := 1
var speed := SPEED   # u/s
var v_up := -SPEED   # u/s, positivo hacia arriba
var _t := 0
var _break := false
var _on_ground := false
var _spr := Sprite2D.new()
var _frames := []


func _ready() -> void:
	collision_layer = 0
	collision_mask = 1
	var cs := CollisionShape2D.new()
	var r := RectangleShape2D.new()
	r.size = Vector2(BOX, BOX)
	cs.shape = r
	cs.position = Vector2(0, -BOX_DY)
	add_child(cs)
	for i in 4:
		var t := PortModAssets.tex("iceball_%d.png" % i)
		if t:
			_frames.append(t)
	_spr.position = Vector2(0, -BOX_DY)
	_spr.flip_h = dir < 0
	if not _frames.is_empty():
		_spr.texture = _frames[0]
	add_child(_spr)
	add_to_group("iceballs")
	v_up = -speed


func _physics_process(_delta: float) -> void:
	_t += 1
	if OS.get_environment("IBLOG") != "": print("IB ", _t, " ", global_position, " v ", v_up, " b ", _break)
	if not _frames.is_empty():
		# iceballirl: 4 fotogramas en 0,333 s → 5 fotogramas de juego cada uno.
		_spr.texture = _frames[(_t / 5) % _frames.size()]
	# HandleCollision (contactos del paso anterior).
	if _on_ground and not _break:
		v_up = BOUNCE
	elif v_up > 1.5:
		_break = true
	if _on_ground and _break:
		_die()
		return
	# FixedUpdate y luego el paso de Rigidbody2D.
	v_up = maxf(v_up, -TERMINAL)
	v_up -= G * DT
	_on_ground = false
	var hit := move_and_collide(Vector2(dir * speed * U * DT, 0))
	if hit:
		_die()
		return
	hit = move_and_collide(Vector2(0, -v_up * U * DT))
	if hit:
		if v_up < 0.0:
			_on_ground = true
			v_up = 0.0
		else:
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
	var me := Rect2(global_position.x - BOX / 2.0, global_position.y - BOX_DY - BOX / 2.0, BOX, BOX)
	for e in get_tree().get_nodes_in_group("enemies"):
		if not (e is PortWalker) or not e.active or e.mode == PortWalker.Mode.DEAD:
			continue
		var er := Rect2(e.global_position.x - 7.0, e.global_position.y - 16.0, 14.0, 16.0)
		if me.intersects(er):
			PortIceBlock.freeze(e)
			_die(false)
			return true
	return false


func _die(sound := true) -> void:
	if sound:
		PortCatalog.sfx("bola_hielo_romper")
	queue_free()
