extends Node
## Autoload "RomStore": recibe el ROM del propio jugador, extrae solo los
## archivos que usa el port y los guarda en user:// (en web, IndexedDB del
## navegador). El juego publicado no contiene ningún recurso del ROM.

signal rom_loaded
signal rom_failed(message: String)
signal status(message: String)

const CACHE_PATH := "user://nsmb_ds_cache.bin"
const CACHE_VERSION := 30
const EXPECTED_CODE := "A2DE"
const EXPECTED_SHA1 := "a22713711b5cd58dfbafc9688dadea66c59888ce"

const REQUIRED_FILES := [
	"/course/A01_1.bin",
	"/course/A01_1_bgdat.bin",
	"/obj/I_score_l_ncg.bin",
	"/obj/I_dokan_hahen_ncg.bin",
	"/sound_data.sdat",
	"/obj/I_kemuri_l_ncg.bin", "/obj/I_obj_kira_ncg.bin", "/enemy/window_LZ.bin",
	"/obj/I_kuribo256_ncg.bin",
	"/obj/I_nokonoko256_ncg.bin",
	"/obj/I_enemy_ncl.bin",
	"/course/A01_3.bin",
	"/course/A01_3_bgdat.bin",
	"/BG_ncl/d_2d_A_J_jyotyu_B_ncl.bin",
	"/BG_unt/I_M_chika3.bin",
	"/BG_unt/I_M_chika3_hd.bin",
	"/BG_ncg/d_2d_I_M_tikei_chika3_ncg.bin",
	"/BG_ncl/d_2d_I_M_tikei_chika3_ncl.bin",
	"/BG_pnl/d_2d_PA_I_M_chika3.bin",
	"/BG_chk/ChiKa3MainUnitChangeData.bin",
	"/BG_ncg/d_2d_I_M_back_chika3_ncg.bin",
	"/BG_ncl/d_2d_I_M_back_chika3_ncl.bin",
	"/BG_nsc/d_2d_I_M_back_chika3_R_nsc.bin",
	"/BG_unt/A_J_jyotyu.bin", "/BG_unt/A_J_jyotyu_hd.bin",
	"/BG_ncg/d_2d_A_J_jyotyu_ncg.bin", "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin",
	"/BG_pnl/d_2d_PA_A_J_jyotyu.bin",
	"/BG_unt/I_M_nohara.bin", "/BG_unt/I_M_nohara_hd.bin",
	"/BG_ncg/d_2d_I_M_tikei_nohara_ncg.bin", "/BG_ncl/d_2d_I_M_tikei_nohara_ncl.bin",
	"/BG_pnl/d_2d_PA_I_M_nohara.bin", "/BG_chk/NoHaRaMainUnitChangeData.bin",
	"/BG_unt/I_S_nohara.bin", "/BG_unt/I_S_nohara_hd.bin",
	"/BG_ncg/d_2d_I_S_tikei_nohara_ncg.bin", "/BG_ncl/d_2d_I_S_tikei_nohara_ncl.bin",
	"/BG_pnl/d_2d_PA_I_S_nohara.bin", "/BG_chk/NoHaRaSubUnitChangeData.bin",
	"/BG_ncg/d_2d_I_M_back_nohara_W1_1_ncg.bin", "/BG_ncl/d_2d_I_M_back_nohara_W1_1_ncl.bin",
	"/BG_nsc/d_2d_I_M_back_nohara_W1_1_nsc.bin",
	"/BG_ncg/d_2d_I_M_free_nohara_W1_1_ncg.bin", "/BG_ncl/d_2d_I_M_free_nohara_W1_1_ncl.bin",
	"/BG_nsc/d_2d_I_M_free_nohara_W1_1_nsc.bin",
	"/player/mario_model_LZ.bin", "/player/mario_head_cap_LZ.bin", "/player/mario_deadhead_LZ.bin",
	"/player/pl_mario_LZ.bin", "/player/pl_LZ.bin", "/player/pl2_LZ.bin", "/player/plnovs_LZ.bin",
	"/player/mario_head_nocap_LZ.bin", "/player/cap_model_LZ.bin", "/player/cap_LZ.bin",
	"/player/mario_shell_LZ.bin",
	"/enemy/kuribo.nsbmd", "/enemy/kuribo.nsbca",
	"/enemy/shell_green_b.nsbmd", "/enemy/noko_shell_red.nsbmd",
	"/enemy/obj_goal_flag.nsbmd", "/enemy/obj_goal_flag.nsbca",
	"/polygon_unit/I_dokan.nsbtx",
	"/obj/I_item_ncg.bin", "/obj/A_block_hahen_ncg.bin",
	"/enemy/nokonoko.nsbmd", "/enemy/nokonoko.nsbca",
	"/enemy/coin.nsbmd", "/enemy/s_flag.nsbmd", "/enemy/s_flag.nsbca",
	"/BG_ncg/d_2d_TEN_A_J_jyotyu_ncg.bin",
	"/uiStudio/UI_O_1P_game_in_u_ncg.bin", "/uiStudio/UI_O_1P_game_in_o_ud_ncl.bin",
	"/uiStudio/UI_O_1P_game_in_d_ncg.bin", "/uiStudio/d_2d_UI_O_1P_game_in_b_d_ncg.bin",
	"/uiStudio/d_2d_UI_O_1P_game_in_b_d_ncl.bin", "/uiStudio/d_2d_UI_O_1P_game_in_d_nsc.bin",
	"/uiStudio/d_2d_UI_O_1P_game_in_kabe01_d_nsc.bin", "/uiStudio/d_2d_UI_O_1P_coursemap_d_nsc.bin",
	"/uiStudio/UI_O_2P_game_in_d_ncg.bin", "/uiStudio/d_2d_UI_O_2P_game_in_o_ud_ncl.bin",
	"/enemy/obj_big_kinoko.nsbmd", "/enemy/obj_big_kinoko.nsbca",
	"/obj/A_text_marioclear_ncg.bin",
	# Menú: Luigi (modelo y animaciones) y el logo del título
	"/player/luigi_model_LZ.bin", "/player/luigi_head_cap_LZ.bin", "/player/pl_luigi_LZ.bin",
	"/uiStudio/UI_O_menu_title_logo_o_u_ncg.bin", "/uiStudio/d_2d_UI_O_menu_title_logo_o_u_ncl.bin",
]

var files := {}
var _models := {}
var _anims := {}
var warning := ""
var _js_callback: JavaScriptObject
var _dialog: FileDialog


func _ready() -> void:
	_register_inputs()
	load_cache()
	get_window().files_dropped.connect(_on_files_dropped)


func is_ready() -> bool:
	for p in REQUIRED_FILES:
		if not files.has(p):
			return false
	return true


func get_file(path: String) -> PackedByteArray:
	return files.get(path, PackedByteArray())


## Modelo 3D del ROM (se decodifica una vez y se reutiliza).
func get_model(path: String, index := 0, override := {}) -> NitroModel:
	var key := "%s#%d#%s" % [path, index, str(override)] if not override.is_empty() else "%s#%d" % [path, index]
	if not _models.has(key):
		var m := NitroModel.new()
		m.name_override = override
		_models[key] = m if m.parse(NdsRom.lz77(get_file(path)), index) else null
	return _models[key]


## Sprite 2D de objeto (OBJ, 8 bpp) a partir de tiles del ROM y una paleta de 256 colores.
## En el juego los objetos usan las paletas del tileset común (`d_2d_A_J_jyotyu_ncl`).
func get_obj_sprite(ncg_path: String, first_tile: int, cols: int, rows: int, ncl_path: String, pal_index: int) -> ImageTexture:
	var key := "%s#%d#%d#%d#%d" % [ncg_path, first_tile, cols, rows, pal_index]
	if _models.has(key):
		return _models[key]
	var g := NdsRom.lz77(get_file(ncg_path))
	var p := NdsRom.lz77(get_file(ncl_path))
	var img := Image.create_empty(cols * 8, rows * 8, false, Image.FORMAT_RGBA8)
	for t in cols * rows:
		var base := (first_tile + t) * 64
		if base + 64 > g.size():
			break
		for y in 8:
			for x in 8:
				var c := g[base + y * 8 + x]
				if c == 0:
					continue
				var o := (pal_index * 256 + c) * 2
				if o + 1 >= p.size():
					continue
				var v := p[o] | (p[o + 1] << 8)
				img.set_pixel((t % cols) * 8 + x, (t / cols) * 8 + y, Color8((v & 31) * 255 / 31, ((v >> 5) & 31) * 255 / 31, ((v >> 10) & 31) * 255 / 31))
	var tex := ImageTexture.create_from_image(img)
	_models[key] = tex
	return tex


func get_anim(path: String) -> NitroAnim:
	if not _anims.has(path):
		var a := NitroAnim.new()
		_anims[path] = a if a.parse(NdsRom.lz77(get_file(path))) else null
	return _anims[path]


func forget_rom() -> void:
	files.clear()
	if FileAccess.file_exists(CACHE_PATH):
		DirAccess.remove_absolute(CACHE_PATH)


# --- Selección del archivo -------------------------------------------------

func open_picker() -> void:
	if OS.has_feature("web"):
		_open_web_picker()
		return
	if _dialog == null:
		_dialog = FileDialog.new()
		_dialog.file_mode = FileDialog.FILE_MODE_OPEN_FILE
		_dialog.access = FileDialog.ACCESS_FILESYSTEM
		_dialog.use_native_dialog = true
		_dialog.filters = PackedStringArray(["*.nds ; ROM de Nintendo DS"])
		_dialog.title = "Elige tu ROM de New Super Mario Bros. (USA)"
		_dialog.file_selected.connect(load_rom_path)
		add_child(_dialog)
	_dialog.popup_centered_ratio(0.6)


func _open_web_picker() -> void:
	_js_callback = JavaScriptBridge.create_callback(_on_web_file)
	var window := JavaScriptBridge.get_interface("window")
	window.godotNsmbRomCallback = _js_callback
	JavaScriptBridge.eval("""
	(function () {
		var input = document.createElement('input');
		input.type = 'file';
		input.accept = '.nds';
		input.onchange = function () {
			var f = input.files[0];
			if (!f) { return; }
			var reader = new FileReader();
			reader.onload = function () {
				var bytes = new Uint8Array(reader.result);
				var parts = [];
				var CHUNK = 0x8000;
				for (var k = 0; k < bytes.length; k += CHUNK) {
					parts.push(String.fromCharCode.apply(null, bytes.subarray(k, k + CHUNK)));
				}
				window.godotNsmbRomCallback(btoa(parts.join('')));
			};
			reader.readAsArrayBuffer(f);
		};
		input.click();
	})();
	""", true)


func _on_web_file(args: Array) -> void:
	status.emit("Leyendo ROM…")
	await get_tree().process_frame
	load_rom_bytes(Marshalls.base64_to_raw(str(args[0])))


func _on_files_dropped(paths: PackedStringArray) -> void:
	if paths.size() > 0:
		load_rom_path(paths[0])


## Todo lo necesario para cargar cualquier nivel (≈2,6 MB): cursos, tilesets y fondos.
## Fuente de los textos del juego (sale del ARM9 al cargar la ROM).
const FONT_FILE := "/@font.nftr"
const LEVEL_PREFIXES := ["/player/", "/map/", "/uiStudio/", "/course/", "/enemy/", "/obj/", "/polygon_unit/", "/BG_unt/", "/BG_ncg/", "/BG_ncl/", "/BG_nsc/", "/BG_pnl/", "/BG_chk/", "/particle/", "/script/"]
## Tablas del overlay 0 (USA A2DE) que convierten los números de tileset/fondo de cada zona en
## archivos (76 entradas de u32 = id de archivo − 131). Localizadas buscando las tablas que dan
## los archivos ya comprobados del 1-1 (índice 8) y de la sala subterránea (índice 35).
const OV0_TABLES := {
	"unt_hd": 0x2f8e4, "unt": 0x2fa14, "chk": 0x2fb44, "ten": 0x2fc74,
	"top_ncg": 0x30d74, "ncg": 0x30ea4, "bot_ncg": 0x30fd4, "bot_nsc": 0x31104,
	"top_nsc": 0x31234, "top_ncl": 0x31364, "ncl": 0x31494, "bot_ncl": 0x315c4, "pnl": 0x316f4,
}
const TABLE_FILE := "/__level_tables.json"


func load_rom_path(path: String) -> void:
	var bytes := FileAccess.get_file_as_bytes(path)
	if bytes.is_empty():
		rom_failed.emit("No se pudo leer el archivo.")
		return
	load_rom_bytes(bytes)


# --- Extracción --------------------------------------------------------------

func load_rom_bytes(bytes: PackedByteArray) -> void:
	status.emit("Comprobando ROM…")
	var rom := NdsRom.new()
	var err := rom.open(bytes)
	if err != "":
		rom_failed.emit(err)
		return
	if rom.game_code != EXPECTED_CODE:
		rom_failed.emit("Este ROM es %s. Se necesita New Super Mario Bros. de EE. UU. (A2DE)." % rom.game_code)
		return
	var missing := []
	for p in REQUIRED_FILES:
		if not rom.has_file(p):
			missing.append(p)
	if not missing.is_empty():
		rom_failed.emit("Al ROM le faltan archivos: %s" % ", ".join(missing))
		return
	warning = ""
	var ctx := HashingContext.new()
	ctx.start(HashingContext.HASH_SHA1)
	ctx.update(bytes)
	if ctx.finish().hex_encode() != EXPECTED_SHA1:
		warning = "Aviso: el ROM no coincide con el volcado limpio esperado. Puede funcionar igual."
	var extracted := {}
	for p in REQUIRED_FILES:
		extracted[p] = rom.get_file(p)
	for pre in LEVEL_PREFIXES:
		for p in rom.list_dir(pre):
			extracted[p] = rom.get_file(p)
	extracted[TABLE_FILE] = JSON.stringify(_level_tables(rom)).to_utf8_buffer()
	extracted[FONT_FILE] = rom.get_font()
	files = extracted
	save_cache()
	rom_loaded.emit()


func save_cache() -> void:
	var f := FileAccess.open(CACHE_PATH, FileAccess.WRITE)
	if f == null:
		return
	f.store_var({"version": CACHE_VERSION, "files": files})


func load_cache() -> void:
	if not FileAccess.file_exists(CACHE_PATH):
		return
	var f := FileAccess.open(CACHE_PATH, FileAccess.READ)
	if f == null:
		return
	var v = f.get_var()
	if typeof(v) == TYPE_DICTIONARY and v.get("version", 0) == CACHE_VERSION:
		files = v.get("files", {})


# --- Controles ---------------------------------------------------------------

func _register_inputs() -> void:
	var keys := {
		"move_left": [KEY_LEFT, KEY_A],
		"move_right": [KEY_RIGHT, KEY_D],
		"move_down": [KEY_DOWN, KEY_S],
		"move_up": [KEY_UP, KEY_W],
		"jump": [KEY_SPACE, KEY_Z],
		"run": [KEY_SHIFT, KEY_X],
		"pause": [KEY_ESCAPE, KEY_ENTER],
	}
	var pads := {
		"move_left": [JOY_BUTTON_DPAD_LEFT], "move_right": [JOY_BUTTON_DPAD_RIGHT],
		"move_down": [JOY_BUTTON_DPAD_DOWN], "move_up": [JOY_BUTTON_DPAD_UP],
		"jump": [JOY_BUTTON_A], "run": [JOY_BUTTON_X, JOY_BUTTON_B], "pause": [JOY_BUTTON_START],
	}
	for action in keys:
		if not InputMap.has_action(action):
			InputMap.add_action(action, 0.4)
		var existing := InputMap.action_get_events(action)
		for k in keys[action]:
			var have := false
			for e in existing:
				if e is InputEventKey and (e.physical_keycode == k or e.keycode == k):
					have = true
			if not have:
				var ev := InputEventKey.new()
				ev.physical_keycode = k
				InputMap.action_add_event(action, ev)
		for b in pads.get(action, []):
			var jb := InputEventJoypadButton.new()
			jb.button_index = b
			InputMap.action_add_event(action, jb)
	var axes := {"move_left": [JOY_AXIS_LEFT_X, -1.0], "move_right": [JOY_AXIS_LEFT_X, 1.0],
		"move_up": [JOY_AXIS_LEFT_Y, -1.0], "move_down": [JOY_AXIS_LEFT_Y, 1.0]}
	for action in axes:
		var jm := InputEventJoypadMotion.new()
		jm.axis = axes[action][0]
		jm.axis_value = axes[action][1]
		InputMap.action_add_event(action, jm)


func _level_tables(rom: NdsRom) -> Dictionary:
	var ov := rom.get_overlay(0)
	var t := {}
	for k in OV0_TABLES:
		var arr := []
		for i in 76:
			var o: int = OV0_TABLES[k] + i * 4
			var fid := (NdsRom.u32(ov, o) & 0xFFFF) + 131 if o + 4 <= ov.size() else -1
			arr.append(rom.path_of(fid))
		t[k] = arr
	return t


var _tables_cache := {}

## Archivo del tileset/fondo número `index` según las tablas del juego ("" si no hay).
func level_table(kind: String, index: int) -> String:
	if _tables_cache.is_empty() and files.has(TABLE_FILE):
		_tables_cache = JSON.parse_string((files[TABLE_FILE] as PackedByteArray).get_string_from_utf8())
	var arr: Array = _tables_cache.get(kind, [])
	return arr[index] if index >= 0 and index < arr.size() else ""


func course_names() -> PackedStringArray:
	var r := PackedStringArray()
	for p in files:
		var s: String = p
		if s.begins_with("/course/") and not s.ends_with("_bgdat.bin"):
			r.append(s.get_file().get_basename())
	r.sort()
	return r
