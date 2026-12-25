class_name PortCamera
extends Camera2D
## Cámara con el comportamiento medido en el original (melonDS, posición real de la cámara en RAM):
## - Horizontal: la pantalla de la DS (256 px) no se mueve hasta que Mario pasa de la mitad (128 px);
##   entonces lo alcanza a velocidad de Mario + ~1,34 px/f y luego lo mantiene a 96 px del borde
##   izquierdo (al ir a la izquierda, a 96 px del derecho). Aquí la vista es algo más ancha
##   (384×216): se amplía por igual a los dos lados de la pantalla de la DS.
## - Vertical: apoyada en el borde inferior; no sigue los saltos normales, solo sube si Mario
##   se acerca al borde superior.
## - Posición en píxeles enteros, como el scroll de la DS.

var target: Node2D
var view_bottom := 496.0
## Ancho del panel lateral (pantalla de abajo al lado), 0 sin él.
var panel_w := 0.0
var _x := 0.0
var _y := 0.0
var _lead := 96.0 / 256.0
const DS_WIDTH := 256.0
var _facing := 1
var _ds := 0.0          # borde izquierdo de la pantalla de la DS
var _locked := false    # ya alcanzó a Mario (lo sigue pegado a 96 px)
var _catching := false  # alcanzándolo (empieza al pasar de 128 px y sigue hasta 96)
const DS_LEAD := 96.0
var ds_min := 0.0
var _left_speed := 0.0
var _left_x := 0.0
## Zona de juego (pantalla superior). Si debajo está la pantalla inferior de la DS, la ventana es más
## alta y la cámara se desplaza para que el nivel ocupe solo la parte de arriba.
const GAME_SIZE := Vector2(384, 216)
## Controladores de cámara del nivel (los instala PortCamZones a partir de los sprites):
## stops: {x, dir (0 = no pasa a la derecha, 1 = a la izquierda), y0, y1} (sprite 276)
## air_stops: {x0, x1, type (0 inferior, 1 superior), line} (sprites 198/199)
## sticks: {x0, x1, type, line, death} (sprites 195/196)
## offsets: {x, y0, y1, full, px} (sprite 280)
var stops: Array = []
var air_stops: Array = []
var sticks: Array = []
var offsets: Array = []
## Autoscroll (sprite 218): centro de la pantalla de la DS impuesto (NAN = sin autoscroll).
var autoscroll_x := NAN
var _off := 0.0       # borde izquierdo mínimo de la cámara de la DS (vista del curso)


## Borde izquierdo que tendría la cámara de la DS (pantalla de 256 px) en este momento.
## Los enemigos se activan respecto a esa pantalla para que todo ocurra a la misma hora
## que en el original, aunque aquí la vista sea más ancha.
func ds_left() -> float:
	return _ds


## Borde superior de la pantalla de la DS (192 px, alineada abajo con la vista del juego).
func ds_top() -> float:
	return round(_y) + GAME_SIZE.y / 2.0 - 192.0


func _ready() -> void:
	# La cámara se actualiza después de Mario y antes que los enemigos (orden del original).
	process_physics_priority = 10
	zoom = Vector2.ONE
	position_smoothing_enabled = false
	var size := GAME_SIZE
	_y = view_bottom - size.y / 2.0
	_ds = ds_min
	snap_to_target()


## Coloca la cámara de golpe sobre Mario (inicio de zona y herramientas de prueba).
func snap_to_target() -> void:
	if target:
		_left_x = _ds
		_ds = clampf(floorf(target.global_position.x) - DS_LEAD, _ds, float(limit_right) - DS_WIDTH) if target.global_position.x - _ds > DS_WIDTH / 2.0 else _ds
		_x = _ds + DS_WIDTH / 2.0
		global_position = Vector2(round(_x), round(_y))


## Cámara de la meta, medida en melonDS (partida 1):
## - Al saltar del mástil: el primer fotograma avanza 1 px y luego 2,5 px/f hasta dejar a Mario a
##   88 px del borde; entonces lo sigue a esa distancia.
## - Ya en el suelo: 31 fotogramas después retrocede 1480/4096 px/f hasta dejarlo a 98 px.
## - Al andar hacia el castillo: avanza 1280/4096 px/f hasta x = mástil − 28.
var _goal_cam_t := 0
var _goal_phase_seen := -1
## Zoom de la meta (RAM 0x20CAA3C, 4096 = normal): al empezar a retroceder baja 37/f hasta 3072
## (×4/3) y al andar Mario hacia el castillo vuelve a 32/f. Fijos el borde izquierdo de la
## cámara de la DS y el borde inferior de la vista (medido en capturas).
var goal_zoom := 4096
## Centro de la vista sin el zoom de la meta (el fondo se calcula así y el zoom lo escala entero).
var base_center := Vector2.ZERO
var goal_cam_t: int:
	get: return _goal_cam_t

func _goal_camera(m: PortMario, mx: float) -> void:
	if m.goal_phase != _goal_phase_seen:
		_goal_phase_seen = m.goal_phase
		_goal_cam_t = 0
	_goal_cam_t += 1
	match m.goal_phase:
		0:
			# Al agarrar el mástil la cámara se pone de golpe a 96 px de Mario (medido: 3928 → 3936).
			_ds = maxf(_ds, floorf(mx) - DS_LEAD)
		1:
			var want := floorf(mx) - 88.0
			if _ds < want:
				_ds = minf(_ds + (1.0 if _goal_cam_t == 1 else 2.5), want)
			else:
				_ds = want
		2:
			if _goal_cam_t <= 31:
				_ds = maxf(_ds, floorf(mx) - 88.0)  # el fotograma en que aterriza aún lo sigue
			else:
				_ds = maxf(_ds - 1480.0 / 4096.0, floorf(mx) - 98.0)
				goal_zoom = maxi(goal_zoom - 37, 3072)
		3, 4:
			if m.goal_phase == 4 or _goal_cam_t > 1:  # empieza cuando Mario da el primer paso
				_ds = minf(_ds + 1280.0 / 4096.0, m._goal_x - 28.0)
				goal_zoom = mini(goal_zoom + 32, 4096)
	_locked = false
	_catching = false


func _physics_process(_delta: float) -> void:
	if target == null or not is_instance_valid(target):
		return
	if target is PortMario and target.state == PortMario.State.DEAD:
		return
	var size := GAME_SIZE
	var extra := get_viewport_rect().size.y - GAME_SIZE.y
	# Con la pantalla de abajo al lado, la vista de juego es la parte izquierda (384 px): la cámara se
	# corre medio panel y no la recortan los límites de Godot (ya se acota aquí mismo).
	offset = Vector2(panel_w / 2.0, extra / 2.0)
	limit_enabled = panel_w <= 0.0
	limit_bottom = int(view_bottom + extra)
	var m := target as PortMario
	var speed := absf(m.velocity.x) / PortMario.F if m else 0.0
	_facing = m.facing if m else 1
	var mx: float = target.global_position.x
	var off := mx - _ds
	if not (m and m.state == PortMario.State.GOAL):
		goal_zoom = 4096
	if m and m.state == PortMario.State.GOAL:
		_goal_camera(m, mx)
	elif _facing > 0:
		_left_speed = 0.0
		_left_x = _ds
		var want := floorf(mx) - DS_LEAD
		if _locked:
			_ds = maxf(_ds, want)
		elif off > DS_WIDTH / 2.0 or _catching:
			_catching = true
			_ds = minf(_ds + speed + 1.34375, want)
			if _ds >= want:
				_locked = true
				_catching = false
	else:
		# Medido (partida 3): yendo a la izquierda la cámara deja a Mario a 160 px del borde
		# izquierdo (96 del derecho). Empieza a moverse en cuanto Mario anda hacia la izquierda y
		# su velocidad sube hasta la de Mario + 0,875 px/f a razón de 0,109375 px/f²
		# (aproximación: error medio < 1 px). La posición es entera, como en el original.
		var want_l := floorf(mx) - (DS_WIDTH - DS_LEAD)
		if m and m.velocity.x < 0.0 and _ds > want_l:
			_left_speed = minf(_left_speed + 0.109375, speed + 0.875)
			_left_x = maxf(_left_x - _left_speed, want_l)
			_ds = round(_left_x)
		else:
			_left_speed = 0.0
			_left_x = _ds
		_locked = false
		_catching = false
	if not is_nan(autoscroll_x):
		_ds = autoscroll_x - DS_WIDTH / 2.0
		_locked = false
		_catching = false
	# Desplazamiento horizontal (sprite 280): pasado el sprite, la cámara se corre `px` a la izquierda
	# poco a poco (a lo largo de `full` px de avance de Mario). Aquí se acerca a 1 px/f.
	var off_want := 0.0
	var my: float = target.global_position.y
	for o in offsets:
		if mx > o.x and my >= o.y0 and my <= o.y1:
			off_want = o.px * clampf((mx - o.x) / maxf(o.full, 1.0), 0.0, 1.0)
	_off = move_toward(_off, off_want, 1.0)
	_ds -= _off
	var lo := float(limit_left) + size.x / 2.0
	var hi := float(limit_right) - size.x / 2.0
	var ds_lo := ds_min
	var ds_hi := float(limit_right) - DS_WIDTH
	# Topes laterales (sprite 276): la cámara y Mario no pasan de la x del sprite por ese lado.
	for st in stops:
		if my < st.y0 or my > st.y1:
			continue
		if st.dir == 0 and mx < st.x:
			ds_hi = minf(ds_hi, st.x - DS_WIDTH)
			hi = minf(hi, st.x - size.x / 2.0)
			if m and m.global_position.x > st.x - 8.0:
				m.global_position.x = st.x - 8.0
				m.velocity.x = minf(m.velocity.x, 0.0)
		elif st.dir == 1 and mx >= st.x:
			ds_lo = maxf(ds_lo, st.x)
			lo = maxf(lo, st.x + size.x / 2.0)
			if m and m.global_position.x < st.x + 8.0:
				m.global_position.x = st.x + 8.0
				m.velocity.x = maxf(m.velocity.x, 0.0)
	_ds = clampf(_ds, ds_lo, ds_hi)
	_x = clampf(floorf(_ds) + DS_WIDTH / 2.0, lo, hi)
	_ds += _off
	# Vertical
	var hh := size.y / 2.0
	var rest := view_bottom - hh
	var ty: float = target.global_position.y
	var top_margin := 40.0
	# Parada del scroll vertical en el aire (sprites 198/199): entre la pareja, mientras Mario está
	# en el aire, la cámara no sube (tipo 1, salvo que Mario pase por encima de la línea) o no baja
	# (tipo 0).
	var no_up := false
	var no_down := false
	var airborne := m != null and not m.is_on_floor() and not m.in_water
	for a in air_stops:
		if airborne and mx >= a.x0 and mx < a.x1:
			if a.type == 1 and ty >= a.line:
				no_up = true
			elif a.type == 0:
				no_down = true
	if ty - (_y - hh) < top_margin:
		if not no_up:
			_y = ty - top_margin + hh
	elif _y < rest and ty > _y and not no_down:
		_y = minf(rest, _y + maxf(1.0, (ty - _y) * 0.1))
	_y = minf(_y, rest)
	# Límite pegado al fondo (sprites 195/196): entre la pareja, el borde superior de la pantalla de
	# la DS (192 px, alineada abajo con esta vista) no baja de la línea (tipo 0) ni sube de ella
	# (tipo 1). Con "muerte bajo el límite", Mario muere al salir por debajo de esa pantalla.
	for k in sticks:
		if mx < k.x0 or mx >= k.x1:
			continue
		var ds_top_off := 192.0 - hh  # _y − borde superior de la pantalla de la DS
		if k.type == 0:
			_y = minf(_y, k.line + ds_top_off)
			if k.death and m and ty > k.line + 192.0 + 54.0:
				m.kill_pit()
		else:
			_y = maxf(_y, k.line + ds_top_off)
	global_position = Vector2(round(_x), round(_y))
	base_center = global_position + Vector2(panel_w / 2.0, extra / 2.0)
	var k := goal_zoom / 4096.0
	zoom = Vector2.ONE / k
	offset = Vector2(panel_w / 2.0, extra / 2.0) * k
	if goal_zoom != 4096:
		var anchor := Vector2(floorf(_ds), round(_y) + hh)
		global_position = anchor + (global_position - anchor) * k

