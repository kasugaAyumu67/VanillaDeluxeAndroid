class_name PortModAssets
## Recursos de la copia del jugador de Mario vs Luigi y de MiiBumm's Mega Item Mod (flor de hielo y
## Super Hoja), extraídos con `tools/import_mod_assets.py`. No van en el proyecto: se leen en tiempo
## de ejecución, igual que la ROM. Carpeta: variable MOD_ASSETS, user://mod_assets o mod_assets/
## del proyecto (ignorada por git y fuera de las exportaciones).

static var _tex := {}
static var _json := {}
## Personaje del jugador: con Luigi ("luigi/"), las piezas del cuerpo se leen de mod_assets/luigi/
## (las mismas que las de Mario y con sus nombres; las saca import_mod_assets.py). Sin fallback a Mario.
static var character_dir := ""
static var _root := ""
const CHAR_FILES := ["mmim_large", "mmim_small", "mmim_body_", "mvl_all", "mvl_eyes", "mvl_head", "mvl_cap"]
## Piezas propias de cada personaje si las hay (si no, las de Mario): casco de hélice y pañuelo de Luigi.
const CHAR_OPTIONAL := ["mmim_polygon0_001", "scarf", "mmim_hammer_helmet", "mmim_hammer_shell"]


static func _char(name: String) -> String:
	if character_dir == "":
		return name
	for p in CHAR_FILES:
		if name.begins_with(p):
			return character_dir + name
	for p in CHAR_OPTIONAL:
		if name.begins_with(p) and root() != "" and FileAccess.file_exists(root().path_join(character_dir + name)):
			return character_dir + name
	return name


static func root() -> String:
	var env := OS.get_environment("MOD_ASSETS")
	# Predeterminado: junto al proyecto (mod_assets/), en user://, o donde GENERAR.bat los deja
	# (generar_mod_assets/mod_assets, hermana o madre del proyecto).
	if env != "" and FileAccess.file_exists(env.path_join("ice_flower.png")):
		return env
	if _root != "":
		return _root
	# Si hay varias copias (p. ej. una vieja en user://), la más reciente: GENERAR.bat reescribe todo.
	var proj := ProjectSettings.globalize_path("res://")
	var best := ""
	var best_t := -1
	for d in [OS.get_user_data_dir().path_join("mod_assets"), proj.path_join("mod_assets"),
			proj.path_join("../generar_mod_assets/mod_assets"), proj.path_join("../../generar_mod_assets/mod_assets")]:
		var f := String(d).path_join("ice_flower.png")
		if FileAccess.file_exists(f) and int(FileAccess.get_modified_time(f)) > best_t:
			best = d
			best_t = int(FileAccess.get_modified_time(f))
	_root = best
	return best


static func available() -> bool:
	return root() != ""


static func tex(name: String) -> Texture2D:
	name = _char(name)
	if _tex.has(name):
		return _tex[name]
	var t: Texture2D = null
	var p := root().path_join(name)
	if root() != "" and FileAccess.file_exists(p):
		var img := Image.load_from_file(p)
		if img:
			t = ImageTexture.create_from_image(img)
	_tex[name] = t
	return t


## Sonido de los mods (sfx/<nombre>.wav), o null si no está.
static func sfx(name: String) -> AudioStream:
	var key := "sfx/" + name
	if not _tex.has(key):
		var p := root().path_join(key + ".wav")
		_tex[key] = AudioStreamWAV.load_from_file(p) if root() != "" and FileAccess.file_exists(p) else null
	return _tex[key]


static func json(name: String) -> Variant:
	name = _char(name)
	if not _json.has(name):
		var p := root().path_join(name)
		_json[name] = JSON.parse_string(FileAccess.get_file_as_string(p)) if root() != "" and FileAccess.file_exists(p) else null
	return _json[name]
