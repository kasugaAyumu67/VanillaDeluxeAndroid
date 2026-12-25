class_name PortEnemy
extends PortWalker
## Base de los enemigos y jefes añadidos por número de sprite (Planta Piraña de tubería, Cheep Cheep,
## Dry Bones, Podoboo, Sushi, generador de tubería, Bowser Jr., Bowser).
##
## Hereda de PortWalker solo para que las bolas de fuego, el martillo, la bola de hielo, el caparazón
## de Mario y el coletazo (que buscan `PortWalker` en el grupo "enemies") los encuentren con la misma
## caja (±7 px, 16 px por encima del origen) y llamen a knock_out(). Toda la lógica es propia:
## no se llama a PortWalker._ready ni a su _physics_process.
##
## `mode` se usa solo como señal para esos proyectiles: Mode.WALK = se le puede dar; Mode.DEAD = no
## (muerto, escondido en la tubería o inmune, como el Dry Bones a la bola de fuego).
## El estado real de cada enemigo lo lleva `dead` y las variables de cada subclase.

var dead := false
## Caja de contacto con Mario (respecto al origen): x, y (arriba), ancho, alto.
var hit_box := Rect2(-7, -16, 14, 16)
## Se puede pisar (si no, tocarlo por arriba también hace daño).
var stompable := true
## Inmune a bolas de fuego/martillo/caparazón de Mario/coletazo (knock_out no hace nada salvo
## con `force`). La estrella y Mega Mario lo derriban igualmente.
var projectile_immune := false
## Aparece y desaparece con la cámara como los caminantes (54 px de margen al aparecer).
var uses_spawn_window := true
var view: PortNitroSprite
var _dead_t := 0
var _dead_v := Vector2.ZERO
var _touch := false


func _ready() -> void:
	collision_layer = 0
	collision_mask = 0
	process_physics_priority = 20  # después de Mario y de la cámara, como PortWalker
	add_to_group("enemies")
	_spawn_pos = position
	_spr.centered = true  # PortWalker lo usa al congelarse/derribarse; aquí no lleva textura
	_refresh_mode()
	_setup()


## Cada subclase crea aquí sus gráficos.
func _setup() -> void:
	pass


## Lógica de un fotograma (solo si está activo y vivo).
func _step() -> void:
	pass


func world() -> Node:
	return get_parent()


func mario() -> PortMario:
	var w := get_parent()
	var m = w.get("mario") if w else null
	return m if m and is_instance_valid(m) else null


func cam_left() -> float:
	var cam := get_viewport().get_camera_2d()
	return cam.ds_left() if cam and cam.has_method("ds_left") else -INF


func on_screen(margin := 0.0) -> bool:
	var l := cam_left()
	return global_position.x > l - margin and global_position.x < l + 256.0 + margin


func _refresh_mode() -> void:
	mode = Mode.DEAD if dead or projectile_immune or not _vulnerable() else Mode.WALK


## Las subclases dicen si ahora se le puede dar con proyectiles (p. ej. la Piraña fuera del tubo).
func _vulnerable() -> bool:
	return true


func _physics_process(_delta: float) -> void:
	if dead:
		_dead_step()
		return
	if not active:
		if not uses_spawn_window:
			active = true
		else:
			var l := cam_left()
			if global_position.x < l + 256.0 + 54.0 and global_position.x > l - 54.0:
				active = true
				var m := mario()
				if m:
					dir = 1 if m.global_position.x > global_position.x else -1
				_on_activate()
			return
	var m := mario()
	if m and m.pipe_frozen():
		return
	_moved_frame = Engine.get_physics_frames()
	_step()
	_refresh_mode()


func _on_activate() -> void:
	pass


## Choque con Mario (lo llama PortMario cada fotograma tras moverse).
func touch_test(m: PortMario) -> void:
	if dead or not active:
		return
	var h: float = m.height()
	var hw := 6.0 if m.size == PortMario.Size.BIG else 5.0
	if m.is_mega():
		hw = PortMario.MEGA_HALF_W
	var mr := Rect2(m.global_position.x - hw, m.global_position.y - h, hw * 2.0, h)
	var er := current_hit_box()
	if er.size.x <= 0.0:
		_touch = false
		return
	if mr.intersects(Rect2(er.position + global_position, er.size)):
		# Contacto nuevo, o Mario que sigue tocando pero ya cae desde arriba (pisotón).
		if not _touch or _is_stomp(m):
			_touch = true
			_mario_touch(m)
	else:
		_touch = false


func current_hit_box() -> Rect2:
	return hit_box


func _mario_touch(m: PortMario) -> void:
	if m.state == PortMario.State.DEAD or m.state == PortMario.State.GOAL:
		return
	if m.is_mega() or m.is_star():
		if _star_kill(m):
			return
	var stomp := _is_stomp(m)
	if m.is_pounding() and stomp and _pound(m):
		return
	if stomp and stompable:
		_stomped(m)
		return
	_hurt_mario(m)


## Estrella o Mega Mario: +200 y fuera (como PortWalker). Devuelve false si no le afecta.
func _is_stomp(m: PortMario) -> bool:
	var top := global_position.y + current_hit_box().position.y
	return m.velocity.y > 0.0 and m.global_position.y < top + 10.0


func _star_kill(m: PortMario) -> bool:
	_award(200)
	if m.is_mega():
		m.add_meter(1)
	defeat(1 if global_position.x > m.global_position.x else -1)
	return true


func _pound(m: PortMario) -> bool:
	_stomped(m)
	return true


func _stomped(m: PortMario) -> void:
	m.stomp_bounce()
	_award(m.stomp_points())
	defeat(0)


func _hurt_mario(m: PortMario) -> void:
	m.damage()


## Lo llaman los proyectiles de Mario, el caparazón, el coletazo y el golpe desde un bloque.
func knock_out(from_dir: int = 0, smoke := true) -> void:
	if dead or projectile_immune or not _vulnerable():
		return
	defeat(from_dir, smoke)


## Derribado: sale despedido girando y cae fuera de la pantalla (como PortWalker.knock_out).
func defeat(from_dir: int = 0, smoke := true) -> void:
	if dead:
		return
	dead = true
	_refresh_mode()
	var d := from_dir if from_dir != 0 else -dir
	if smoke and get_parent():
		PortEffect.smoke(get_parent(), global_position + Vector2(0, -8))
	_dead_v = Vector2(d * KNOCK_VX, KNOCK_VY)
	_dead_t = 0
	_on_defeat()


func _on_defeat() -> void:
	pass


func _dead_step() -> void:
	_dead_t += 1
	_dead_v.y += SHELL_G
	position += _dead_v
	if view:
		view.rotation += deg_to_rad(11.25) * signf(_dead_v.x if _dead_v.x != 0.0 else 1.0)
	if _dead_t > 90:
		queue_free()


## Modelo 3D del ROM como sprite (escala 1:1 salvo `scale_k`). Devuelve null si no carga.
func add_model(path: String, anim_path: String, first_anim: String, scale_k := 1.0, attach := [], grow := 0.0, feet_at_origin := false) -> PortNitroSprite:
	var mdl := RomStore.get_model(path)
	if mdl == null:
		push_warning("No se pudo cargar el modelo %s" % path)
		return null
	var v := PortNitroSprite.new()
	# feet_at_origin: el juego apoya el modelo por su origen (como el Koopa en PortNitroSprite).
	v.setup(mdl, RomStore.get_anim(anim_path) if anim_path != "" else null, 0.0, first_anim if feet_at_origin else "")
	if scale_k != 1.0:
		v.target_px *= scale_k
	if grow > 0.0:
		grow_view(v, grow)
	for a in attach:
		attach_model(v, a[0], a[1])
	if first_anim != "":
		v.play(first_anim)
	add_child(v)
	return v


## Agranda el encuadre del modelo `px` píxeles hacia arriba (para piezas unidas que sobresalen,
## como la cabeza del Dry Bones), manteniendo la escala.
static func grow_view(v: PortNitroSprite, px: float) -> void:
	var k := v.target_px / v._height
	v._height += px
	v.target_px = v._height * k


## Une otro modelo del ROM al hueso `bone` del modelo de la vista (antes de añadirla al árbol).
static func attach_model(v: PortNitroSprite, path: String, bone: String) -> Skeleton3D:
	var mdl := RomStore.get_model(path)
	if mdl == null or v._skel == null:
		return null
	var ba := BoneAttachment3D.new()
	ba.bone_name = bone
	v._skel.add_child(ba)
	var sk := mdl.build()
	ba.add_child(sk)
	return sk


## Fondo de la casilla bajo un punto (rayo contra el terreno), o INF si no hay.
func ground_below(p: Vector2, depth := 64.0) -> float:
	var q := PhysicsRayQueryParameters2D.create(p, p + Vector2(0, depth), 1)
	var r := get_world_2d().direct_space_state.intersect_ray(q)
	return r.position.y if r else INF


## Fin de un combate de jefe: fanfarria de jefe vencido (BGM_BOSS_CLEAR del ROM), Mario deja de
## responder y, tras `wait` fotogramas, el nivel acaba con la misma salida que la meta
## (cortina con la cabeza de Mario). APROXIMADO: sin la escena de Peach/Bowser Jr. del original.
static func finish_boss_level(w: Node, wait := 330) -> void:
	if w == null or w.get("finished"):
		return
	var m = w.get("mario")
	if m:
		m.input_enabled = false
		m.invulnerable = 999.0
		for a in ["move_left", "move_right", "jump", "run", "move_down", "move_up"]:
			Input.action_release(a)
	if w.get("sound"):
		w.sound.stop_bgm(false)
		w.sound.play_bgm("BGM_BOSS_CLEAR")
	for i in wait:
		await w.get_tree().physics_frame
		if not is_instance_valid(w):
			return
	w.finished = true
	if w.has_method("_end_level"):
		w._end_level()


func debug_state() -> String:
	return "%s@%s" % [get_script().get_global_name(), global_position.round()]
