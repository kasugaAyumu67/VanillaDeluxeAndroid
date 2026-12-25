class_name PortSeesaw
extends AnimatableBody2D
## Sprite 75 «Seesaw lift»: tabla de 256 px (medida del modelo `enemy/seesaw.nsbmd`, que es un
## plano de 256×16 con la textura `seesaw_lift`) que gira sobre su centro según el peso de Mario.
## Balanceo medido en el original (ver _physics_process).

const WIDTH := 256.0
const MAX_ANGLE := deg_to_rad(22.0)

var _w := 16  # velocidad angular (unidades de 1/65536 de vuelta por fotograma)
var _ang := 0


func _ready() -> void:
	collision_layer = 1
	collision_mask = 0
	sync_to_physics = true
	var tex := PortPlatUtil.first_tex("/enemy/seesaw.nsbmd")
	if tex:
		# La textura es vertical (16×64): girada queda 64×16 y se repite a lo largo de la tabla.
		var holder := Node2D.new()
		holder.rotation = -PI / 2.0
		holder.position = Vector2(-WIDTH / 2.0, 8.0)
		add_child(holder)
		var s := Sprite2D.new()
		s.texture = tex
		s.centered = false
		s.region_enabled = true
		s.texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED
		s.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
		s.region_rect = Rect2(0, 0, 16, WIDTH)
		holder.add_child(s)
		s.flip_h = true
	var cs := CollisionShape2D.new()
	var r := RectangleShape2D.new()
	r.size = Vector2(WIDTH, 8)
	cs.shape = r
	cs.one_way_collision = true
	cs.position = Vector2(0, -4)
	add_child(cs)


func _physics_process(_delta: float) -> void:
	# MEDIDO en melonDS (A02_1, rotación del objeto en la RAM): se balancea solo, sin depender de quién
	# esté encima. Gira 16 unidades/f (65536 = 360°) y, al pasar de ±0x400, frena 2 unidades/f² hasta
	# volver a ir a 16 en sentido contrario (unos ±6°, ida y vuelta en ~150 f).
	# Sin medir: si Mario encima cambia algo (en el recorrido de medición no pisaba).
	if _ang >= 0x400 and _w > -16:
		_w -= 2
	elif _ang <= -0x400 and _w < 16:
		_w += 2
	_ang += _w
	rotation = float(_ang) / 65536.0 * TAU
