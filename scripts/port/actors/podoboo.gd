class_name PortPodoboo
extends PortEnemy
## Podoboo (sprite 54). Gráfico 2D del ROM `obj/I_bubble256_ncg.bin` (paleta 0 de
## `obj/I_enemy_ncl.bin`): bola de 16×16 (teselas 0-3) y estela con las bolas menores (4-7, 8-11,
## 12-15). Sonidos SE_EMY_BUBBLE (salta) y SE_EMY_BUBBLE_IN (vuelve a la lava).
## Movimiento (APROXIMADO, no medido): espera 120 f escondido, salta hasta ~5 casillas sobre su
## punto (gravedad 0,1875 px/f², vy inicial −5,5), cae dado la vuelta y vuelve a esperar.
## No se puede pisar ni derribar con proyectiles; la estrella y Mega Mario sí lo eliminan.

const NCG := "/obj/I_bubble256_ncg.bin"
const NCL := "/obj/I_enemy_ncl.bin"
## MEDIDO en melonDS (trazas de A08_1, tools/emu/comparar.py): gravedad 0,125 px/f² con tope 4 px/f;
## al aparecer cae desde su casilla hasta hundirse en la lava (~76 px más abajo) y desde ahí salta.
## MEDIDO: cada uno salta justo hasta su casilla (alturas 79/93/124/159 px en A08_1).
## APROXIMADO: la espera (68-96 f) varía en el original sin datos de sprite que lo expliquen (al azar).
const GRAV := 0.125
const MAX_FALL := 4.0
const SINK := 79.0   # MEDIDO: recorrido vertical de 79-80 px en A08_1
var _wait := 80
const TRAIL := 3
var _rest := 0.0
var _bvy := 0.0
var _pt := 0
var _up := false
var _ball := Sprite2D.new()
var _trail: Array[Sprite2D] = []
var _hist: Array[Vector2] = []


func _setup() -> void:
	stompable = false
	projectile_immune = true
	uses_spawn_window = true
	z_index = 0
	hit_box = Rect2(-6, -14, 12, 12)
	_rest = position.y + SINK
	_up = true  # primero cae hasta la lava
	_bvy = 0.125
	_ball.texture = RomStore.get_obj_sprite(NCG, 0, 2, 2, NCL, 0)
	_ball.position = Vector2(0, -8)
	for i in TRAIL:
		var s := Sprite2D.new()
		s.texture = RomStore.get_obj_sprite(NCG, 4 * (i + 1), 2, 2, NCL, 0)
		s.visible = false
		s.top_level = true
		s.z_index = -1
		_trail.append(s)
		add_child(s)
	add_child(_ball)
	_ball.visible = false


func current_hit_box() -> Rect2:
	return hit_box if _up else Rect2()


var _top := 0.0   # cima del salto: su casilla
var _fixed := false
func _step() -> void:
	if not _fixed:
		# MEDIDO (A08_1): todas saltan desde la misma lava hasta su propia casilla; la lava está ~76 px
		# bajo el Podoboo más bajo de la zona (alturas 79/93/124/159 px según su casilla).
		_fixed = true
		_top = position.y
		var low := position.y
		for n in get_parent().get_children():
			if n is PortPodoboo:
				low = maxf(low, (n as Node2D).position.y if not (n as PortPodoboo)._fixed else (n as PortPodoboo)._top)
		_rest = maxf(_rest, low + SINK)
	_pt += 1
	if not _up:
		if _pt >= _wait:
			_up = true
			_bvy = -snappedf(sqrt(2.0 * GRAV * maxf(16.0, _rest - _top)), 0.125)  # llega a su casilla; MEDIDO: vy múltiplo de 1/8 (−6,25, −4,375)
			_hist.clear()
			if on_screen(32.0):
				PortSound.se("SE_EMY_BUBBLE")
	else:
		# MEDIDO: la caída empieza con un paso de 0,25 (la gravedad se suma antes de mover).
		_bvy = minf(_bvy + GRAV, MAX_FALL)
		position.y += _bvy
		if position.y >= _rest and _bvy > 0.0:
			position.y = _rest
			_up = false
			_pt = 0
			_wait = randi_range(68, 96)
			if on_screen(32.0):
				PortSound.se("SE_EMY_BUBBLE_IN")
	_hist.push_front(global_position)
	if _hist.size() > 16:
		_hist.pop_back()
	_ball.visible = _up
	_ball.flip_v = _bvy > 0.0
	for i in TRAIL:
		var k := (i + 1) * 4
		var s := _trail[i]
		s.visible = _up and _hist.size() > k
		if s.visible:
			s.global_position = _hist[k] + Vector2(0, -8)


func _star_kill(m: PortMario) -> bool:
	if not _up:
		return false
	return super._star_kill(m)


func _on_defeat() -> void:
	for s in _trail:
		s.visible = false


func debug_state() -> String:
	return "Podoboo(%s up%s)" % [global_position.round(), _up]
