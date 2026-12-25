class_name VDGame
extends Node
## Autoload "PortGame": ajustes de Options y partidas guardadas, compartidos por el menú y el juego.
## Aplica los ajustes (pantalla, audio, controles, HUD) y guarda el progreso de cada archivo.

const SETTINGS_PATH := "user://vd_settings_v2.json"
const SAVE_PATH := "user://vd_saves.json"

## Ajustes: categoría -> [clave, etiqueta, valores] (sin valores = acción "Open"). El primero es el de fábrica.
const VOL := ["8 / 10", "9 / 10", "10 / 10", "0 / 10", "1 / 10", "2 / 10", "3 / 10", "4 / 10", "5 / 10", "6 / 10", "7 / 10"]
const OPTS := {
	"Video": [["screen", "Screen", ["16:9 Widescreen", "DS (2 screens)"]],
		["resolution", "Resolution", ["1920 x 1080", "1280 x 720", "2560 x 1440", "3840 x 2160"]],
		["fps", "Frame Rate", ["60 FPS", "30 FPS"]], ["filter", "Filter", ["Pixel Perfect", "Smooth"]],
		["fullscreen", "Fullscreen", ["On", "Off"]], ["vsync", "V-Sync", ["On", "Off"]]],
	"Audio": [["music", "Music Volume", VOL], ["sfx", "Sound Effects", VOL],
		["mode", "Sound Mode", ["Surround", "Stereo", "Headphones"]], ["dsmusic", "Original DS Music", ["On", "Off"]],
		["mute", "Mute in Background", ["On", "Off"]], ["soundtest", "Sound Test", []]],
	"Controls": [["device", "Device", ["Auto", "Gamepad", "Keyboard"]], ["remap", "Remap Buttons", []],
		["prompts", "Button Prompts", ["Nintendo", "Xbox", "PlayStation"]], ["runtoggle", "Run Toggle", ["Off", "On"]],
		["rumble", "Rumble", ["On", "Off"]], ["touch", "Touch Screen", ["Mouse", "Off"]]],
	"Game": [["lang", "Language", ["English"]], ["hud", "HUD Style", ["Wii", "DS"]],
		["bottom", "DS Bottom Screen", ["Side Panel", "Hidden", "Below"]], ["schud", "Star Coin HUD", ["On", "Off"]],
		["physics", "Original Physics", ["On"]], ["timer", "Show Timer", ["On", "Off"]]],
	"Save Data": [["autosave", "Auto Save", ["On", "Off"]], ["importds", "Import DS Save (.sav)", []],
		["export", "Export Save", []], ["import", "Import Save", []], ["folder", "Save Folder", []],
		["deleteall", "Delete All Data", []]],
}
## Acciones que se pueden reasignar: [acción, nombre en pantalla]
const REMAP := [["jump", "Jump"], ["run", "Run / Fire"], ["move_left", "Left"], ["move_right", "Right"],
	["move_up", "Up"], ["move_down", "Down"], ["pause", "Pause"], ["use_item", "Use Item"]]
## Orden de los niveles del mundo 1 que ya se encadenan (1-1 … 1-4); el resto llegará con el mapa.
## Mundo 1 en el orden del mapa del original: 1-1, 1-2, 1-3, Torre (A07, Bowser Jr. y tubería cañón),
## 1-4, 1-5, 1-A (A06) y Castillo (A08, Bowser). El 1-A va seguido (en la DS pide Monedas Estrella).
const WORLD1 := ["A01", "A02", "A03", "A07", "A04", "A05", "A06", "A08"]
const LEVEL_NAMES := {"A01": "1-1", "A02": "1-2", "A03": "1-3", "A07": "1-Tower", "A04": "1-4",
	"A05": "1-5", "A06": "1-A", "A08": "1-Castle"}
const NEXT_LEVEL := {"A01": "A02", "A02": "A03", "A03": "A07", "A07": "A04", "A04": "A05", "A05": "A06", "A06": "A08"}

var settings := {}
var saves: Array = [{}, {}, {}]
var slot := -1                 # archivo de la partida en curso (-1: ninguno)
var test := false              # MENU_TEST: datos de ejemplo, no se escribe en disco
var _defaults := {}
var back_from_game := false    # el menú empieza en Select a Game (al volver de un nivel)            # acción -> eventos originales (para "Reset")


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	test = OS.get_environment("MENU_TEST") != ""
	var st = _read(SETTINGS_PATH)
	settings = st if st is Dictionary else {}
	var sv = _read(SAVE_PATH)
	saves = sv if sv is Array and sv.size() == 3 else [{}, {}, {}]
	if test:
		saves = [{"world": 1, "lives": 5, "coins": 1234, "star_coins": 45, "last_star_coins": 2}, {}, {}]
		# MENU_SAVE: partida 1 de prueba en JSON (p. ej. niveles superados sin Monedas Estrella).
		if OS.get_environment("MENU_SAVE") != "":
			var ms = JSON.parse_string(OS.get_environment("MENU_SAVE"))
			if ms is Dictionary:
				saves = [ms, {}, {}]
	apply.call_deferred()


func _read(path: String) -> Variant:
	return JSON.parse_string(FileAccess.get_file_as_string(path)) if FileAccess.file_exists(path) else null


func save_all() -> void:
	if test:
		return
	for pair in [[SETTINGS_PATH, settings], [SAVE_PATH, saves]]:
		var f := FileAccess.open(pair[0], FileAccess.WRITE)
		if f:
			f.store_string(JSON.stringify(pair[1]))


func opt(key: String) -> int:
	return int(settings.get(key, 0))


func value(key: String) -> String:
	for c in OPTS:
		for o in OPTS[c]:
			if o[0] == key and o[2].size() > 0:
				return o[2][opt(key) % o[2].size()]
	return ""


func on(key: String) -> bool:
	return value(key) == "On"


func volume(key: String) -> float:
	return int(value(key).split(" ")[0]) / 10.0


# --- Aplicar ------------------------------------------------------------------------------------

## Pantalla, audio, controles y HUD según los ajustes. Sin efecto en pruebas sin ventana.
func apply() -> void:
	var headless := DisplayServer.get_name() == "headless" or OS.get_environment("SWEEP") != ""
	if headless:
		return   # pruebas sin ventana: todo como siempre
	_apply_input()
	_apply_hud()
	# Original DS Music: Off = sin música de fondo (los efectos siguen).
	PortSound.music_db = linear_to_db(maxf(0.0001, volume("music"))) if on("dsmusic") else -80.0
	PortSound.sfx_db = linear_to_db(maxf(0.0001, volume("sfx")))
	_apply_sound_mode()
	if test:
		return
	var root := get_tree().root
	DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if on("vsync") else DisplayServer.VSYNC_DISABLED)
	Engine.max_fps = 60 if value("fps") == "60 FPS" else 30
	var smooth := value("filter") == "Smooth"
	root.canvas_item_default_texture_filter = Viewport.DEFAULT_CANVAS_ITEM_TEXTURE_FILTER_LINEAR if smooth \
		else Viewport.DEFAULT_CANVAS_ITEM_TEXTURE_FILTER_NEAREST
	root.content_scale_stretch = Window.CONTENT_SCALE_STRETCH_FRACTIONAL if smooth or OS.has_feature("mobile") else Window.CONTENT_SCALE_STRETCH_INTEGER
	if on("fullscreen"):
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_FULLSCREEN)
	else:
		if DisplayServer.window_get_mode() == DisplayServer.WINDOW_MODE_FULLSCREEN:
			DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED)
		root.size = window_size()


## Tamaño de la ventana (modo ventana): la resolución elegida, sin pasar del escritorio.
func window_size() -> Vector2i:
	var p := value("resolution").split(" x ")
	var want := Vector2i(int(p[0]), int(p[1])) if p.size() == 2 else Vector2i(1280, 720)
	var scr := DisplayServer.screen_get_usable_rect().size
	if scr.x > 0 and (want.x > scr.x or want.y > scr.y):
		var k := minf(float(scr.x) / want.x, float(scr.y) / want.y) * 0.95
		want = Vector2i(int(want.x * k), int(want.y * k))
	return want


func _apply_hud() -> void:
	var W := preload("res://scripts/port/world_1_1.gd")
	# Pantalla de abajo de la DS (solo con el HUD de la DS): al lado, debajo u oculta (Tab la muestra/oculta).
	if OS.get_environment("WIDE") == "":
		W.show_bottom = value("hud") == "DS" and value("bottom") != "Hidden"
	W.side_panel = value("bottom") == "Side Panel"
	PortWideHud.show_timer = on("timer")
	PortWideHud.show_stars = on("schud")
	PortHud.show_timer = on("timer")
	W.wii_hud = value("hud") == "Wii"


## Silencio con la ventana en segundo plano.
func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT and on("mute") and not test:
		AudioServer.set_bus_mute(0, true)
	elif what == NOTIFICATION_APPLICATION_FOCUS_IN:
		AudioServer.set_bus_mute(0, false)


## Run Toggle: en un nivel, pulsar correr lo deja activado hasta volver a pulsarlo.
var _run_on := false


func _input(e: InputEvent) -> void:
	if not on_toggle() or not e.is_action("run") or e.is_echo():
		return
	var cs := get_tree().current_scene
	if cs == null or not cs.scene_file_path.ends_with("world_1_1.tscn"):
		return
	if e.is_pressed():
		_run_on = not _run_on
		if not _run_on:
			Input.action_release("run")
	elif _run_on:
		Input.action_press("run")   # se suelta la tecla, pero correr sigue activo


func on_toggle() -> bool:
	return value("runtoggle") == "On"


## Vibración del mando (si está activada).
func rumble(weak: float, strong: float, secs: float) -> void:
	if on("rumble"):
		for d in Input.get_connected_joypads():
			Input.start_joy_vibration(d, weak, strong, secs)


# --- Controles ----------------------------------------------------------------------------------

## Asignaciones guardadas: {acción: {"key": código físico, "pad": botón}}.
func _apply_input() -> void:
	if not InputMap.has_action("use_item"):
		InputMap.add_action("use_item")
		var k := InputEventKey.new()
		k.physical_keycode = KEY_Q
		InputMap.action_add_event("use_item", k)
		var jb := InputEventJoypadButton.new()
		jb.button_index = JOY_BUTTON_BACK
		InputMap.action_add_event("use_item", jb)
	for r in REMAP:
		var a: String = r[0]
		if InputMap.has_action(a) and not _defaults.has(a):
			_defaults[a] = InputMap.action_get_events(a).duplicate()
	var rm: Dictionary = settings.get("remap", {})
	for a in _defaults:
		InputMap.action_erase_events(a)
		var m: Dictionary = rm.get(a, {})
		for e in _defaults[a]:
			# la primera tecla y el primer botón de mando se sustituyen por los elegidos
			if e is InputEventKey and m.has("key") and _first(a, e):
				var k := InputEventKey.new()
				k.physical_keycode = int(m.key)
				InputMap.action_add_event(a, k)
			elif e is InputEventJoypadButton and m.has("pad") and _first(a, e):
				var jb := InputEventJoypadButton.new()
				jb.button_index = int(m.pad)
				InputMap.action_add_event(a, jb)
			else:
				InputMap.action_add_event(a, e)


func _first(a: String, e: InputEvent) -> bool:
	for d in _defaults[a]:
		if d.get_class() == e.get_class():
			return d == e
	return false


## Texto de la asignación actual de una acción ("Space / A").
## Tecla o botón de una acción, según Controls → Device (teclado o mando) y Button Prompts.
func binding_text(a: String) -> String:
	var key := ""
	var pad := ""
	for e in InputMap.action_get_events(a) if InputMap.has_action(a) else []:
		if e is InputEventKey and key == "":
			key = OS.get_keycode_string(e.physical_keycode if e.physical_keycode != 0 else e.keycode)
		elif e is InputEventJoypadButton and pad == "":
			pad = _pad_name(e.button_index)
	match value("device"):
		"Keyboard":
			return key if key != "" else "-"
		"Gamepad":
			return pad if pad != "" else "-"
	return "%s / %s" % [key if key != "" else "-", pad if pad != "" else "-"]


## Nombre del botón del mando con el estilo elegido (Godot numera por posición: A = abajo, B = derecha,
## X = izquierda, Y = arriba).
func _pad_name(b: int) -> String:
	var face := {"Xbox": ["A", "B", "X", "Y"], "PlayStation": ["Cross", "Circle", "Square", "Triangle"],
		"Nintendo": ["B", "A", "Y", "X"]}
	var sh := {"Xbox": ["LB", "RB", "View", "Menu"], "PlayStation": ["L1", "R1", "Share", "Options"],
		"Nintendo": ["L", "R", "-", "+"]}
	var st := value("prompts")
	var f: Array = face.get(st, face["Nintendo"])
	var o: Array = sh.get(st, sh["Nintendo"])
	var names := {JOY_BUTTON_A: f[0], JOY_BUTTON_B: f[1], JOY_BUTTON_X: f[2], JOY_BUTTON_Y: f[3],
		JOY_BUTTON_LEFT_SHOULDER: o[0], JOY_BUTTON_RIGHT_SHOULDER: o[1], JOY_BUTTON_BACK: o[2],
		JOY_BUTTON_START: o[3], JOY_BUTTON_DPAD_UP: "Up", JOY_BUTTON_DPAD_DOWN: "Down",
		JOY_BUTTON_DPAD_LEFT: "Left", JOY_BUTTON_DPAD_RIGHT: "Right"}
	return names.get(b, "Btn %d" % b)


## Audio → Sound Mode: anchura estéreo en el bus principal (Surround más abierto, Headphones más cerrado).
func _apply_sound_mode() -> void:
	var fx: AudioEffectStereoEnhance = null
	for i in AudioServer.get_bus_effect_count(0):
		if AudioServer.get_bus_effect(0, i) is AudioEffectStereoEnhance:
			fx = AudioServer.get_bus_effect(0, i)
	if fx == null:
		fx = AudioEffectStereoEnhance.new()
		AudioServer.add_bus_effect(0, fx)
	fx.pan_pullout = {"Surround": 1.5, "Stereo": 1.0, "Headphones": 0.6}.get(value("mode"), 1.0)


func set_binding(a: String, e: InputEvent) -> void:
	var rm: Dictionary = settings.get("remap", {})
	var m: Dictionary = rm.get(a, {})
	if e is InputEventKey:
		m["key"] = e.physical_keycode if e.physical_keycode != 0 else e.keycode
	elif e is InputEventJoypadButton:
		m["pad"] = e.button_index
	rm[a] = m
	settings["remap"] = rm
	_apply_input()
	save_all()


func reset_bindings() -> void:
	settings.erase("remap")
	_apply_input()
	save_all()


# --- Partidas -----------------------------------------------------------------------------------

func current() -> Dictionary:
	return saves[slot] if slot >= 0 and slot < saves.size() else {}


## Estrellas de todas las partidas (para el contador del menú).
func star_total() -> int:
	var n := 0
	for s in saves:
		n += int(s.get("star_coins", 0))
	return n


## Nivel terminado: Monedas Estrella de ese nivel (se suman a las ya conseguidas), vidas, monedas y
## puntos. Con "Auto Save" se escribe en disco al momento.
## Options → Import DS Save: lee las partidas (MainSave, magia "7000", 0x248 bytes) de un .sav de la
## DS. Estructura según NSMB-Code-Reference (include/nsmb/core/system/save.hpp): vidas, monedas,
## puntos, Monedas Estrella conseguidas y mundo guardado. Devuelve cuántas partidas se importaron.
func import_ds_save(path: String) -> int:
	var b := FileAccess.get_file_as_bytes(path)
	var at := []
	var i := b.find(0x37)
	while i >= 0 and i + 0x248 <= b.size():
		if b[i + 1] == 0x30 and b[i + 2] == 0x30 and b[i + 3] == 0x30:
			at.append(i)
			i += 0x248
		i = b.find(0x37, i + 1)
	if at.size() == 6:
		at = [at[0], at[2], at[4]]   # cada partida con su copia de respaldo
	var n := 0
	for k in mini(3, at.size()):
		var o: int = at[k]
		if b.decode_u32(o + 4) & 1 == 0:
			continue   # partida vacía
		var stars := b.decode_u32(o + 0x18)
		saves[k] = {"lives": b.decode_u32(o + 0x0C), "coins": b.decode_u32(o + 0x10), "score": b.decode_u32(o + 0x14),
			"star_coins": stars, "ds_star_coins": stars, "world": b.decode_u32(o + 0x24) + 1, "cleared": {}, "imported": true}
		n += 1
	if n > 0:
		save_all()
	return n


## Castillo final: NSMB-Code-Reference, Game::getStage: mundo 8, casilla 22 (FCST) = nivel 0x0B → H12.
const FINAL_CASTLE := "H12"


func level_cleared(level: String, stars: Array, lives: int, coins: int, score: int, secret := false) -> void:
	if slot < 0:
		return
	var s: Dictionary = saves[slot]
	var cleared: Dictionary = s.get("cleared", {})
	var prev: Array = cleared.get(level, [false, false, false])
	var now := []
	for i in 3:
		now.append(bool(prev[i]) or (i < stars.size() and bool(stars[i])))
	cleared[level] = now
	s["cleared"] = cleared
	if not secret:   # salidas normales hechas (la secreta sola no abre el camino normal)
		var nor: Array = s.get("normal", cleared.keys().filter(func(k): return k != level and not (s.get("secret", []) as Array).has(k)))
		if not nor.has(level):
			nor.append(level)
		s["normal"] = nor
	if secret:   # salidas secretas hechas (abren otros caminos del mapa)
		var sec: Array = s.get("secret", [])
		if not sec.has(level):
			sec.append(level)
		s["secret"] = sec
	var total := 0
	for l in cleared:
		for b in cleared[l]:
			total += 1 if b else 0
	s["star_coins"] = total + int(s.get("ds_star_coins", 0))   # las importadas de la DS se mantienen
	s["last_star_coins"] = now.count(true)
	s["lives"] = lives
	s["coins"] = coins
	s["score"] = score
	s["world"] = maxi(int(s.get("world", 1)), level.unicode_at(0) - 64)
	# MainSave.completion StoryCompleted (0x20): al pasar el castillo final del mundo 8 (H12, el
	# último con el interruptor del puente de Bowser). Abre la casa azul del mundo 1 (camino 21).
	if level == FINAL_CASTLE:
		s["game_done"] = true
	# Torres y castillos (torre del mundo 1: A07, castillo: A08): el mapa pregunta "Save?".
	if level in ["A07", "A08"]:
		s["ask_save"] = true
	s["last"] = level
	var W = load("res://scripts/port/world_1_1.gd")
	s["big"] = W.carry_big
	s["power"] = W.carry_power
	saves[slot] = s
	if on("autosave"):
		save_all()


## Vidas/monedas al salir a mitad (pausa → Save & Quit) o tras Game Over.
func store_progress(lives: int, coins: int, score: int) -> void:
	if slot < 0:
		return
	var s: Dictionary = saves[slot]
	s["lives"] = lives
	s["coins"] = coins
	s["score"] = score
	saves[slot] = s
	save_all()
