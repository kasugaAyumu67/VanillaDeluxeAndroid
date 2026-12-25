class_name PortToadHouse
extends Node2D
## Casas Toad (cursos I01-I04): sprite 301 = Toad y el juego de la casa (tipo en el byte 2 de sus
## datos: 0 verde (I01), 2 roja = ruleta de objetos (I02), 3 amarilla = Mega (I03), 4 azul (I04));
## sprite 302 = bloques de la casa (índice en el byte 2).
##
## MEDIDO (melonDS, casa verde del 1-3, capturas cada 4-6 f):
## - 6 bloques rojos (302) en fila cada 32 px; a los ~170 f salen de Toad las 6 cartas
##   (1UP ×3, 1UP «×3», «×2» y Bowser) y se quedan 40 px encima de su bloque (carta 32×32 centrada);
## - una a una (cada ~10 f) bajan a su bloque, que pasa a bloque «?»; luego los bloques se juntan en
##   el centro (~24 f), se quedan juntos (~30 f) y se vuelven a separar (~24 f): se barajan;
## - al golpear uno sale la carta encima y el bloque queda rojo. «×2» dobla lo ganado y Bowser acaba.
## Gráficos: obj/I_minigame_block_ncg.bin y obj/I_minigame_item_ncg.bin (8 bpp) con la paleta 256
## de BG_ncl/d_2d_A_J_jyotyu_ncl.bin (huecos 0 y 1, hallados comparando colores con la captura):
## carta = tiles 16-31 (hueco 1; la de Bowser hueco 0), 1UP = tiles 0-15 (2 px más arriba),
## «×3» = tiles 32-33 16×8 (hueco 0, en +8,+22), «×2» = tiles 34-41 32×16 (+1,+7), Bowser = 42-57.
## Bloque rojo = I_minigame_block tiles 4-7 (hueco 0).
## APROXIMADO: el orden de las cartas (al azar), las curvas del vuelo, cómo se dan las vidas al final
## y la casa azul (fondos), sin medir.

const BLK := "/obj/I_minigame_block_ncg.bin"
const ITM := "/obj/I_minigame_item_ncg.bin"
const PAL := "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin"
const T_CARDS := 170
const CARD_GAP := 8
const CARD_FLY := 30
const T_HOLD := 13   # MEDIDO por sonido: la 1.ª carta entra en su bloque a los 265 f
const DROP_GAP := 16   # MEDIDO: SE_OBJ_CARD_SET cada 16 f
const DROP := 12
const GATHER := 24
const TOGETHER := 30

var type := 0
var world: Node
var _t := 0
var _blocks: Array = []      # HouseBlock por índice
var _cards: Array = []       # "1up", "1up3", "x2", "bowser"
var _card_nodes: Array = []
var _phase := "wait"
var _won := 0
var _ended := false
var _toad: PortNitroSprite
var _done_t := -1


static func obj8(ncg: PackedByteArray, pal: PackedByteArray, tile0: int, w: int, h: int) -> ImageTexture:
	var img := Image.create(w, h, false, Image.FORMAT_RGBA8)
	var tw := w / 8
	for t in tw * (h / 8):
		for y in 8:
			for x in 8:
				var o := (tile0 + t) * 64 + y * 8 + x
				if o >= ncg.size():
					continue
				var v := ncg[o]
				if v == 0:
					continue
				var c := pal[v * 2] | (pal[v * 2 + 1] << 8)
				img.set_pixel((t % tw) * 8 + x, (t / tw) * 8 + y, Color8((c & 31) * 255 / 31, ((c >> 5) & 31) * 255 / 31, ((c >> 10) & 31) * 255 / 31))
	return ImageTexture.create_from_image(img)


static func _pal(slot: int) -> PackedByteArray:
	var p := NdsRom.lz77(RomStore.get_file(PAL))
	return p.slice(slot * 512, slot * 512 + 512)


func _ready() -> void:
	var m := RomStore.get_model("/enemy/kinoji.nsbmd")
	if m:
		_toad = PortNitroSprite.new()
		_toad.setup(m, RomStore.get_anim("/enemy/kinoji.nsbca"))
		_toad.play("wait")
		_toad.yaw = -PI / 2.0 - 0.45   # mirando hacia Mario (a la izquierda)
		add_child(_toad)
	await get_tree().physics_frame
	for b in get_tree().get_nodes_in_group("house_blocks"):
		_blocks.append(b)
	_blocks.sort_custom(func(a, b): return a.index < b.index)
	match type:
		0: _setup_green()
		2, 3: _setup_item_block()
		4: _setup_blue()


# --- Casa verde --------------------------------------------------------------------------------
func _setup_green() -> void:
	_cards = ["1up", "1up", "1up", "1up3", "x2", "bowser"]
	_cards.shuffle()
	var ncg := NdsRom.lz77(RomStore.get_file(ITM))
	var p0 := _pal(0)
	var p1 := _pal(1)
	for i in _blocks.size():
		var b = _blocks[i]
		b.house = self
		b.hittable = false
		var k: String = _cards[i] if i < _cards.size() else "1up"
		var c := Node2D.new()
		var bg := Sprite2D.new()
		bg.centered = false
		bg.texture = obj8(ncg, p0 if k == "bowser" else p1, 16, 32, 32)
		c.add_child(bg)
		match k:
			"1up", "1up3":
				var mu := Sprite2D.new()
				mu.centered = false
				mu.texture = obj8(ncg, p1, 0, 32, 32)
				mu.position = Vector2(0, -2)
				c.add_child(mu)
				if k == "1up3":
					var l := Sprite2D.new()
					l.centered = false
					l.texture = obj8(ncg, p0, 32, 16, 8)
					l.position = Vector2(8, 22)
					c.add_child(l)
			"x2":
				var l2 := Sprite2D.new()
				l2.centered = false
				l2.texture = obj8(ncg, p1, 34, 32, 16)
				l2.position = Vector2(1, 7)
				c.add_child(l2)
			"bowser":
				var f := Sprite2D.new()
				f.centered = false
				f.texture = obj8(ncg, p1, 42, 32, 32)
				c.add_child(f)
		c.visible = false
		c.z_index = 3
		get_parent().add_child(c)
		_card_nodes.append(c)


func _card_slot(i: int) -> Vector2:
	return (_blocks[i] as Node2D).position + Vector2(-8, -40)


func _physics_process(_d: float) -> void:
	_t += 1
	# MEDIDO (sehook): a los 141 f Toad agita la varita (SE_OBJ_STICK); en las casas de objeto
	# también SE_OBJ_BLOCK_SET al salir el panel.
	if _t == 141:
		PortSound.se("SE_OBJ_STICK")
		if type in [2, 3]:
			PortSound.se("SE_OBJ_BLOCK_SET")
	# MEDIDO (capturas de las cuatro casas): arriba se ven las monedas y el reloj, que baja.
	if type == 0:
		_green_step()
	elif type in [2, 3]:
		_item_step()
	if type != 0:
		_check_door()
	_dialog_input()
	if _done_t >= 0:
		_done_t += 1
		if _done_t == 60:
			_award()
		if _done_t == 60 + 10 * maxi(_won, 1) + 60:
			_exit()


## Puerta de salida de las casas de objeto y la azul (la verde no tiene: acaba sola).
## MEDIDO (I02_1): la puerta es la segunda entrada (272, 480); se entra pulsando arriba con Mario
## en el suelo entre x 272 y 303; anda a x 288. Modelo /enemy/W_tobira (ver PortDoor).
var _leaving := false
func _check_door() -> void:
	# MEDIDO: a los 116 f la puerta aún no abre; a los ~450 sí. Se permite desde que Toad agita la varita.
	if _leaving or world == null or world.data.entrances.size() < 2 or _t < 141:
		return
	var m: PortMario = world.mario
	if m == null or not m.is_on_floor() or m.state != PortMario.State.NORMAL:
		return
	var e: Dictionary = world.data.entrances[1]
	var p := m.global_position
	if Input.is_action_just_pressed("move_up") and p.x >= e.pos.x and p.x < e.pos.x + 32.0 and absf(p.y - (e.pos.y + 16.0)) < 2.0:
		_leaving = true
		world.enter_door(Vector2(e.pos.x + 16.0, e.pos.y + 16.0), "W_tobira", func(): _door_out())


func _door_out() -> void:
	world.wipe.visible = true
	await world.wipe.run(true)
	_exit()


func _green_step() -> void:
	var n := _card_nodes.size()
	var fly0 := T_CARDS
	var drop0 := T_CARDS + (n - 1) * CARD_GAP + CARD_FLY + T_HOLD
	var mix0 := drop0 + (n - 1) * DROP_GAP + DROP + 20   # MEDIDO: barajar 20 f tras la última
	for i in n:
		var c: Node2D = _card_nodes[i]
		var a := _t - (fly0 + i * CARD_GAP)
		if _phase == "wait" or _phase == "show":
			if a >= 0 and a <= CARD_FLY:
				c.visible = true
				var k := float(a) / CARD_FLY
				var from := position + Vector2(-16, -40)
				c.position = from.lerp(_card_slot(i), k) + Vector2(0, -sin(k * PI) * 24.0)
			var dd := _t - (drop0 + i * DROP_GAP)
			if dd >= 0 and dd <= DROP and c.visible and i < _blocks.size():
				c.position = _card_slot(i).lerp(_card_slot(i) + Vector2(0, 40), float(dd) / DROP)
				if dd == DROP:
					PortSound.se("SE_OBJ_CARD_SET")
					c.visible = false
					(_blocks[i] as HouseBlock).set_question()
	if _t == fly0:
		_phase = "show"
	if _t >= mix0 and _phase == "show":
		_phase = "mix"
		PortSound.se("SE_OBJ_BLOCK_SHUFFLE")
	if _phase == "mix":
		var m := _t - mix0
		var cx := 0.0
		for b in _blocks:
			cx += (b as Node2D).position.x
		cx /= maxf(1.0, _blocks.size())
		for b in _blocks:
			var hb := b as HouseBlock
			var k := 0.0
			if m < GATHER:
				k = float(m) / GATHER
			elif m < GATHER + TOGETHER:
				k = 1.0
			else:
				k = 1.0 - clampf(float(m - GATHER - TOGETHER) / GATHER, 0.0, 1.0)
			hb.position.x = lerpf(hb.home.x, cx, k)
		if m == 48:
			PortSound.se("SE_OBJ_BLOCK_SET")   # MEDIDO: 48 f después de empezar a barajar
		if m == GATHER + TOGETHER:
			# barajadas: cada bloque se queda con otra carta (como las nuestras están boca abajo)
			var order := range(_cards.size())
			order.shuffle()
			var nc := []
			var nn := []
			for o in order:
				nc.append(_cards[o])
				nn.append(_card_nodes[o])
			_cards = nc
			_card_nodes = nn
		if m >= GATHER * 2 + TOGETHER:
			_phase = "play"
			for b in _blocks:
				(b as HouseBlock).hittable = true


func block_hit(b: PortBlock) -> void:
	if type != 0:
		_item_hit(b)
		return
	if _ended:
		return
	var i := _blocks.find(b)
	if i < 0 or i >= _cards.size():
		return
	var c: Node2D = _card_nodes[i]
	c.position = _card_slot(i)
	c.visible = true
	PortEffect.sparkle(get_parent(), b.position + Vector2(8, -8))
	match _cards[i]:
		"1up": _won += 1
		"1up3": _won += 3
		"x2": _won *= 2
		"bowser":
			PortSound.se("SE_SYS_INCORRECT")
			_finish()
			return
	PortSound.se("SE_SYS_CORRECT")
	var left := 0
	for j in _blocks.size():
		if not (_blocks[j] as PortBlock).used and j < _cards.size() and _cards[j] != "bowser":
			left += 1
	if left == 0:
		_finish()


func _finish() -> void:
	_ended = true
	for b in _blocks:
		(b as HouseBlock).hittable = false
	_done_t = 0


func _award() -> void:
	for k in _won:
		get_tree().create_timer(k * 10.0 / 60.0).timeout.connect(func():
			PortSound.se("SE_SYS_ONE_UP")
			var W = load("res://scripts/port/world_1_1.gd")
			W.lives = mini(W.lives + 1, 99)
			if world and world.has_method("_update_hud"):
				world._update_hud())


# --- Casas de objeto: I02 (tipo 2, ruleta de objetos) e I03 (tipo 3, champiñón Mega) -----------
## NSMB-Code-Reference (Game::ToadHouses): 1 = Item (casilla roja, I02), 2 = MegaMushroom
## (casilla amarilla, I03). MEDIDO en melonDS (objs y OAM):
## - A los 142 f de empezar sale el panel de Toad (Toad + (-24,-32)) y vuela en arco 32 f hasta
##   (384,56; 432) (x a 2,5 px/f; sube ~46 px sobre la recta).
## - I02: panel azul de 64×64 (W_kinoko tiles 144) con el objeto (32×32): champiñón (0) hasta
##   los 238 f y luego champiñón, flor (80), caparazón azul (96), minichampiñón (112) cada 9 f
##   (ver _panel_item). I03: «?» de oro girando (tiles 272, 336, 400, 464: 12, 8, 8, 8 f).
## - Al golpearlo el panel pasa a rojo (208) y sale una tarjeta (tiles 16, 64×64) con el objeto,
##   que sube 64 px (~18 f), espera hasta los 134 f y se va volando a la derecha (1,625 px/f,
##   sube a 6,7 px/f con gravedad 0,625) hacia la reserva; la reserva se llena cuando sale.
## - La casa no se acaba sola: se sale por la puerta (ver _check_door).
## Paleta: I_enemy_ncl.bin hueco 3 (hallada comparando colores con la captura).
const KIN := "/obj/W_kinoko_ncg.bin"
const KIN_PAL := "/obj/I_enemy_ncl.bin"
const T_PANEL := 142
const PANEL_FLY := 32
const PANEL_AT := Vector2(384.5625, 432.0)
const ITEM_TILES := {"mushroom": 0, "flower": 80, "shell": 96, "mini": 112, "mega": 128}
const ROULETTE := ["mushroom", "flower", "shell", "mini"]
const SPIN := [[272, 12], [336, 8], [400, 8], [464, 8]]
var _panel_spr: Sprite2D
var _panel_icon: Sprite2D
var _panel: PortBlock
var _panel_t := -1
var _card: Node2D
var _card_t := -1
var _card_v := Vector2.ZERO
var _item := ""
var _last_item := ""
var _card_wait := -1


static func kin_tex(tile: int, size: int) -> Texture2D:
	return RomStore.get_obj_sprite(KIN, tile, size / 8, size / 8, KIN_PAL, 3)


func _setup_item_block() -> void:
	_panel_spr = Sprite2D.new()
	_panel_spr.texture = kin_tex(144 if type == 2 else 272, 64)
	_panel_spr.visible = false
	_panel_spr.z_index = 2
	_panel_icon = Sprite2D.new()
	_panel_icon.texture = kin_tex(0, 32)
	_panel_icon.visible = type == 2
	_panel_spr.add_child(_panel_icon)
	get_parent().add_child.call_deferred(_panel_spr)


## Objeto que se ve ahora en el panel (ruleta) o el Mega.
func _panel_item() -> String:
	if type == 3:
		return "mega"
	# MEDIDO (sehook): SE_OBJ_ITEM_SLOT en cada cambio, el primero a los 238 f de empezar y luego
	# cada 9 f exactos.
	var t := _t - (238 - 9)
	if t < 0:
		return "mushroom"
	return ROULETTE[(t / 9) % 4]


func _item_step() -> void:
	if _panel_spr == null:
		return
	if _panel_t < 0 and _t >= T_PANEL:
		_panel_t = 0
		_panel_spr.visible = true
	if _panel_t >= 0:
		_panel_t += 1
		var start := position + Vector2(-24, -32)
		if _panel_t <= PANEL_FLY:
			var k := float(_panel_t) / PANEL_FLY
			_panel_spr.position = start.lerp(PANEL_AT, k) - Vector2(0, 4.0 * 46.0 * k * (1.0 - k))
		elif _panel == null:
			_panel_spr.position = PANEL_AT
			var tex := PortPlatUtil.block_textures(get_parent())
			var hb := HouseBlock.new()
			hb.house = self
			hb.hittable = true
			hb.item_panel = true
			hb.setup(PortBlock.Kind.QUESTION, "mega", tex)
			hb.scale = Vector2(2, 2)
			hb.position = PANEL_AT - Vector2(16, 16)
			get_parent().add_child(hb)
			_panel = hb
		if _item == "":
			if type == 2:
				var it := _panel_item()
				if it != _last_item:
					if _last_item != "":
						PortSound.se("SE_OBJ_ITEM_SLOT")   # MEDIDO: cada cambio de la ruleta
					_last_item = it
				_panel_icon.texture = kin_tex(ITEM_TILES[it], 32)
			else:
				var t := (_panel_t + 6) % 36   # empieza a mitad del primer giro (medido)
				var acc := 0
				for f in SPIN:
					acc += f[1]
					if t < acc:
						_panel_spr.texture = kin_tex(f[0], 64)
						break
	if _card_wait > 0:
		_card_wait -= 1
		if _card_wait == 0:
			_spawn_card()
	if _card_t >= 0:
		_card_t += 1
		if _card_t <= 18:
			var k := float(_card_t) / 18.0
			_card.position = PANEL_AT - Vector2(0, 64.0 * (1.0 - (1.0 - k) * (1.0 - k)))
		elif _card_t >= 134:
			if _card_t == 134:
				_card_v = Vector2(1.625, -6.7)
			_card_v.y = minf(_card_v.y + 0.625, 10.0)
			_card.position += _card_v
			_card.rotation += deg_to_rad(6.0)
			if _card_t == 134 + 36:
				_give_reserve()
				return


func _item_hit(_b: PortBlock) -> void:
	if _item != "" or _panel_t <= PANEL_FLY:
		return
	_item = _panel_item()
	_panel_spr.texture = kin_tex(208, 64)
	_panel_icon.visible = false
	_card_wait = 14   # MEDIDO: la tarjeta (y SE_OBJ_ITEM_APPEAR) sale 14 f después del golpe


func _spawn_card() -> void:
	_card = Node2D.new()
	_card.z_index = 3
	var c := Sprite2D.new()
	c.texture = kin_tex(16, 64)
	_card.add_child(c)
	var ic := Sprite2D.new()
	ic.texture = kin_tex(ITEM_TILES[_item], 32)
	_card.add_child(ic)
	_card.position = PANEL_AT
	get_parent().add_child(_card)
	_card_t = 0
	PortSound.se("SE_OBJ_ITEM_APPEAR")


func _give_reserve() -> void:
	var W = load("res://scripts/port/world_1_1.gd")
	W.reserve = _item
	PortSound.se("SE_SYS_STOCK_ITEM")
	if world and world.has_method("_update_hud"):
		world._update_hud()
	if _card:
		_card.queue_free()
		_card = null
	_card_t = -1


# --- Casa azul (APROXIMADO): cada bloque pone un fondo de la pantalla de abajo -------------------
func _setup_blue() -> void:
	for b in _blocks:
		b.house = self
		b.hittable = true
		(b as HouseBlock).set_question()


## MEDIDO (melonDS, I04_1): cada bloque es un fondo de la pantalla de abajo que cuesta 20 Monedas
## Estrella; al golpearlo sale el cuadro de mensajes (game.bmg 13 «Do you want to spend 20 Star
## Coins?», o 14 «You don't have enough…» con el botón A). APROXIMADO: el dibujo de los bloques
## (en el original son cuadros con el fondo y el precio; la captura del emulador sale corrupta).
const BLUE_COST := 20
var _dialog: MapDialog
var _dialog_block: HouseBlock


func blue_hit(b: HouseBlock) -> void:
	var game := get_node_or_null("/root/PortGame")
	var have := 0
	if game and game.slot >= 0:
		var sv: Dictionary = game.saves[game.slot]
		have = int(sv.get("star_coins", 0)) - int(sv.get("star_spent", 0))
	var enough := have >= BLUE_COST
	_dialog_block = b
	_dialog = MapDialog.new()
	_dialog.setup(MapDialog.bmg("/script/game.bmg", 13 if enough else 14, BLUE_COST),
		[MapDialog.message(0), MapDialog.message(1)] if enough else [])
	if not enough:
		_dialog._a_icon = true
	var layer := CanvasLayer.new()
	layer.layer = 20
	add_child(layer)
	if PortCamera.GAME_SIZE.x > 256.0:
		_dialog.position = (PortCamera.GAME_SIZE - Vector2(256, 192)) / 2.0
		_dialog.wii = PortWiiAssets.available()
	layer.add_child(_dialog)
	world.mario.set_physics_process(false)
	_dialog.closed.connect(func(choice: int):
		world.mario.set_physics_process(true)
		layer.queue_free()
		_dialog = null
		if enough and choice == 0 and game and game.slot >= 0:
			var sv: Dictionary = game.saves[game.slot]
			sv["star_spent"] = int(sv.get("star_spent", 0)) + BLUE_COST
			sv["bottom_theme"] = b.index
			PortSound.se("SE_SYS_DECIDE")
		else:
			# no se compra: el bloque vuelve a estar disponible
			b.used = false
			b.set_question())


func _dialog_input() -> void:
	if _dialog == null:
		return
	for a in ["ui_left", "ui_right", "ui_accept", "ui_cancel"]:
		if Input.is_action_just_pressed(a):
			_dialog.input(a)
			return
	if Input.is_action_just_pressed("move_left"):
		_dialog.input("ui_left")
	elif Input.is_action_just_pressed("move_right"):
		_dialog.input("ui_right")
	elif Input.is_action_just_pressed("jump"):
		_dialog.input("ui_accept")


func _exit() -> void:
	var game := get_node_or_null("/root/PortGame")
	if game and game.slot >= 0:
		var s: Dictionary = game.saves[game.slot]
		var h: Array = s.get("houses_done", [])
		var n := int(s.get("map_node", -1))
		if n >= 0 and not h.has(n):
			h.append(n)
		s["houses_done"] = h
		var W = load("res://scripts/port/world_1_1.gd")
		s["lives"] = W.lives
		s["score"] = W.score
	if game and game.slot >= 0 and ResourceLoader.exists("res://scenes/port/world_map.tscn"):
		get_tree().change_scene_to_file("res://scenes/port/world_map.tscn")


## Bloque de la casa (sprite 302): rojo hasta que la carta entra; luego «?»; al golpearlo, rojo.
class HouseBlock extends PortBlock:
	var house: PortToadHouse
	var index := 0
	var hittable := false
	var item_panel := false   # bloque invisible bajo el panel de las casas de objeto
	var home := Vector2.ZERO
	var _red: Texture2D
	var _q: Texture2D

	func _ready() -> void:
		super._ready()
		home = position
		add_to_group("house_blocks")
		var ncg := NdsRom.lz77(RomStore.get_file(BLK))
		_red = PortToadHouse.obj8(ncg, PortToadHouse._pal(0), 4, 16, 16)
		_q = PortToadHouse.obj8(ncg, PortToadHouse._pal(0), 0, 16, 16)   # «?» amarillo (tiles 0-3)
		if item_panel:
			_sprite.visible = false
		elif not hittable:
			_sprite.texture = _red
			used = true   # sin animación de «?» hasta que se le meta la carta

	func set_question() -> void:
		used = false
		_sprite.texture = _q

	func _process(delta: float) -> void:
		if used:
			if _bump > 0.0:
				_bump = maxf(0.0, _bump - delta)
				_sprite.position.y = -sin((1.0 - _bump / 0.15) * PI) * 5.0
			return
		if _bump > 0.0:
			_bump = maxf(0.0, _bump - delta)
			_sprite.position.y = -sin((1.0 - _bump / 0.15) * PI) * 5.0

	func hit_from_below(player: PortMario) -> void:
		if used or not hittable or house == null:
			return
		_bump = 0.15
		PortSound.se("SE_PLY_HIT_BLOCK")
		used = true
		if item_panel:
			house._item_hit(self)
			return
		_sprite.texture = _red
		if house.type == 4:
			house.blue_hit(self)
		else:
			house.block_hit(self)

	func hit_from_above(_player: PortMario) -> void:
		pass
