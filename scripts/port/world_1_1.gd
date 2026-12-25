extends Node2D
## Escena del 1-1 construida en tiempo de ejecución a partir del ROM del jugador.

const TILE := 16
const SPRITE_GOOMBA := 148
const SPRITE_KOOPA := 149
const SPRITE_GOAL := 32
const SPRITE_STAR_COIN := 235   # número de moneda en el nibble bajo del byte 3
const SPRITE_MIDWAY := 132      # banderín de mitad de nivel
# 45, 117, 155, 198, 199 y 264 no se ven en el juego original (controladores invisibles).
const START_LIVES := 5

static var lives := START_LIVES
static var coins := 0
static var score := 0
static var checkpoint := Vector2.ZERO
static var star_coins := [false, false, false]
# Zona actual (1 = principal, 3 = sala de la tubería) y entrada por la que se llega (-1 = inicio).
static var area := 1
static var entry := -1
static var carry_time := -1.0
## Bloque ? volador del mapa en la casilla de este nivel (lo pone el mapa) y si ya se golpeó.
static var map_flying_block := false
static var map_flying_block_used := false
static var reload_reason := ""  # "pipe" al cambiar de zona (lo usan las pruebas de repetición)
static var carry_big := false
## Poder que Mario lleva al siguiente nivel o zona ("" ninguno; fire, ice, leaf, shell, hammer,
## propeller, mini). Se pierde al morir, como en el original.
static var carry_power := ""
## Nivel que se carga ("A01" = 1-1). Cualquier curso del ROM vale: la zona sale de `area`.
static var level := "A01"
## Si es false (benchmarks/herramientas) no se recarga la escena al morir o cambiar de zona.
static var allow_reload := true
signal reload_requested
var level_cfg := {}
# Tiempos de las tuberías medidos en el original (fotogramas a 60 Hz).
const PIPE_PAUSE := 3        # tras meterse del todo, antes de la cortina
const PIPE_BLACK := 37  # medido 39 en negro; 2 de ellos los gasta aquí la recarga de la escena       # pantalla negra antes de cambiar de zona
const PIPE_REVEAL_DELAY := 3 # al llegar, antes de descubrir la pantalla
const PIPE_EXIT_WAIT := 73   # al llegar, antes de que Mario empiece a salir

var data: Dictionary
var mario: PortMario
var camera := PortCamera.new()
var hud := PortHud.new()
var clear_text := PortClearText.new()
var time_left := 400.0
var finished := false
var _backgrounds: Array = []
var _midway_x := 0.0
var _midway_y := 0.0
var _midway_icon_t := -1
var _castle_flag: Node2D
var _goal_x := 0.0
var _goals: Array = []   # todas las metas de la zona
var _goal_secret := false   # meta tocada: salida secreta (bandera roja)
var _setting_secret := false
var _goal_ground := 0.0
var _goal_top := 0.0
var _level_bottom := 512.0
var _flag: PortNitroSprite
var wipe := PortPipeWipe.new()
var _in_pipe := false


func _ready() -> void:
	# Después de que Mario se mueva (como en el original, la meta y el reloj miran su
	# posición de este fotograma) y antes que la cámara.
	process_physics_priority = 5
	if not RomStore.is_ready():
		get_tree().change_scene_to_file.call_deferred("res://scenes/port/rom_loader.tscn")
		return
	await get_tree().process_frame
	set_meta("map_flying_block", map_flying_block and not map_flying_block_used)
	var builder := NsmbLevelBuilder.new(RomStore.get_file)
	level_cfg = NsmbLevelBuilder.config_for("%s_%d" % [level, area])
	if level_cfg.is_empty():
		push_error("Zona %s_%d sin datos de tileset" % [level, area])
		level_cfg = NsmbLevelBuilder.LEVEL_1_1
	data = builder.build(level_cfg)
	add_child(sound)
	_build_world()
	sound.play_bgm(_area_bgm())
	mario.mega_done_music.connect(func(): sound.play_bgm(_area_bgm()))
	var dev := PortDevOverlay.new()
	dev.world = self
	add_child(dev)
	_build_ui()
	mario.mega_award.connect(func(n: int): mega_meter.show_award(n))
	mega_meter.award_done.connect(func():
		lives += 1
		PortSound.se("SE_SYS_ONE_UP")
		mega_meter.visible = false)


## Música de la zona. 1-1 y su sala están medidas; el resto se elige por tileset (provisional).
func _area_bgm() -> String:
	# Como el original: la música es la de la vista (StageView.bgmID, NSMB-Code-Reference), que es el
	# número de la secuencia en el sound_data.
	var vb: Array = data.get("view_bgm", [])
	if OS.get_environment("BGMLOG") != "":
		print("BGM vista ", vb, " -> ", PortSound.seq_name(int(vb[0])) if not vb.is_empty() else "")
	if not vb.is_empty():
		var nm := PortSound.seq_name(int(vb[0]))
		if nm != "":
			return nm
	if level == "A01" and area == 1:
		return "BGM_CHIJOU_CONT"
	var unt: String = level_cfg.tilesets[1].unt if level_cfg.has("tilesets") and level_cfg.tilesets.size() > 1 else ""
	if "chika" in unt or level == "A01":
		return "BGM_CHIKA"
	return "BGM_CHIJOU_CONT"


var ui_layer: CanvasLayer
var sound := PortSound.new()
var mega_meter: PortMegaMeter
var bottom_layer: CanvasLayer
var bottom := PortBottomScreen.new()
## Por defecto, vista ancha con el HUD estilo Wii si el jugador tiene sus archivos del Wii
## (WIDE=0 fuerza las dos pantallas de la DS; Tab cambia en juego).
static var show_bottom := _default_bottom()


static func _default_bottom() -> bool:
	var w := OS.get_environment("WIDE")
	if w != "":
		return w == "0"
	return not PortWiiAssets.available()
## Objeto en reserva ("" si no hay). Se suelta con la acción "use_item" (Q / Select).
static var reserve := ""
## Options → HUD Style: Wii (vista ancha con el HUD del Wii) o DS.
static var wii_hud := true
## Options → DS Bottom Screen: la pantalla de abajo al lado de la de juego (Side Panel) o debajo (Below).
static var side_panel := false
var _wall: TextureRect
var wide_hud: PortWideHud


func _place_bottom() -> void:
	var tree := get_tree()
	if tree == null:
		return
	var side := show_bottom and side_panel
	var cs := Vector2i(640, 216) if side else (Vector2i(384, 408) if show_bottom else Vector2i(384, 216))
	tree.root.content_scale_size = cs
	camera.panel_w = 256.0 if side else 0.0
	bottom_layer.visible = show_bottom
	# Vista ancha (una sola pantalla) con el HUD estilo Wii si el jugador tiene sus archivos.
	var wide := not show_bottom and wide_hud != null and wii_hud
	tree.root.content_scale_mode = Window.CONTENT_SCALE_MODE_CANVAS_ITEMS if wide else Window.CONTENT_SCALE_MODE_VIEWPORT
	hud.visible = not wide
	if tree.root.mode == Window.MODE_WINDOWED and not Engine.is_embedded_in_editor():
		if OS.get_environment("WIN_SCALE") != "" or not has_node("/root/PortGame"):
			var k := int(OS.get_environment("WIN_SCALE")) if OS.get_environment("WIN_SCALE") != "" else 2
			tree.root.size = tree.root.content_scale_size * k
		else:
			# la resolución de Options; con las dos pantallas, la mayor escala entera que quepa
			var ws: Vector2i = get_node("/root/PortGame").window_size()
			if show_bottom:
				var k := maxi(1, mini(ws.x / cs.x, ws.y / cs.y))
				tree.root.size = cs * k
			else:
				tree.root.size = ws
	if wide_hud:
		wide_hud.visible = wide
	if side:
		# Panel a la derecha: muro de fondo en toda la altura y la pantalla de abajo centrada.
		bottom_layer.offset = Vector2(PortCamera.GAME_SIZE.x, 0)
		bottom.position = Vector2(0, (PortCamera.GAME_SIZE.y - 192.0) / 2.0)
		if _wall:
			_wall.size = Vector2(256, PortCamera.GAME_SIZE.y)
	else:
		bottom_layer.offset = Vector2(0, PortCamera.GAME_SIZE.y)
		bottom.position = Vector2((PortCamera.GAME_SIZE.x - 256.0) / 2.0, 0)
		if _wall:
			_wall.size = Vector2(PortCamera.GAME_SIZE.x, 192)


func _use_reserve() -> void:
	if reserve == "" or mario == null or mario.state != PortMario.State.NORMAL:
		return
	var cam := get_viewport().get_camera_2d()
	var item := PortItem.new()
	item.kind = reserve
	item.dropped = true
	var top := (cam.get_screen_center_position().y - PortCamera.GAME_SIZE.y / 2.0) if cam else mario.global_position.y - 200.0
	item.position = Vector2(mario.global_position.x, top + 8.0)
	item.follow = mario
	item._follow_t = 1.0
	add_child(item)
	reserve = ""
	if item.kind == "mini" or item.kind == "hammer" or item.kind == "propeller":
		PortCatalog.sfx("reserva_usar")
	else:
		sound.play_se("SE_SYS_STOCK_ITEM_USE")


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("use_item"):
		_use_reserve()
	# Pantalla táctil (Controls → Touch Screen: Mouse): tocar la caja de objeto de la pantalla de abajo
	# suelta el objeto guardado, como en la DS.
	var mb := event as InputEventMouseButton
	if mb and mb.pressed and mb.button_index == MOUSE_BUTTON_LEFT and show_bottom and bottom_layer and bottom_layer.visible:
		var pg := get_node_or_null("/root/PortGame")
		if pg == null or pg.value("touch") == "Mouse":
			if Rect2(184, 120, 64, 64).has_point(bottom.get_local_mouse_position()):
				_use_reserve()


func _unhandled_key_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo and event.keycode == KEY_F6:
		PortWiiSound.enabled = not PortWiiSound.enabled  # sonidos del Wii sí/no
	if event is InputEventKey and event.pressed and not event.echo and event.keycode == KEY_TAB:
		show_bottom = not show_bottom
		_place_bottom()
	if event is InputEventKey and event.pressed and not event.echo and event.keycode == KEY_E:
		_cycle_reserve()


## E: elige el objeto de la reserva (flor de hielo y Super Hoja solo si están los recursos del jugador).
func _cycle_reserve() -> void:
	var opts := ["mushroom", "flower"]
	if PortModAssets.available():
		opts += ["ice", "leaf", "shell", "mini", "hammer", "propeller"]
	opts.append("")
	reserve = opts[(opts.find(reserve) + 1) % opts.size()]
	sound.play_se("SE_SYS_CURSOR")


func _build_ui() -> void:
	var layer := CanvasLayer.new()
	ui_layer = layer
	add_child(layer)
	layer.add_child(hud)
	if not InputMap.has_action("use_item"):
		InputMap.add_action("use_item")
		var k := InputEventKey.new()
		k.physical_keycode = KEY_Q
		InputMap.action_add_event("use_item", k)
		var jb := InputEventJoypadButton.new()
		jb.button_index = JOY_BUTTON_BACK
		InputMap.action_add_event("use_item", jb)
	if PortWiiAssets.available():
		wide_hud = PortWideHud.new()
		layer.add_child(wide_hud)
	mega_meter = PortMegaMeter.new()
	mega_meter.position = Vector2((PortCamera.GAME_SIZE.x - 256.0) / 2.0, 0)
	mega_meter.visible = false
	layer.add_child(mega_meter)
	clear_text.ds_origin = Vector2((PortCamera.GAME_SIZE.x - 256.0) / 2.0, PortCamera.GAME_SIZE.y - 192.0)
	clear_text.view_w = PortCamera.GAME_SIZE.x
	layer.add_child(clear_text)
	layer.add_child(PortPauseMenu.new())
	layer.add_child(wipe)
	# Pantalla inferior de la DS debajo del juego (Tab la muestra u oculta).
	bottom_layer = CanvasLayer.new()
	bottom_layer.layer = 2
	add_child(bottom_layer)
	var wall := PortBottomScreen.wall_strip()
	_wall = wall
	if wall:
		bottom_layer.add_child(wall)
	bottom_layer.add_child(bottom)
	bottom.set_level_label(level)
	_place_bottom()
	if entry >= 0:
		wipe.closing = false
		wipe.progress = 0.0
		_reveal()
	else:
		wipe.visible = false


func _reveal() -> void:
	for i in PIPE_REVEAL_DELAY:
		await get_tree().physics_frame
	await wipe.run(false)
	wipe.visible = false


func _tex(img: Image) -> ImageTexture:
	return ImageTexture.create_from_image(img)


func _build_world() -> void:
	var size_px := Vector2(data.size_tiles) * TILE
	_level_bottom = size_px.y
	time_left = float(data.time) if carry_time < 0.0 else carry_time
	# Las salas secundarias (jefes) traen tiempo 0 y heredan el de la zona anterior. Si se cargan
	# directamente (selector, pruebas), se usa el del área 1 del mismo nivel.
	if carry_time < 0.0 and int(data.time) <= 0 and area != 1:
		var c1 := NsmbLevelBuilder.config_for("%s_1" % level)
		if not c1.is_empty():
			time_left = float(NsmbLevelBuilder.new(RomStore.get_file).build(c1).time)

	# Fondos (medidos en melonDS: ver PortBackground)
	var z := -10
	for b in data.backgrounds:
		var bg := PortBackground.new()
		bg.image = b.image
		bg.kx = b.kx
		bg.c = b.c
		bg.bands = b.bands
		bg.first_once = b.first_once
		bg.camera = camera
		# Deriva de las nubes desde el inicio del nivel (el reloj baja 92/4096 por fotograma).
		bg.frame = roundi((float(data.time) - time_left) * 4096.0 / 92.0)
		bg.z_index = z
		z += 1
		add_child(bg)
		_backgrounds.append(bg)

	# Terreno
	var terrain := Sprite2D.new()
	terrain.texture = _tex(data.terrain)
	terrain.centered = false
	add_child(terrain)
	var body := StaticBody2D.new()
	body.collision_layer = 1
	add_child(body)
	for r in data.solid_rects:
		var cs := CollisionShape2D.new()
		var rs := RectangleShape2D.new()
		rs.size = Vector2(r.size) * TILE
		cs.shape = rs
		cs.position = Vector2(r.position) * TILE + rs.size / 2.0
		body.add_child(cs)
	for g in data.pipe_groups:
		var pipe := PortPipe.new()
		pipe.setup(g.rect, g.image)
		add_child(pipe)
	for r in data.cap_rects:
		var cs2 := CollisionShape2D.new()
		var rs2 := RectangleShape2D.new()
		rs2.size = r.size
		cs2.shape = rs2
		cs2.position = r.position + r.size / 2.0
		body.add_child(cs2)
	for poly in data.slopes:
		var cp := CollisionPolygon2D.new()
		cp.polygon = poly
		body.add_child(cp)

	var tex := {}
	for k in data.textures:
		tex[k] = _tex(data.textures[k])
	var anim_tex := {}
	for id in data.anim:
		var fr := []
		for im in data.anim[id].frames:
			fr.append(_tex(im))
		anim_tex[id] = {"frames": fr, "durations": data.anim[id].durations}
	if anim_tex.has(71):
		tex["qblock_anim"] = anim_tex[71]
	if anim_tex.has(80):
		tex["brick_anim"] = anim_tex[80]

	_coin_gfx = [tex.coin, anim_tex[34].frames if anim_tex.has(34) else [], anim_tex[34].durations if anim_tex.has(34) else []]
	for c in data.coins:
		spawn_coin_at(Vector2i(c))
	if OS.get_environment("BLKLOG") != "":
		for q in data.qblocks: print("QB ", q.cell, " ", q.contents)
		for b in data.bricks: print("BR ", b.cell, " ", b.contents, " ", b.get("id", -1))
		for c in data.coins: print("CO ", c)
		for g in data.pipe_groups: print("PIPE ", g.rect)
	for q in data.qblocks:
		_add_block(PortBlock.Kind.QUESTION, q.cell, q.contents, tex)
	for b in data.bricks:
		_add_block(PortBlock.Kind.BRICK, b.cell, b.contents, tex)
	for h in data.hidden:
		_add_block(PortBlock.Kind.HIDDEN, h, "coin", tex)

	for s in data.sprites:
		var before := get_child_count()
		PortActors.spawn(self, s)
		# Marca lo creado con su sprite de origen (para comparar con el original: tools/emu/comparar.py).
		if get_child_count() > before:  # solo el nodo principal (algunos sprites crean piezas aparte)
			get_child(before).set_meta("sprite", [int(s.type), Vector2i(s.cell)])

	# Mario
	mario = PortMario.new()
	var start: Vector2 = data.entrances[0].pos if not data.entrances.is_empty() else Vector2(80, 464)
	mario.position = checkpoint if checkpoint != Vector2.ZERO else start + Vector2(8, 16)
	# Sin entrada pedida, la de la cabecera de la zona (StageHeader::entrances[0]): si es una tubería,
	# Mario sale de ella como en el original (con el reloj parado).
	var first := entry if entry >= 0 else (int(data.get("start_entrance", -1)) if checkpoint == Vector2.ZERO else -1)
	var arrive = _entrance(first) if first >= 0 else null
	if arrive == null and entry < 0 and checkpoint == Vector2.ZERO and not data.entrances.is_empty():
		arrive = data.entrances[0]  # la de la cabecera no existe: la primera (medido, A02_3/A07_3)
	if OS.get_environment("BGMLOG") != "" and arrive != null:
		print("ENTRADA ", first, " tipo ", arrive.type, " ajustes ", arrive.flags)
	if arrive != null:
		# MEDIDO (melonDS, cada tipo de entrada del mundo 1 puesto como inicio de zona; pie de Mario
		# respecto a la entrada): 3 tubería hacia arriba (16,34)→sube 34; 4 hacia abajo (16,14)→baja 22;
		# 5 tubería lateral que sale a la izquierda (16,32)→24 px; 6 a la derecha (0,32)→24 px;
		# 16 minitubería hacia arriba (8,18)→sube 18; 17 minitubería hacia abajo (8,14)→baja 22;
		# 2 puerta (16,16); 1 (8,0) y cae; el resto (0, 8…) (8,16).
		var offs := {3: Vector2(16, 34), 4: Vector2(16, 14), 5: Vector2(16, 32), 6: Vector2(0, 32),
			16: Vector2(8, 18), 17: Vector2(8, 14), 2: Vector2(16, 16), 1: Vector2(8, 0)}
		mario.position = arrive.pos + offs.get(arrive.type, Vector2(8, 16))
	# Agua del nivel (sprites 316 y 231): solo física. Las zonas submarinas ya la dibujan con su fondo del
	# ROM (`*_suichu_mizu`); el agua del 231 la dibuja PortLiquid.
	mario.water_zones = data.get("water", [])
	mario.died.connect(_on_died)
	mario.dying.connect(_on_dying)
	mario.shrunk.connect(_on_shrunk)
	mario.mega_freeze.connect(_freeze_world)
	add_child(mario)
	var mario_view := PortMarioView.new()
	mario_view.mario = mario
	mario.view = mario_view
	mario.add_child(mario_view)
	if carry_big:
		mario.size = PortMario.Size.BIG
		mario._apply_hitbox()
	if carry_power != "":
		var flag: String = {"shell": "blue"}.get(carry_power, carry_power)
		if flag in mario:
			mario.set(flag, true)
			if flag == "mini":
				mario.size = PortMario.Size.SMALL
			mario._apply_hitbox()

	var view: Rect2 = data.view
	# MEDIDO (melonDS, A06_2 y A02_2): la cámara se limita a la vista (bloque 7) donde aparece Mario,
	# no siempre a la primera (si no, en zonas con varias vistas lo deja en el borde de la primera).
	for v: Rect2 in data.get("views", []):
		if v.has_point(mario.position - Vector2(0, 1)):
			view = v
			break
	camera.limit_left = 0  # en el original la cámara empieza en x = 0
	camera.limit_right = int(view.end.x) if view.size.x > 0 else int(size_px.x)
	camera.limit_top = 0
	camera.limit_bottom = int(view.end.y) if view.size.y > 0 else int(size_px.y)
	camera.view_bottom = float(camera.limit_bottom)
	camera.ds_min = view.position.x if view.size.x > 0 else 0.0
	camera.target = mario
	add_child(camera)
	camera.make_current()
	if arrive != null and arrive.type == 21:
		_arrive_on_vine(arrive)
	if arrive != null and arrive.type in [3, 4, 5, 6, 16, 17]:
		_in_pipe = true
		# Medido: tubería del techo (tipo 4) baja 22 px; tubería del suelo (tipo 3) sube 34 px.
		# Al empezar el nivel no hay espera (medido, A02_2: el reloj se para solo lo que dura la salida).
		var wait := PIPE_EXIT_WAIT if entry >= 0 else 0
		match arrive.type:
			4, 17: mario.start_pipe(Vector2.DOWN, 22.0, wait)
			5: mario.start_pipe(Vector2.LEFT, 24.0, wait, true)
			6: mario.start_pipe(Vector2.RIGHT, 24.0, wait, true)
			16: mario.start_pipe(Vector2.UP, 18.0, wait)
			_: mario.start_pipe(Vector2.UP, 34.0, wait)
		await mario.pipe_done
		mario.end_pipe()
		_in_pipe = false


## Bandera de la meta: modelo 3D original (`obj_goal_flag`) colgado a la izquierda del mástil.
func spawn_star_coin(s: Dictionary) -> void:
	var idx: int = s.data[3] & 0x0F
	if idx < 3 and not star_coins[idx]:
		var sc := PortStarCoin.new()
		sc.index = idx
		sc.position = Vector2(s.cell) * TILE + Vector2(16, 32)
		sc.collected.connect(_on_star_coin)
		add_child(sc)


func set_midway(s: Dictionary) -> void:
	# Invisible en el original (no hay banderín en pantalla); solo marca el punto.
	_midway_x = s.cell.x * TILE
	_midway_y = s.cell.y * TILE


func set_goal(s: Dictionary) -> void:
	# MEDIDO (melonDS, A02_2): una zona puede tener varias metas y todas valen igual (en el 1-2,
	# las dos banderas, x 528 y x 1344, cuentan como salida normal: abren el camino al 1-3). Se
	# guardan todas; al tocar una, pasa a ser la meta activa (_goal_x…).
	_goal_x = s.cell.x * TILE
	_goal_ground = (s.cell.y + 1) * TILE
	_goal_top = _goal_ground - 9 * TILE
	_flag = null
	_castle_flag = null
	# ROM: ajustes del sprite 32 con el nybble alto del byte 5 = 1 → salida secreta, bandera roja
	# (`obj_goal_flagR`). En el mundo 1: A02_2 x 84 y A07_3 (mariowiki: 1-2 → casa roja, torre → cañón).
	_setting_secret = s.data.size() > 5 and (int(s.data[5]) >> 4) & 1 == 1
	_add_goal_flag()
	_add_goal_base_edge()
	_goals.append({"x": _goal_x, "ground": _goal_ground, "top": _goal_top, "flag": _flag, "castle": _castle_flag, "secret": _setting_secret})


func _add_goal_flag() -> void:
	var m := RomStore.get_model("/enemy/obj_goal_flagR.nsbmd" if _setting_secret else "/enemy/obj_goal_flag.nsbmd", 0, {"@texmtx": 1})
	if m == null:
		return
	_flag = PortNitroSprite.new()
	_flag.setup(m, RomStore.get_anim("/enemy/obj_goal_flag.nsbca"))
	# De cara a la cámara y apuntando a la izquierda del mástil (comparado con melonDS).
	_flag.yaw = -PI / 2.0
	_flag.play("wait")
	_flag.target_px *= 0.75  # tamaño medido en melonDS (~29×25 px)
	_flag.position = Vector2(_goal_x, _goal_top + 36)  # borde superior ~8 px bajo la bola (melonDS)
	_flag.z_index = 0  # delante del terreno (colina amarilla y arbustos), como en el original
	add_child(_flag)
	# Bandera del castillo (mismo modelo `s_flag`), escondida detrás del castillo hasta el final.
	var fm := RomStore.get_model("/enemy/s_flag.nsbmd")
	if fm:
		var cf := PortNitroSprite.new()
		cf.setup(fm, RomStore.get_anim("/enemy/s_flag.nsbca"))
		cf.yaw = 0.0
		cf.play("s_flag")
		cf.position = Vector2(_goal_x + CASTLE_FLAG_DX, _goal_ground + CASTLE_FLAG_Y)
		cf.z_index = -1
		add_child(cf)
		_castle_flag = cf


func _add_block(kind: PortBlock.Kind, cell: Vector2i, contents: String, tex: Dictionary) -> void:
	var b := PortBlock.new()
	b.setup(kind, contents, tex)
	b.position = Vector2(cell) * TILE
	b.coin_collected.connect(_add_coin)
	b.spawn_item.connect(_spawn_item)
	add_child(b)


func _spawn_item(kind: String, at: Vector2) -> void:
	if OS.get_environment("ITEMLOG") != "":
		print("ITEM ", kind, " ", at, " f", Engine.get_physics_frames())
	PortEffect.sparkle(self, at + Vector2(0, -8))
	sound.play_se("SE_OBJ_HUGE_KINO_APP" if kind == "mega" else "SE_OBJ_ITEM_APPEAR")
	var item := PortItem.new()
	item.kind = kind
	item.position = at
	item.z_index = -1
	add_child(item)


## Puntos medidos en el original: moneda 100, moneda estrella 1000, pisotón 200 en cadena.
func add_score(points: int, at = null) -> void:
	score += points
	if at != null:
		var tex := PortScorePopup.glyph(points)
		if tex:
			var p := PortScorePopup.new()
			p.texture = tex
			p.position = (at as Vector2).round()
			add_child(p)


func _on_star_coin(i: int) -> void:
	PortEffect.sparkle(self, mario.global_position + Vector2(0, -16))
	sound.play_se("SE_OBJ_GET_DRAGON_COIN")
	star_coins[i] = true
	score += 1000


var _coin_gfx := []


## Moneda en una celda (las del tileset y el sprite 57 "Coin"): mismo gráfico animado del ROM.
func spawn_coin_at(cell: Vector2i) -> void:
	if _coin_gfx.is_empty():
		return
	var coin := PortCoin.new()
	coin.setup(_coin_gfx[0], _coin_gfx[1], _coin_gfx[2])
	coin.position = Vector2(cell) * TILE
	coin.collected.connect(_add_coin)
	add_child(coin)


func _add_coin() -> void:
	sound.play_se("SE_OBJ_GET_COIN")
	score += 100
	coins += 1
	if coins >= 100:
		coins -= 100
		lives += 1


func _physics_process(delta: float) -> void:
	if mario == null or finished:
		_update_hud()
		return
	if not _in_pipe and mario.state == PortMario.State.NORMAL:
		_check_pipes()
	if mario.state != PortMario.State.DEAD and mario.state != PortMario.State.GOAL and not _in_pipe:
		# Medido en la RAM del original: el reloj baja 92/4096 por fotograma (1 unidad ≈ 0,74 s)
		# y se muestra redondeado hacia arriba.
		time_left -= 92.0 / 4096.0
		if time_left <= 0.0:
			time_left = 0.0
			mario.kill()
		# Medido (partida 5): muere al vacío con los pies a más de 54 px bajo el fondo del nivel.
		if mario.global_position.y > _level_bottom + 54.0:
			mario.kill_pit()
		# Medido: el punto intermedio se activa al pisar suelo pasado su x y como mucho 6 casillas por
		# debajo del sprite (en la partida 1, al aterrizar en x 2857, y 464; a ras de suelo, y 480, no).
		if _midway_x > 0.0 and checkpoint == Vector2.ZERO and mario.global_position.x > _midway_x \
				and mario.is_on_floor() and mario.global_position.y <= _midway_y + 6 * TILE:
			checkpoint = mario.global_position
			_midway_icon_t = 2  # el icono del mapa sale 2 fotogramas después
		# Medido: sobre la base agarra el mástil con el centro a 6 px; en el aire, a ~2 px.
		# (solo junto al mástil: en A06_1 Mario empieza a la derecha de una meta y no la agarra)
		for g in _goals:
			var reach := 6.0 if mario.global_position.y >= g.ground - 0.5 else 2.0
			if mario.global_position.x >= g.x - reach and mario.global_position.x < g.x + 16.0 \
					and mario.global_position.y > g.top:
				_goal_x = g.x
				_goal_ground = g.ground
				_goal_top = g.top
				_flag = g.flag
				_castle_flag = g.castle
				_goal_secret = g.secret
				_reach_goal()
				break
	if mario.state == PortMario.State.GOAL:
		_goal_frame()
	if _midway_icon_t > 0:
		_midway_icon_t -= 1
		if _midway_icon_t == 0 and bottom:
			bottom.show_midway(_midway_x)
	_update_hud()


func _entrance(id: int):
	for e in data.entrances:
		if e.id == id:
			return e
	return null


## Entradas de tubería: tipo 3 = boca hacia arriba (pulsar abajo encima), tipo 5 = boca lateral
## a la izquierda (andar hacia la derecha contra ella). 0x80 en ajustes = solo salida.
func _check_pipes() -> void:
	var ground := mario.is_on_floor()
	var p := mario.global_position
	for e in data.entrances:
		if e.flags & 0x80:
			continue
		var ex: float = e.pos.x
		var ey: float = e.pos.y
		if not ground and e.type != 4:
			continue
		if e.type == 3 and Input.is_action_pressed("move_down") and absf(p.y - ey) < 2.0 and p.x >= ex + 4.0 and p.x <= ex + 28.0:
			# Medido: se centra a 1 px/f en x = entrada + 12 y baja 34 px a 0,75 px/f. Partida 5: a
			# 2,16 px del centro no se mueve en x y empieza a bajar 2 fotogramas después de pulsar.
			# El original mira la tubería antes de mover a Mario: este fotograma no avanza.
			mario.global_position = mario.frame_start_pos
			p = mario.global_position
			var cx := ex + 12.0 if absf(p.x - (ex + 12.0)) > 3.0 else NAN
			mario.start_pipe(Vector2.DOWN, 34.0, 1, false, cx)
			_go_through(e)
			return
		if e.type == 5 and Input.is_action_pressed("move_right") and absf(p.y - (ey + 32.0)) < 2.0 and p.x >= ex - 9.0 and p.x < ex + 16.0:
			mario.facing = 1
			mario.start_pipe(Vector2.RIGHT, ex + 16.0 - p.x, 0, true)
			_go_through(e)
			return
		# Puerta (tipo 2). MEDIDO (A08_1, entrada en 4272,416): se entra pulsando arriba en el suelo
		# con Mario a menos de 24 px del centro (x + 8); el suelo está en y + 16.
		if e.type == 2 and Input.is_action_just_pressed("move_up") and absf(p.y - (ey + 16.0)) < 2.0 and absf(p.x - (ex + 8.0)) < 24.0:
			enter_door(Vector2(ex + 8.0, ey + 16.0), _door_model(e), func(): _load_dest(e))
			return
		# Tubería del techo (tipo 4, boca abajo). MEDIDO (A07_1, entrada 8 en 1008,1936, saltando con
		# arriba pulsado): entra al tocar la boca con la cabeza (boca en y + 16) si x está entre
		# ~x + 10 y ~x + 34 (en x + 6 no entra); x se lleva a 1 px/f dentro de [x + 12, x + 20] y sube
		# a 0,75 px/f hasta tener los pies en y + 14.
		if e.type == 4 and Input.is_action_pressed("move_up") and p.x >= ex + 10.0 and p.x <= ex + 34.0:
			var head := p.y - mario.height()
			if head >= ey + 8.0 and head <= ey + 20.0:
				mario.start_pipe(Vector2.UP, maxf(1.0, p.y - (ey + 14.0)), 0, false, clampf(p.x, ex + 12.0, ex + 20.0))
				_go_through(e)
				return
		# Tubería lateral con la boca a la derecha (tipo 6): andar a la izquierda contra ella.
		# MEDIDO (A04_1, entrada 1 en 2048,448): pulsando a la izquierda desde x ≈ 2060 Mario entra
		# andando a 0,75 px/f hasta x = 2048 (la x de la entrada) y ~70 f después carga la otra zona.
		# APROXIMADO: el borde derecho del rango (x + 25, reflejo de la de tipo 5).
		if e.type == 6 and Input.is_action_pressed("move_left") and absf(p.y - (ey + 32.0)) < 2.0 and p.x > ex and p.x <= ex + 25.0:
			mario.facing = -1
			mario.start_pipe(Vector2.LEFT, p.x - ex, 0, true)
			_go_through(e)
			return
		# Minitubería (tipo 16, boca arriba, 1 casilla): solo Mario mini. MEDIDO (A04_1, entrada 4 en
		# 1024,464, Mario mini con el poder puesto en la RAM): entra pulsando abajo desde x − 2 hasta
		# x + 12 (en x + 15 no), se centra a 1 px/f en x + 8 y baja 18 px a 0,75 px/f.
		if e.type == 16 and mario.mini and Input.is_action_pressed("move_down") and absf(p.y - ey) < 2.0 and p.x >= ex - 2.0 and p.x <= ex + 14.0:
			mario.start_pipe(Vector2.DOWN, 18.0, 1, false, ex + 8.0)
			_go_through(e)
			return


func _go_through(e: Dictionary) -> void:
	_in_pipe = true
	await mario.pipe_done
	for i in PIPE_PAUSE:
		await get_tree().physics_frame
	_load_dest(e)


## Puertas: MEDIDO (capturas de A07_1 y A08_1): las que llevan a otra zona (la sala del jefe) son
## la roja doble (W_tobira_k); las que llevan a la misma zona, la dorada (W_tobira). Regla deducida
## de esos dos niveles.
func _door_model(e: Dictionary) -> String:
	return "W_tobira_k" if e.dest_area > 0 and e.dest_area != area else "W_tobira"


## Entra por una puerta (ver PortDoor) y, con la pantalla ya cortándose, llama a `then`.
func enter_door(at: Vector2, model: String, then: Callable) -> void:
	_in_pipe = true
	var d := PortDoor.new()
	d.model = model
	d.position = at
	add_child(d)
	mario.start_door(at.x)
	mario.z_index = 1
	d.open_for(mario)
	await d.wipe_now
	then.call()


func _load_dest(e: Dictionary) -> void:
	_in_pipe = true
	wipe.visible = true
	await wipe.run(true)
	for i in PIPE_BLACK:
		await get_tree().physics_frame
	if e.dest_area > 0:   # 0 = la misma zona (puertas y tubería de la torre, A07_1)
		area = e.dest_area
	entry = e.dest_id
	carry_time = time_left
	carry_big = mario.size == PortMario.Size.BIG
	carry_power = mario.power()
	reload_reason = "pipe"
	_reload()


## Puntos del mástil por altura sobre la base: 0 px → 100 y 19 px → 200 (medidos); el resto de
## la tabla (franjas de 16 px) sigue la serie del juego pero está sin medir.
const POLE_POINTS := [100, 200, 400, 800, 1000, 2000, 4000, 8000]
var _bonus_t := -1
## Medido en los registros del SPU del original: el sonido de la bandera se suelta a los 71
## fotogramas de empezar y la fanfarria arranca a los 100.
var _goal_snd_t := -1
var _end_t := -1

## Bajada de la bandera de la meta: borde superior medido en melonDS cada fotograma desde que
## Mario agarra el mástil (partida 2).
const FLAG_DROP := [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 3, 3, 3, 3, 4, 5, 7, 8, 10, 11, 12, 12, 14, 15, 16, 17, 18, 19, 20, 22, 23, 24, 26, 28, 29, 31, 32, 34, 35, 37, 39, 41, 42, 44, 46, 47, 49, 51, 52, 54, 55, 56, 58, 59, 61, 61, 63, 65, 66, 68, 69, 71, 72, 74, 76, 78, 79, 81, 83, 85, 86, 88, 90, 92, 93, 95, 96, 98, 99, 101, 102, 103, 103, 105, 106, 107]
var _flag_t := -1
var _flag_y0 := 0.0


func _reach_goal() -> void:
	sound.stop_bgm()
	sound.play_se("SE_SYS_GOAL_FLAG")
	_goal_snd_t = 0
	var band := int(clampf((_goal_ground - mario.global_position.y) / 16.0, 0.0, POLE_POINTS.size() - 1))
	var pts: int = POLE_POINTS[band]
	score += pts
	var tex := PortScorePopup.glyph(pts)
	if tex:
		var p := PortScorePopup.new()
		p.texture = tex
		p.goal_top = _goal_top - 3.0
		p.position = Vector2(_goal_x - 24.0 + 6.0, floorf(mario.global_position.y) - 24.0)
		add_child(p)
	mario.start_goal(_goal_x, _goal_ground)
	_flag_t = 0


## Al encoger, el original congela todo (Mario incluido) 44 fotogramas.
const SHRINK_FREEZE := 44

## Pausa del mundo mientras Mario se transforma en Mega (o vuelve); Mario sigue con su animación.
## El reloj sigue corriendo (como al encoger).
func _freeze_world(frames: int) -> void:
	var frozen := []
	for n in get_children():
		if n != camera and n != mario and not (n is CanvasLayer) and not (n is PortBackground) and n != sound and n.process_mode != Node.PROCESS_MODE_DISABLED:
			frozen.append(n)
			n.set_deferred("process_mode", Node.PROCESS_MODE_DISABLED)
	for i in frames:
		await get_tree().physics_frame
		time_left = maxf(time_left - 92.0 / 4096.0, 0.0)
	for n in frozen:
		if is_instance_valid(n):
			n.process_mode = Node.PROCESS_MODE_INHERIT


func _on_shrunk() -> void:
	var frozen := []
	for n in get_children():
		if n != camera and not (n is CanvasLayer) and not (n is PortBackground) and n != sound and n.process_mode != Node.PROCESS_MODE_DISABLED:
			frozen.append(n)
			n.set_deferred("process_mode", Node.PROCESS_MODE_DISABLED)
	set_physics_process(false)
	var flash := mario.fire_flash >= 0
	if flash and mario.view:
		mario.view.process_mode = Node.PROCESS_MODE_ALWAYS  # el parpadeo de colores sigue
	for i in SHRINK_FREEZE:
		if flash:
			mario.fire_flash = i
		await get_tree().physics_frame
		time_left = maxf(time_left - 92.0 / 4096.0, 0.0)  # medido: el reloj sigue corriendo
	for n in frozen:
		if is_instance_valid(n):
			n.process_mode = Node.PROCESS_MODE_INHERIT
	if flash:
		mario.fire_flash = -1
		if mario.view:
			mario.view.process_mode = Node.PROCESS_MODE_INHERIT
	set_physics_process(true)


## En el original todo el nivel se congela mientras Mario está quieto al morir (30 fotogramas).
func _on_dying() -> void:
	if OS.get_environment("SWEEP") != "":
		print("S0 muere en ", mario.global_position, " f ", Engine.get_physics_frames())
	sound.play_bgm("BGM_DOWN")
	for n in get_children():
		if n != mario and n != camera and n != sound and not (n is CanvasLayer) and not (n is PortBackground):
			n.set_deferred("process_mode", Node.PROCESS_MODE_DISABLED)


## Medido: la cortina se cierra en 24 fotogramas, la pantalla queda negra 78 y se vuelve a empezar.
const DEATH_WIPE_FRAMES := 24
const DEATH_BLACK_FRAMES := 78


func _on_died() -> void:
	if has_node("/root/PortGame"):
		get_node("/root/PortGame").rumble(0.5, 0.9, 0.5)
	var dw := PortDeathWipe.new()
	ui_layer.add_child(dw)
	dw.center = PortCamera.GAME_SIZE / 2.0  # como en el original, hacia el centro de la pantalla
	for i in DEATH_WIPE_FRAMES:
		dw.progress = float(i + 1) / DEATH_WIPE_FRAMES
		await get_tree().physics_frame
	for i in DEATH_BLACK_FRAMES:
		await get_tree().physics_frame
	area = 1
	entry = -1
	carry_time = -1.0
	carry_big = false
	carry_power = ""
	lives -= 1
	if lives <= 0:
		await _game_over()
		return
	# MEDIDO (melonDS): en el original, al perder una vida se vuelve al mapa (con la casilla del
	# nivel y el punto intermedio guardado para la próxima vez), no se repite el nivel.
	var game = get_node_or_null("/root/PortGame")
	if game and game.slot >= 0 and allow_reload and OS.get_environment("NOMAP") == "" and ResourceLoader.exists("res://scenes/port/world_map.tscn"):
		var sv: Dictionary = game.saves[game.slot]
		sv["lives"] = lives
		sv["coins"] = coins
		sv["score"] = score
		get_tree().change_scene_to_file("res://scenes/port/world_map.tscn")
		return
	_reload()


## Game Over: letrero, se guardan 5 vidas en el archivo y se vuelve al menú (como en la DS, se
## sigue desde lo último guardado).
func _game_over() -> void:
	var go := PortGameOver.new()
	ui_layer.add_child(go)
	sound.stop_bgm(false)
	for i in 240:
		await get_tree().physics_frame
	lives = START_LIVES
	coins = 0
	score = 0
	checkpoint = Vector2.ZERO
	star_coins = [false, false, false]
	if has_node("/root/PortGame"):
		get_node("/root/PortGame").store_progress(lives, coins, score)
	if allow_reload:
		get_tree().change_scene_to_file("res://scenes/port/main_menu.tscn")
	else:
		_reload()


func _update_hud() -> void:
	hud.set_values(coins, int(ceil(time_left)))
	if wide_hud and wide_hud.visible:
		wide_hud.set_values(lives, coins, score, int(ceil(time_left)), star_coins, reserve)
	if mega_meter and mario:
		mega_meter.tick()
		mega_meter.visible = mario.is_mega() or mario.state == PortMario.State.MEGA_GROW or mega_meter.award_left > 0
		if mega_meter.award_left <= 0:
			mega_meter.set_value(mario.mega_meter)
	if mario and bottom_layer and bottom_layer.visible:
		bottom.set_values(score, lives, mario.global_position.x if area == 1 else 0.0, star_coins)


## Tras aterrizar del mástil (medido): a los 112 fotogramas el reloj baja 3 unidades por fotograma
## y cada unidad vale 50 puntos; el nivel acaba cuando Mario llega a la puerta del castillo.
func _goal_frame() -> void:
	if _flag and _flag_t >= 0:
		if _flag_t == 0:
			_flag_y0 = _flag.position.y
		_flag.position.y = _flag_y0 + FLAG_DROP[mini(_flag_t, FLAG_DROP.size() - 1)]
		_flag_t += 1
	if _goal_snd_t >= 0:
		_goal_snd_t += 1
		if _goal_snd_t == 71:
			sound.stop_se("SE_SYS_GOAL_FLAG")
		elif _goal_snd_t == 100:
			sound.play_bgm("BGM_COURSE_CLEAR")
		elif _goal_snd_t == 234:
			sound.play_se("SE_VOC_MA_WIN")  # medido en el SPU: la voz de Mario sale 234 fotogramas después
	match mario.goal_phase:
		2:
			clear_text.step(camera.goal_cam_t, 0)
		3:
			clear_text.step(0, camera.goal_cam_t)
		_:
			clear_text.hide_text()
	if mario.goal_phase >= 2:
		if _bonus_t < 0:
			_bonus_t = 0

		_bonus_t += 1
		if _bonus_t > 112 and time_left > 0.0:
			var units := minf(3.0, ceilf(time_left))
			time_left = maxf(time_left - 3.0, 0.0)
			score += int(units) * 50
	if mario.goal_done and time_left <= 0.0 and not finished:
		finished = true
		mario.visible = false
		_end_level()


## Fin del nivel, medido en melonDS desde que Mario llega a la puerta (fotograma D):
## D+1 la bandera del castillo sube 2 px/f (47 px); D+56 cortina con la cabeza de Mario (384 px,
## −12 px/f); la pantalla inferior se oscurece en 15 pasos cada 2 fotogramas desde D+57;
## todo negro desde D+88 y el juego sale al mapa en D+167 (aquí se vuelve a empezar el nivel).
const CASTLE_FLAG_RISE := 47.0
const CASTLE_FLAG_DX := 192.0  # medido: mástil en x = meta + 192 (pantalla 218–222 con la cámara en 4004)
const CASTLE_FLAG_Y := -32.0   # medido: al final el pie del mástil queda en y = suelo − 95 (oculto tras el castillo)
const END_WIPE_AT := 56
const END_WIPE_FRAMES := 32
const END_BOTTOM_AT := 57
const END_EXIT_AT := 167

func _end_level() -> void:
	var wipe: PortDeathWipe = null
	for t in range(1, END_EXIT_AT + 1):
		if _castle_flag and t <= int(CASTLE_FLAG_RISE / 2.0) + 1:
			_castle_flag.position.y = maxf(_castle_flag.position.y - 2.0, _goal_ground + CASTLE_FLAG_Y - CASTLE_FLAG_RISE)
		if t == END_WIPE_AT:
			wipe = PortDeathWipe.new()
			wipe.mario_head = true
			ui_layer.add_child(wipe)
			wipe.center = PortCamera.GAME_SIZE / 2.0
		if wipe:
			wipe.progress = float(t - END_WIPE_AT) / END_WIPE_FRAMES
		if t >= END_BOTTOM_AT and bottom_layer:
			var n := clampi((t - END_BOTTOM_AT + 1) / 2, 0, 15)
			for ch in bottom_layer.get_children():
				if ch is CanvasItem:
					var k := 1.0 - n / 15.0
					(ch as CanvasItem).modulate = Color(k, k, k, 1.0)
		await get_tree().physics_frame
	# progreso del archivo y siguiente nivel (1-1 … 1-4 encadenados; luego, al menú)
	var game = get_node_or_null("/root/PortGame")
	var next := ""
	carry_big = mario.size == PortMario.Size.BIG   # el poder pasa al mapa y al siguiente nivel
	carry_power = mario.power()
	if game and game.slot >= 0:
		game.level_cleared(level, star_coins, lives, coins, score, _goal_secret)
		next = game.NEXT_LEVEL.get(level, "")
	checkpoint = Vector2.ZERO
	star_coins = [false, false, false]
	if game and game.slot >= 0 and allow_reload and OS.get_environment("NOMAP") == "" and ResourceLoader.exists("res://scenes/port/world_map.tscn"):
		get_tree().change_scene_to_file("res://scenes/port/world_map.tscn")   # vuelve al mapa del mundo
		return
	if game and game.slot >= 0 and allow_reload:
		if next != "":
			level = next
			area = 1
			entry = -1
			carry_time = -1.0
		else:
			get_tree().change_scene_to_file("res://scenes/port/main_menu.tscn")
			return
	_reload()


## Medido: la base del mástil para a Mario 1 px antes que una casilla normal (a x = base − 8).
func _add_goal_base_edge() -> void:
	var b := StaticBody2D.new()
	var cs := CollisionShape2D.new()
	var r := RectangleShape2D.new()
	r.size = Vector2(1, 16)
	cs.shape = r
	cs.position = Vector2(_goal_x - 16 - 0.5, _goal_ground + 8)
	b.add_child(cs)
	add_child(b)


func _reload() -> void:
	if OS.get_environment("SWEEP") != "":  # recorrido de comparación: nunca recargar (reiniciaría la prueba)
		return
	if allow_reload:
		get_tree().reload_current_scene()
	else:
		reload_requested.emit()


## Salida especial (sprite 155): misma transición que una tubería, sin animación de tubería.
## dest_area 0 = la zona actual.
func warp_to(dest_area: int, dest_id: int) -> void:
	if _in_pipe or finished or OS.get_environment("SWEEP") != "":  # SWEEP: recorrido de comparación, sin salir de la zona
		return
	_in_pipe = true
	wipe.visible = true
	await wipe.run(true)
	for i in PIPE_BLACK:
		await get_tree().physics_frame
	if dest_area > 0:
		area = dest_area
	entry = dest_id
	carry_time = time_left
	carry_big = mario.size == PortMario.Size.BIG
	carry_power = mario.power()
	reload_reason = "pipe"
	_reload()


## Llegada trepando (entrada tipo 21, destino de la planta del 1-1): Mario aparece agarrado a la planta
## de la zona más cercana a la entrada, en su base (aproximado: sin la subida automática).
func _arrive_on_vine(e: Dictionary) -> void:
	var best: Node2D = null
	for v in get_tree().get_nodes_in_group("vines"):
		if best == null or absf(v.global_position.x - e.pos.x) < absf(best.global_position.x - e.pos.x):
			best = v
	if best == null:
		return
	mario.global_position = best.global_position
	mario.vine = best
	mario.state = PortMario.State.CLIMB
	mario.velocity = Vector2.ZERO
	mario._apply_hitbox()
	camera.snap_to_target()
