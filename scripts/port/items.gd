class_name PortItem
extends CharacterBody2D
## Superchampiñón que sale de un bloque y camina. Sprite original del ROM
## (`obj/I_item_ncg.bin`, tiles 0-15, paleta 0 del tileset común).

const F := 60.0
var kind := "mushroom"
var dir := 1
# Medido (partida con champiñón): aparece 14 fotogramas después del golpe, sale del bloque
# subiendo 0,3125 px/f durante 16 px y luego anda a 1 px/f con gravedad 0,1875 (máx. 4).
const APPEAR_DELAY := 14
const EMERGE_SPEED := 0.3125
const WALK := 1.0
const GRAVITY := 0.1875
const STAR_VX := 1.5
const STAR_HOP := 4.0
var _wait := APPEAR_DELAY
## Megachampiñón (medido, partida 4): aparece encima del bloque 14 fotogramas después del golpe,
## espera 102 fotogramas y luego va dando saltitos a 1 px/f (vy 2,0 al tocar suelo, gravedad 0,1875).
const MEGA_HOLD := 102
const MEGA_HOP := 2.0
var _hold := MEGA_HOLD
var _mega_taken := false
var _first_hop := true
var _emerge_left := 16.0
var _vis: Node2D
var _area := Area2D.new()
## Objeto soltado desde la reserva: cae desde arriba de la pantalla, sin salir de un bloque.
var dropped := false
## Caída desde el almacén como MovingPowerup del MMIM (base MvL 1.7): durante 1 s sigue al jugador
## (x del jugador, y = centro de cámara + size·0,6 u hacia arriba, size 2,8 o 3,8 si vuela) y parpadea
## (visible si contador·4 mód 2 > 1); después cae con su física.
var follow: Node2D = null
var _follow_t := 0.0


func _ready() -> void:
	visible = false
	z_index = -1  # sale por detrás del bloque
	collision_layer = 0
	collision_mask = 1
	var cs := CollisionShape2D.new()
	var r := RectangleShape2D.new()
	r.size = Vector2(12, 14)
	cs.shape = r
	cs.position = Vector2(0, -7)
	add_child(cs)
	_area.collision_layer = 0
	_area.collision_mask = 2
	var acs := CollisionShape2D.new()
	acs.shape = r
	acs.position = Vector2(0, -7)
	_area.add_child(acs)
	add_child(_area)
	_area.body_entered.connect(_on_body)
	if kind == "mega":
		# Megachampiñón: modelo 3D original `enemy/obj_big_kinoko` con su animación.
		var m := RomStore.get_model("/enemy/obj_big_kinoko.nsbmd")
		if m:
			var v := PortNitroSprite.new()
			v.setup(m, null, 26.0)
			v.yaw = 0.0
			add_child(v)
	elif kind == "flower":
		# Flor de fuego: `obj/I_item_ncg.bin` teselas 20-23 (16×16), paleta 1 del tileset común.
		var fs := Sprite2D.new()
		fs.texture = RomStore.get_obj_sprite("/obj/I_item_ncg.bin", 20, 2, 2, "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin", 1)
		fs.position = Vector2(0, -8)
		add_child(fs)
	elif kind == "star":
		# Superestrella: `obj/I_item_ncg.bin` teselas 16-19 (16×16), paleta 1 del tileset común.
		var st := Sprite2D.new()
		st.texture = RomStore.get_obj_sprite("/obj/I_item_ncg.bin", 16, 2, 2, "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin", 1)
		st.position = Vector2(0, -8)
		add_child(st)
	elif kind == "shell":
		# Caparazón azul: sprite `Shell` de la hoja de objetos de Mario vs Luigi.
		var ss := Sprite2D.new()
		ss.texture = PortModAssets.tex("blue_shell_item.png")
		ss.position = Vector2(0, -8)
		add_child(ss)
	elif kind == "mini" or kind == "hammer" or kind == "propeller":
		_leaf_spr = Sprite2D.new()
		var nm: String = {"mini": "mini_mushroom.png", "hammer": "hammer_suit.png", "propeller": "propeller_0.png"}[kind]
		_leaf_spr.texture = PortModAssets.tex(nm)
		_leaf_spr.position = Vector2(0, -8)
		add_child(_leaf_spr)
	elif kind == "ice" or kind == "leaf":
		# Flor de hielo (Mario vs Luigi) y Super Hoja (MMIM): gráficos de la copia del jugador.
		_leaf_spr = Sprite2D.new()
		_leaf_spr.texture = PortModAssets.tex("ice_flower.png" if kind == "ice" else "leaffall_1.png")
		_leaf_spr.position = Vector2(0, -8 if kind == "ice" else -9)
		add_child(_leaf_spr)
	else:
		var spr := Sprite2D.new()
		# Champiñón 1UP: mismo gráfico con la paleta 1 (comprobado en la OAM del original).
		spr.texture = RomStore.get_obj_sprite("/obj/I_item_ncg.bin", 0, 4, 4, "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin", 1 if kind == "1up" else 0)
		spr.position = Vector2(0, -8)
		add_child(spr)


var _leaf_spr: Sprite2D
var _leaf_t := 0
var _leaf_x0 := NAN


func _physics_process(_delta: float) -> void:
	if kind == "leaf" and (dropped or (_wait == 0 and _emerge_left <= 0.0)):
		_leaf_fall()
		return
	if follow and is_instance_valid(follow):
		_wait = 0
		_emerge_left = 0.0
		z_index = 1
		var cam := get_viewport().get_camera_2d()
		var size_u := 3.8 if follow.get("prop_flying") else 2.8
		var cy: float = cam.get_screen_center_position().y if cam else follow.global_position.y - 96.0
		global_position = Vector2(follow.global_position.x, cy - size_u * 0.6 * 32.0)
		visible = fmod(_follow_t * 4.0, 2.0) > 1.0
		_follow_t -= 1.0 / 60.0
		if _follow_t < 0.0:
			follow = null
			visible = true
			velocity = Vector2.ZERO
		return
	if dropped:
		_wait = 0
		_emerge_left = 0.0
		visible = true
		z_index = 1
		velocity.x = 0.0
		velocity.y = minf(velocity.y + GRAVITY * F, 2.0 * F)
		move_and_slide()
		if is_on_floor():
			dropped = false
		return
	if _wait > 0:
		_wait -= 1
		visible = _wait == 0
		if _wait == 0:
			if kind == "mega":
				_emerge_left = 0.0
				z_index = 0
			else:
				position.y += 16.0  # empieza dentro del bloque
		return
	if _emerge_left > 0.0:
		var st := minf(EMERGE_SPEED, _emerge_left)
		position.y -= st
		_emerge_left -= st
		return
	z_index = 0  # ya fuera del bloque: delante del terreno y los arbustos (como el original)
	if kind == "flower" or kind == "ice":
		z_index = 0
		return  # medido: la flor se queda quieta encima del bloque
	if kind == "mega":
		if _hold > 0:
			_hold -= 1
			return
		velocity.x = dir * WALK * F
		var vy := velocity.y / F
		if is_on_floor() or _first_hop:
			vy = -MEGA_HOP
			_first_hop = false
		vy = minf(vy + GRAVITY, 4.0)
		velocity.y = vy * F
		move_and_slide()
		if is_on_wall():
			dir = -dir
		if PortActors.below_level(self):
			queue_free()
		return
	if kind == "star":
		# Superestrella: avanza y rebota en el suelo (valores provisionales, sin medir en el original:
		# 1,5 px/f y salto de 4 px/f con la gravedad medida del champiñón).
		velocity.x = dir * STAR_VX * F
		var svy := velocity.y / F
		if is_on_floor():
			svy = -STAR_HOP
		svy = minf(svy + GRAVITY, 4.0)
		velocity.y = svy * F
		move_and_slide()
		if is_on_wall():
			dir = -dir
		if is_on_ceiling():
			velocity.y = 0.0
		if PortActors.below_level(self):
			queue_free()
		return
	velocity.x = dir * WALK * F
	velocity.y = minf(velocity.y + GRAVITY * F, 4.0 * F)
	move_and_slide()
	if is_on_wall():
		dir = -dir
	if PortActors.below_level(self):
		queue_free()


func _on_body(body: Node) -> void:
	if body is PortMario and _wait == 0 and _emerge_left <= 0.0:
		var ws := get_parent()
		if (kind == "mushroom" and body.size == PortMario.Size.BIG) or (kind == "flower" and body.fire) \
				or (kind == "ice" and body.ice) or (kind == "leaf" and body.leaf) or (kind == "shell" and body.blue) \
				or (kind == "hammer" and body.hammer) or (kind == "propeller" and body.propeller) or (kind == "mini" and body.mini):
			# Ya tiene ese poder: el objeto va a la reserva (sigue dando sus 1000 puntos).
			if ws and "reserve" in ws:
				ws.reserve = kind
				if kind == "mini" or kind == "hammer" or kind == "propeller":
					PortCatalog.sfx("reserva_guardar")
				else:
					PortSound.se("SE_SYS_STOCK_ITEM")
			if ws and ws.has_method("add_score"):
				ws.add_score(1000)
			queue_free()
			return
		if kind == "mega":
			# Medido (partida 4): el original registra el contacto un fotograma después.
			if _mega_taken:
				return
			_mega_taken = true
			await get_tree().physics_frame
			await get_tree().physics_frame
			if is_instance_valid(body):
				body.mega()
			queue_free()
			return
		elif kind == "star":
			body.star()  # 10 s de invencibilidad con la música BGM_MUTEKI
		elif kind == "ice" or kind == "leaf" or kind == "shell" or kind == "mini" or kind == "hammer" or kind == "propeller":
			body.get_power(kind)
		elif kind == "1up":
			var ww := get_parent()
			PortSound.se("SE_SYS_ONE_UP")
			if ww and ww.has_method("add_score"):
				ww.lives += 1
				var pp := PortScorePopup.new()
				pp.texture = PortScorePopup.glyph(-1)
				pp.position = (global_position + Vector2(-16, -36)).round()
				ww.add_child(pp)
			queue_free()
			return
		else:
			body.grow()
		# Medido: coger un champiñón da 1000 puntos (el Mega, al acabar de crecer).
		var w := get_parent()
		if kind != "mega" and kind != "1up" and w and w.has_method("add_score"):
			w.add_score(1000)
		queue_free()


## Super Hoja: cae despacio balanceándose de lado a lado (como en SMB3 / MMIM), atraviesa el terreno.
func _leaf_fall() -> void:
	visible = true
	z_index = 1
	dropped = false
	if is_nan(_leaf_x0):
		_leaf_x0 = position.x
	_leaf_t += 1
	var ph := _leaf_t / 64.0 * TAU
	position.x = _leaf_x0 + sin(ph) * 10.0
	position.y += 1.0
	if _leaf_spr:
		# Hoja de MMIM al estilo NSMB: fotograma según hacia dónde se balancea (izquierda, centro, derecha).
		var c := cos(ph)
		_leaf_spr.texture = PortModAssets.tex("leaffall_%d.png" % (1 if absf(c) < 0.4 else (0 if c < 0.0 else 2)))
	if PortActors.below_level(self):
		queue_free()
