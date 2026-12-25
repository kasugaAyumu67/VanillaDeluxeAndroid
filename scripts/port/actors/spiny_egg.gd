class_name PortSpinyEgg
extends PortEnemy
## Huevo de Spiny que lanza Lakitu (objectID 40 en su fase de huevo). Modelo /enemy/togezo_shell.
## MEDIDO (melonDS, B02_1, Mario quieto en 1040 y en 1140):
## - Lakitu lo sostiene 119 f, 10 px por encima de él; luego sale con vx 0,5 px/f hacia Mario y
##   vy −3,0 px/f, gravedad 0,1875 px/f² y tope de caída 4,0 px/f.
## - Al tocar el suelo rebota con vy −2,0 y luego −1,0; después anda hacia Mario a 0,5 px/f
##   (el Spiny del registro, sprite 37).
## APROXIMADO: el giro en el aire y el giro al cambiar de sentido tras el rebote.

const GRAV := 0.1875
const MAX_FALL := 4.0
const VX := 0.5
const VY0 := -3.0
const BOUNCES := [-2.0, -1.0]
var held_by: Node2D = null
var _v := Vector2.ZERO
var _bounce := 0


func _setup() -> void:
	stompable = false
	uses_spawn_window = false
	hit_box = Rect2(-7, -14, 14, 14)
	view = add_model("/enemy/togezo_shell.nsbmd", "", "")


func throw_at(target_x: float) -> void:
	held_by = null
	dir = 1 if target_x > global_position.x else -1
	_v = Vector2(VX * dir, VY0)


func _step() -> void:
	if held_by != null:
		if is_instance_valid(held_by):
			global_position = held_by.global_position + Vector2(0, -10)
		else:
			throw_at(global_position.x)
		return
	_v.y = minf(_v.y + GRAV, MAX_FALL)
	var nxt := position + _v
	if _v.y > 0.0:
		var g := ground_below(global_position + Vector2(0, -4), _v.y + 6.0)
		if g != INF and g <= nxt.y:
			nxt.y = g
			if _bounce < BOUNCES.size():
				_v = Vector2(0.0, BOUNCES[_bounce])
				_bounce += 1
			else:
				_hatch(nxt)
				return
	position = nxt
	if view:
		view.rotation += 0.2 * dir
	var l := cam_left()
	if position.y > 2000.0 or (is_finite(l) and (position.x < l - 128.0 or position.x > l + 384.0)):
		queue_free()


func _hatch(at: Vector2) -> void:
	var e := PortActors.entry(37)
	var w := world()
	if e.is_empty() or w == null:
		queue_free()
		return
	var sp := PortGenericEnemy.new()
	sp.configure(e.get("params", {}), PackedByteArray([0, 0, 0, 0, 0, 0]))
	sp.position = at
	w.add_child(sp)
	queue_free()
