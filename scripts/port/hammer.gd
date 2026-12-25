class_name PortHammer
extends Node2D
## Martillo del Traje de Martillo del MMIM (prefabs `Hammer` / `HammerUp`, script FireballMover).
## Rigidbody2D: gravedad 9,81·5,5 u/s², paso fijo 1/60, 1 u = 32 px. Cada FixedUpdate:
##   vx = speed·dir;  vy = max(vy, −terminalVelocity);  terminalVelocity += fallspeed·dt (26, valor del .ctor)
## Hammer: speed 6, terminalVelocity −7,99. HammerUp (stick arriba): speed 2, terminalVelocity −11.
## HandleCollision: se destruye al tocar suelo, pared o techo (capa Entity choca con Ground).
## Caja de mundo 0,0001 u desplazada 0,055·2,75 u hacia arriba.
## Gráfico: raíz escala 2,75 que gira con HammerSwing (derecha) / HammerSwingL (izquierda) a velocidad 2.

const U := 32.0
const DT := 1.0 / 60.0
const G := 9.81 * 5.5
const FALLSPEED := 26.0
const BOX_DY := 0.055 * 2.75 * U

var dir := 1
var up := false
var speed := 6.0
var terminal := -7.99
var vy := 0.0
var _spr := Sprite2D.new()
var _vp: SubViewport
var _mi: MeshInstance3D
var _swing := {}
var _anim_t := 0.0


func _ready() -> void:
	add_to_group("hammers")
	if up:
		speed = 2.0
		terminal = -11.0
	vy = -speed  # Start: velocity = (speed·dir, −speed)
	_spr.centered = true
	var d = PortModAssets.json("mmim_hammer_mesh.json") if PortModAssets.available() else null
	if d != null:
		_swing = d.swing
		var r := 0.0
		for v in d.v:
			r = maxf(r, Vector2(v[0], v[1]).length())
		var px := int(ceil(r * 2.0 * U)) + 4
		_vp = SubViewport.new()
		_vp.size = Vector2i(px, px)
		_vp.transparent_bg = true
		_vp.own_world_3d = true
		_vp.render_target_update_mode = SubViewport.UPDATE_ALWAYS
		add_child(_vp)
		var mat := StandardMaterial3D.new()
		mat.albedo_texture = PortModAssets.tex("mmim_hammer_tex.png")
		mat.texture_filter = BaseMaterial3D.TEXTURE_FILTER_NEAREST
		mat.cull_mode = BaseMaterial3D.CULL_DISABLED
		_mi = MeshInstance3D.new()
		var flip := []
		for v in d.v:
			flip.append([v[0], v[1], -v[2]])  # Unity (mano izquierda) → Godot
		_mi.mesh = PortMarioView._mod_arrays(d, flip)
		_mi.material_override = mat
		_vp.add_child(_mi)
		var cam := Camera3D.new()
		cam.projection = Camera3D.PROJECTION_ORTHOGONAL
		cam.size = px / U
		cam.position = Vector3(0, 0, 5)
		_vp.add_child(cam)
		var l := DirectionalLight3D.new()
		l.rotation_degrees = Vector3(-30, 20, 0)
		_vp.add_child(l)
		var env := WorldEnvironment.new()
		env.environment = Environment.new()
		env.environment.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
		env.environment.ambient_light_color = Color.WHITE
		env.environment.ambient_light_energy = 0.6
		_vp.add_child(env)
		_spr.texture = _vp.get_texture()
		_pose()
	add_child(_spr)


func _pose() -> void:
	if not _mi:
		return
	# Animator `Hammer`: estado "Left" (HammerSwingL) si sale a la izquierda; si no "Right" (HammerSwing).
	var clip: Array = _swing.get("HammerSwingL" if dir < 0 else "HammerSwing", [])
	if clip.is_empty():
		return
	var e: Array = clip[int(_anim_t * 60.0) % clip.size()]
	# Euler de Unity (orden Z, X, Y): R = Ry·Rx·Rz.
	var ru := Basis(Vector3.UP, deg_to_rad(e[1])) * Basis(Vector3.RIGHT, deg_to_rad(e[0])) * Basis(Vector3.BACK, deg_to_rad(e[2]))
	_mi.transform = PortHammer._flip(Transform3D(ru, Vector3.ZERO))


func _physics_process(_delta: float) -> void:
	# FixedUpdate de FireballMover y luego el paso de Rigidbody2D (gravedad, después posición).
	vy = maxf(vy, -terminal)
	terminal += FALLSPEED * DT
	vy -= G * DT
	position += Vector2(dir * speed, -vy) * U * DT
	_anim_t = fmod(_anim_t + 2.0 * DT, 1.0)
	_pose()
	if _solid(global_position + Vector2(0, -BOX_DY)):
		queue_free()
		return
	var me := Rect2(global_position.x - 6.0, global_position.y - 6.0 - BOX_DY, 12.0, 12.0)
	for e in get_tree().get_nodes_in_group("enemies"):
		if not (e is PortWalker) or not e.active or e.mode == PortWalker.Mode.DEAD:
			continue
		if me.intersects(Rect2(e.global_position.x - 7.0, e.global_position.y - 16.0, 14.0, 16.0)):
			var w := get_parent()
			if w and w.has_method("add_score"):
				w.add_score(200, e.global_position + Vector2(-8, -36))
			PortSound.se("SE_EMY_KAME_HIT_1")
			e.knock_out(dir, false)
	var cam := get_viewport().get_camera_2d()
	if global_position.y > 800.0 or (cam and cam.has_method("ds_left") \
			and (global_position.x < cam.ds_left() - 24.0 or global_position.x > cam.ds_left() + 280.0)):
		queue_free()


func _solid(p: Vector2) -> bool:
	var q := PhysicsPointQueryParameters2D.new()
	q.position = p
	q.collision_mask = 1
	for hit in get_world_2d().direct_space_state.intersect_point(q, 4):
		var c = hit.collider
		# La capa Entity del MMIM no choca con Semisolids: se ignoran las plataformas de un solo sentido.
		if c is CollisionObject2D:
			var owner_id: int = c.shape_find_owner(hit.shape)
			if owner_id >= 0 and c.is_shape_owner_one_way_collision_enabled(owner_id):
				continue
		return true
	return false


## Cambio de mano (Unity → Godot): S·M·S con S = diag(1, 1, −1).
static func _flip(m: Transform3D) -> Transform3D:
	var S := Basis(Vector3(1, 0, 0), Vector3(0, 1, 0), Vector3(0, 0, -1))
	return Transform3D(S * m.basis * S, Vector3(m.origin.x, m.origin.y, -m.origin.z))
