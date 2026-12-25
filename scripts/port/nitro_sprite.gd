class_name PortNitroSprite
extends Node2D
## Muestra un modelo 3D de NSMB DS (del ROM del jugador) como sprite 2D animado.
## Se usa para enemigos y caparazones.

var V := 96   # tamaño de la vista 3D (las puertas usan más)

var target_px := 16.0
var yaw := -PI / 2.0 + 0.45
var anim: NitroAnim
var anim_name := ""
var loop := true
var speed := 1.0
var mirror := false  # espejo horizontal de la imagen (bandera de la meta)
var _viewport := SubViewport.new()
var _sprite := Sprite2D.new()
var _camera := Camera3D.new()
var _pivot := Node3D.new()
var _skel: Skeleton3D
var _rests := []
var _height := 1.0
var _min_y := 0.0
var _half_w := 0.0
var _frame := 0.0
var _last_frame := -1


## px <= 0: escala 1:1 (1 unidad del modelo = 1 píxel), que es como el juego dibuja la mayoría
## de modelos (comprobado con el Goomba: 16,6 unidades = 16×17 px en pantalla).
func setup(model: NitroModel, animation: NitroAnim, px: float = 0.0, pose_anim := "") -> void:
	anim = animation
	target_px = px
	_skel = model.build()
	for b in model.bones:
		_rests.append(b.rest)
	var aabb: AABB = (_skel.get_child(0) as MeshInstance3D).get_aabb()
	if pose_anim != "":
		# Modelos cuyo reposo no es la pose de juego (Koopa): el juego los apoya por su origen,
		# que está en los pies (medido: así queda a 26-27 px de alto y pisando el suelo).
		aabb = AABB(Vector3(aabb.position.x, 0.0, aabb.position.z), Vector3(aabb.size.x, aabb.end.y, aabb.size.z))
	_height = maxf(aabb.size.y, 0.01)
	_min_y = aabb.position.y
	# Ancho a cubrir alrededor del origen (en cualquier giro): si el modelo es más ancho que alto
	# (la bandera de la meta) se agranda la vista para no recortarlo.
	_half_w = maxf(maxf(absf(aabb.position.x), absf(aabb.end.x)), maxf(absf(aabb.position.z), absf(aabb.end.z)))
	if target_px <= 0.0:
		target_px = _height


func play(name: String, looped := true, rate := 1.0) -> void:
	if name == anim_name:
		return
	if anim and name != "" and not anim.has(name) and OS.get_environment("ANIMWARN") != "":
		print("ANIMWARN ", get_parent().get_script().get_global_name() if get_parent() and get_parent().get_script() else get_parent(), " sin animación '", name, "' (hay ", anim.anims.keys(), ")")
	anim_name = name
	loop = looped
	speed = rate
	_frame = 0.0
	_last_frame = -1


func _ready() -> void:
	_viewport.size = Vector2i(V, V)
	_viewport.transparent_bg = true
	_viewport.own_world_3d = true
	_viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS
	add_child(_viewport)
	var env := WorldEnvironment.new()
	env.environment = Environment.new()
	env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color = Color.WHITE
	env.environment.ambient_light_energy = 0.55
	_viewport.add_child(env)
	var light := DirectionalLight3D.new()
	light.rotation_degrees = Vector3(-35, 25, 0)
	light.light_energy = 0.9
	_viewport.add_child(light)
	_camera.projection = Camera3D.PROJECTION_ORTHOGONAL
	var s := maxf(_height, _half_w * 2.0) * 1.25
	_camera.size = s
	_camera.position = Vector3(0, _min_y + s * 0.5 - s * 0.04, 50)
	_viewport.add_child(_camera)
	_viewport.add_child(_pivot)
	if _skel:
		_pivot.add_child(_skel)
	_sprite.texture = _viewport.get_texture()
	_sprite.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	var k := target_px / (_height * V / s)
	_sprite.scale = Vector2(k, k)
	_sprite.position = Vector2(0, -V * 0.46 * k)
	_sprite.flip_h = mirror
	add_child(_sprite)


func set_facing(dir: int) -> void:
	yaw = (PI / 2.0 - 0.45) * dir


func _process(delta: float) -> void:
	if _skel == null:
		return
	# Solo se renderiza cerca de la cámara.
	var cam := get_viewport().get_camera_2d()
	var near := cam == null or absf(cam.get_screen_center_position().x - global_position.x) < 320
	_viewport.render_target_update_mode = SubViewport.UPDATE_ALWAYS if near and is_visible_in_tree() else SubViewport.UPDATE_DISABLED
	if not near:
		return
	_pivot.rotation.y = lerp_angle(_pivot.rotation.y, yaw, clampf(delta * 15.0, 0.0, 1.0))
	if anim == null or not anim.has(anim_name):
		return
	_frame += delta * 60.0 * speed
	var total := anim.frames(anim_name)
	var f := posmod(int(floor(_frame)), total) if loop else clampi(int(_frame), 0, total - 1)
	if f == _last_frame:
		return
	_last_frame = f
	var poses := anim.sample(anim_name, f, _rests)
	for i in poses.size():
		var t: Transform3D = poses[i]
		_skel.set_bone_pose_position(i, t.origin)
		_skel.set_bone_pose_rotation(i, t.basis.get_rotation_quaternion())
		_skel.set_bone_pose_scale(i, t.basis.get_scale())
