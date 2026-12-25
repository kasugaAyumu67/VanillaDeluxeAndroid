extends Node
## Escena del mapa: el mapa del mundo (256×192, escalado entero y centrado sobre negro) con el
## progreso de la partida. A entra en el nivel de la casilla; B vuelve al menú.
const WorldScript := preload("res://scripts/port/world_1_1.gd")
var map: PortWorldMap


func _ready() -> void:
	var game := get_node_or_null("/root/PortGame")
	var sv: Dictionary = game.current() if game else {}
	var bg := ColorRect.new()
	bg.color = Color.BLACK
	bg.set_anchors_preset(Control.PRESET_FULL_RECT)
	add_child(bg)
	map = PortWorldMap.new()
	map.render_scale = _scale_for(get_viewport().get_visible_rect().size)
	map.who = PortMarioView.character
	map.cleared = sv.get("cleared", {})
	map.star_coins = int(sv.get("star_coins", 0)) - int(sv.get("star_spent", 0))
	map.signs = sv.get("signs", [])
	map.houses_done = sv.get("houses_done", [])
	map.ask_save = bool(sv.get("ask_save", false))
	if game and game.slot >= 0:
		game.saves[game.slot].erase("ask_save")
	map.secrets = sv.get("secret", [])
	map.game_done = bool(sv.get("game_done", false))
	map.normal = sv.get("normal", (sv.get("cleared", {}) as Dictionary).keys())   # partidas viejas: todo normal
	map.seen_paths = sv.get("seen_paths", [])
	map.seen_all = not sv.has("seen_paths")   # partida vieja: no se reanima lo ya abierto
	map.paths_seen.connect(func(l: Array):
		if game and game.slot >= 0:
			game.saves[game.slot]["seen_paths"] = l
			game.save_all())
	map.sign_opened.connect(func(pth: int):
		if game and game.slot >= 0:
			var s: Dictionary = game.saves[game.slot]
			s["star_spent"] = int(s.get("star_spent", 0)) + 5
			var l: Array = s.get("signs", [])
			l.append(pth)
			s["signs"] = l)
	map.save_requested.connect(func():   # "Save?" → Yes (el original no guarda solo)
		if game and game.slot >= 0:
			game.save_all())
	map.node = int(sv.get("map_node", 0))
	# Bloques ? voladores del mapa (MainSave.wmActors): al volver de un nivel se mueven; si se golpeó
	# el de la casilla jugada, desaparece.
	var acts: Array = sv.get("map_actors", PortWorldMap.FLYING_START.duplicate())
	if PortWorldMap.returned and WorldScript.map_flying_block_used:
		var k := acts.find(int(sv.get("map_node", -1)))
		if k >= 0:
			acts[k] = -1
	# MainSave.tempScore: por cada 50000 puntos vuelve UN bloque usado (el primero), y ese no se
	# mueve al volver. MEDIDO (melonDS, volviendo del 1-1 con tempScore 50010/100010): vuelve el
	# hueco 0 a la casilla 5 y el 1 a la 6; si vuelven los dos a la vez, a la 6 y la 3.
	var mark := int(sv.get("score", 0)) / 50000
	var n := mark - int(sv.get("actors_mark", 0))
	var back := []
	for _i in maxi(n, 0):
		var k := acts.find(-1)
		if k >= 0:
			acts[k] = -2   # marca: vuelve ahora
			back.append(k)
	if back.size() == 2:
		acts = [6, 3]
	elif back.size() == 1:
		acts[back[0]] = [5, 6][back[0]]
	if n > 0 and game and game.slot >= 0:
		game.saves[game.slot]["actors_mark"] = mark
	map.set("actors_fixed", back)
	map.actors = acts
	map.move_actors = PortWorldMap.returned
	PortWorldMap.returned = false
	WorldScript.map_flying_block = false
	WorldScript.map_flying_block_used = false
	map.actors_moved.connect(func(a: Array):
		if game and game.slot >= 0:
			game.saves[game.slot]["map_actors"] = a)
	map.lives = int(sv.get("lives", 5))
	map.show_bottom = WorldScript.show_bottom
	map.wide = not map.show_bottom and WorldScript.wii_hud   # como en los niveles
	add_child(map)
	_fit()
	get_viewport().size_changed.connect(_fit)
	map.play_level.connect(_play)
	map.back.connect(func(): get_tree().change_scene_to_file("res://scenes/port/main_menu.tscn"))
	var snd := PortSound.new()
	add_child(snd)
	snd.play_bgm("BGM_WORLD1")


## Escala de dibujo del 3D: la de la ventana (máximo 4 por el equipo de gama baja).
func _scale_for(vs: Vector2) -> int:
	return clampi(int(minf(vs.x / 256.0, vs.y / 192.0)), 1, 4)


func _fit() -> void:
	var vs := get_viewport().get_visible_rect().size
	var side := map.show_bottom and WorldScript.side_panel   # Options → DS Bottom Screen: Side Panel
	map.hud.bottom.position = Vector2(256, 0) if side else Vector2(0, 192)
	var sz := Vector2(384, 216) if map.wide else (Vector2(512, 192) if side else Vector2(256, 384.0 if map.show_bottom else 192.0))
	var k := maxf(1.0, floorf(minf(vs.x / sz.x, vs.y / sz.y)))
	if map.wide:
		k = minf(vs.x / sz.x, vs.y / sz.y)   # vista ancha: llena la ventana (como los niveles)
	map.scale = Vector2.ONE * k
	map.position = ((vs - sz * k) / 2.0).floor()


func _play(code: String) -> void:
	var game := get_node_or_null("/root/PortGame")
	if game and game.slot >= 0:
		var sv: Dictionary = game.current()
		sv["map_node"] = map.node
		game.saves[game.slot] = sv
		game.save_all()
	# Como en el original, el punto intermedio (y las Monedas Estrella de antes de él) se mantiene
	# si se vuelve a entrar al mismo nivel tras perder una vida.
	var same: bool = WorldScript.level == code and WorldScript.checkpoint != Vector2.ZERO
	WorldScript.level = code
	WorldScript.map_flying_block = map.actors.has(map.node)
	WorldScript.map_flying_block_used = false
	PortWorldMap.returned = true
	WorldScript.area = 1
	WorldScript.entry = -1
	if not same:
		WorldScript.checkpoint = Vector2.ZERO
		WorldScript.star_coins = [false, false, false]
	# MEDIDO (melonDS): fundido a negro de ~24 f antes del nivel.
	var cl := CanvasLayer.new()
	cl.layer = 100
	var r := ColorRect.new()
	r.color = Color(0, 0, 0, 0)
	r.set_anchors_preset(Control.PRESET_FULL_RECT)
	cl.add_child(r)
	add_child(cl)
	var tw := create_tween()
	tw.tween_property(r, "color:a", 1.0, 24.0 / 60.0)
	await tw.finished
	get_tree().change_scene_to_file("res://scenes/port/world_1_1.tscn")
