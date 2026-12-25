class_name PortBubbleCoin
extends Node2D
## Moneda en burbuja (sprite 57 con byte 2 = 1 o 2; clase Coin del original, tipos Bubble y
## ThreeBubbles). MEDIDO en melonDS (A06_2, objs y OAM):
## - Aparece con la misma ventana de cámara que los enemigos (borde derecho + 54 px) y en ese
##   momento elige ir hacia Mario (horizontal). Velocidad 0,5 px/f con el ángulo del byte 3
##   (Coin.bubbleAngles: 0 = 0°, 1 = 22,5°, 2 = 45°, hacia abajo).
## - Byte 2 = 2: además crea dos monedas detrás (Coin.bubbleSpawnOffsetsX/Y: a 48 px con ángulo 0
##   y a 24 px y 16 más arriba con ángulo 1), que van siempre hacia la izquierda.
## - No choca con el terreno (lo atraviesa). A 145 px fuera de la pantalla deja de moverse (como los
##   actores que el original no actualiza lejos de la cámara); por debajo, a ~168 px (supuesto: cámara
##   arriba del todo en la medición, y = 320).
## - Gráficos 2D de `obj/A_block_ncg.bin`: moneda que gira (teselas 84/88/92/96, 8 f cada una, paleta 0)
##   y burbuja de 32×32 que alterna cada fotograma entre la llena (108, detrás de la moneda) y el
##   aro (124, delante), paleta 1 de `BG_ncl/d_2d_A_J_jyotyu_ncl.bin`. La burbuja se estira un
##   13 % alternando ancho y alto (matriz afín, ciclo de ~40 f).
## Sin medir: caja exacta para cogerla (se usa la de la burbuja).

const NCG := "/obj/A_block_ncg.bin"
const NCL := "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin"
const SPEED := 0.5
const ANGLES := [0.0, 22.5, 45.0]
const WOBBLE := 0.133
const WOBBLE_T := 40.0
const OFF := 145.0
const OFF_Y := 168.0

var count := 1        # 1 = una burbuja, 2 = tres
var angle_idx := 2
var dir := -1
var fixed_dir := 0    # las de detrás van siempre a la izquierda
var active := false
var _ph := 0.0
var _coin := Sprite2D.new()
var _fill := Sprite2D.new()
var _ring := Sprite2D.new()
var _frames := []


func setup(data: PackedByteArray) -> void:
	count = data[2] & 15
	angle_idx = clampi(data[3], 0, 2)


func _ready() -> void:
	add_to_group("coins")
	process_physics_priority = 20
	for t in [84, 88, 92, 96]:
		_frames.append(RomStore.get_obj_sprite(NCG, t, 2, 2, NCL, 0))
	_fill.texture = RomStore.get_obj_sprite(NCG, 108, 4, 4, NCL, 1)
	_ring.texture = RomStore.get_obj_sprite(NCG, 124, 4, 4, NCL, 1)
	for s: Sprite2D in [_fill, _coin, _ring]:
		s.position = Vector2(0, -8)
		add_child(s)
	_coin.texture = _frames[0]
	visible = active


func _mario() -> PortMario:
	var w := get_parent()
	var m = w.get("mario") if w else null
	return m if m and is_instance_valid(m) else null


func _physics_process(_delta: float) -> void:
	if not active:
		var l := _cam_left()
		if global_position.x < l + 256.0 + 54.0 and global_position.x > l - 54.0:
			_activate()
		return
	var m := _mario()
	if m and m.pipe_frozen():
		return
	# Atraviesa el terreno. Lejos de la pantalla de la DS se queda quieta hasta que vuelve a entrar.
	var l := _cam_left()
	if position.x > l - OFF and position.x < l + 256.0 + OFF and position.y < _cam_top() + 192.0 + OFF_Y:
		var a := deg_to_rad(ANGLES[angle_idx])
		var d := fixed_dir if fixed_dir != 0 else dir
		position += Vector2(d * cos(a), sin(a)) * SPEED
	_ph += 1.0
	_draw_frame()


func _cam_left() -> float:
	var cam := get_viewport().get_camera_2d()
	return cam.ds_left() if cam and cam.has_method("ds_left") else -INF


## Borde superior de la pantalla de la DS, sin pasar del techo de la vista del nivel (en el original
## la cámara no sube de ahí).
func _cam_top() -> float:
	var cam := get_viewport().get_camera_2d()
	var t: float = cam.ds_top() if cam and cam.has_method("ds_top") else -INF
	var w := get_parent()
	var d = w.get("data") if w else null
	if d is Dictionary and d.get("view") is Rect2:
		t = maxf(t, d.view.position.y)
	return t


func _activate() -> void:
	active = true
	visible = true
	var m := _mario()
	dir = 1 if m and m.global_position.x > global_position.x else -1
	if count == 2 and fixed_dir == 0:
		for k in [[48.0, 0.0, 0], [24.0, -16.0, 1]]:
			var c := PortBubbleCoin.new()
			c.count = 1
			c.angle_idx = k[2]
			c.fixed_dir = -1
			c.position = position + Vector2(-dir * k[0], k[1])
			c.active = true
			get_parent().add_child(c)
	_draw_frame()


func _draw_frame() -> void:
	var f := Engine.get_physics_frames()
	_coin.texture = _frames[(f / 8) % 4]
	var odd := f % 2 == 1
	_fill.visible = not odd
	_ring.visible = odd
	var w := sin(_ph * TAU / WOBBLE_T) * WOBBLE
	var sc := Vector2(1.0 + maxf(w, 0.0), 1.0 + maxf(-w, 0.0))
	_fill.scale = sc
	_ring.scale = sc


## Como las demás monedas: se coge al tocarla (caja de la burbuja, 32×32 alrededor del centro).
func touch_test(m: PortMario) -> void:
	if not active or is_queued_for_deletion():
		return
	var h: float = m.height()
	var mb := Rect2(m.global_position.x - 6.0, m.global_position.y - h, 12.0, h)
	if mb.intersects(Rect2(global_position + Vector2(-12, -20), Vector2(24, 24))):
		var w := get_parent()
		if w and w.has_method("_add_coin"):
			w._add_coin()
		queue_free()
