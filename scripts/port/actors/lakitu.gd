class_name PortLakitu
extends PortEnemy
## Lakitu (objectID 39), creado por PortLakituSpawner (sprite 183). Modelos /enemy/jugem_body
## (clips jugem_wait / jugem_throw de jugem.nsbca) y /enemy/jugem_cloud (cloud_wait).
## MEDIDO (melonDS, B02_1, Mario quieto en 1040 y en 1140: todo se desplaza los mismos 100 px):
## - Vuela a la altura del generador; acelera 0,0234 px/f² (96/4096) hasta 2,0 px/f
##   (velocitiesX de NSMB-Code-Reference) hacia un punto 55 px por delante de Mario, con vaivén:
##   frena al pasar 58,5 px (yendo a la derecha) o 51,9 px (yendo a la izquierda).
## - Saca un huevo cada 162 f (el primero a los 315 f) y lo lanza 119 f después.
## - Caja de contacto 24×24 centrada (AcConfig 12, 12). Se puede pisar.
## APROXIMADO: se mide respecto a Mario (con Mario quieto no se distingue de la cámara); la nube
## desaparece con él en vez de quedarse para montar.

const ACC := 96.0 / 4096.0
const VMAX := 2.0
const AHEAD_R := 58.5
const AHEAD_L := 51.9
const EGG_EVERY := 162
const EGG_FIRST := 315
const HOLD := 119
const EGG := preload("res://scripts/port/actors/spiny_egg.gd")
var spawner: Node = null
var leaving := false
var _vx := -1.86
var _acc := 1.0
var _life := 0
var _egg: PortEnemy = null
var _egg_t := 0
var _cloud: PortNitroSprite
var _leave_t := 0


func _setup() -> void:
	stompable = true
	uses_spawn_window = false
	hit_box = Rect2(-12, -12, 24, 24)
	_cloud = add_model("/enemy/jugem_cloud.nsbmd", "/enemy/jugem_cloud.nsbca", "cloud_wait")
	view = add_model("/enemy/jugem_body.nsbmd", "/enemy/jugem.nsbca", "jugem_wait")
	if _cloud:
		_cloud.position.y = 10
	if view:
		view.position.y = -2


func _step() -> void:
	var m := mario()
	if m == null:
		return
	_life += 1
	if leaving:
		# APROXIMADO: sube y desaparece cuando Mario sale de su zona.
		position.y -= 2.0
		_leave_t += 1
		if _leave_t > 120:
			queue_free()
		return
	var mx := m.global_position.x
	if _vx >= 0.0 and position.x > mx + AHEAD_R:
		_acc = -1.0
	elif _vx <= 0.0 and position.x < mx + AHEAD_L:
		_acc = 1.0
	_vx = clampf(_vx + ACC * _acc, -VMAX, VMAX)
	position.x += _vx
	if view:
		view.yaw = PI / 2.0 * (1 if mx > position.x else -1)
	# Huevos
	if _egg == null and _life >= EGG_FIRST and (_life - EGG_FIRST) % EGG_EVERY == 0:
		_egg = EGG.new()
		_egg.position = position + Vector2(0, -10)
		_egg.set("held_by", self)
		world().add_child(_egg)
		_egg_t = 0
	if _egg != null:
		_egg_t += 1
		if not is_instance_valid(_egg):
			_egg = null
		elif _egg_t >= HOLD:
			_egg.call("throw_at", mx)
			_egg = null
			if view:
				view.play("jugem_throw", false)
		elif view and _egg_t == 1:
			view.play("jugem_wait")


func _on_defeat() -> void:
	if _egg and is_instance_valid(_egg):
		_egg.call("throw_at", global_position.x)
	if spawner and is_instance_valid(spawner):
		spawner.call("lakitu_defeated")
