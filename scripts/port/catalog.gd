class_name PortCatalog
## Catálogo unificado de recursos (res://data/catalogo.json, generado por tools/catalogo/catalogo.py):
## formas de Mario (malla, textura, piezas), sonidos por evento (MMIM con alternativa del ROM) y
## sustituciones de clips. Un solo sitio para cambiar qué recurso usa cada cosa.

const PATH := "res://data/catalogo.json"
static var _c = null


static func data() -> Dictionary:
	if _c == null:
		_c = {}
		if FileAccess.file_exists(PATH):
			var j = JSON.parse_string(FileAccess.get_file_as_string(PATH))
			if j is Dictionary:
				_c = j
	return _c


## Reproduce el sonido de un evento: el wav del MMIM si está en los recursos (si no, su alternativa del
## ROM), o el del ROM, o la música.
static func sfx(event: String) -> void:
	var e: Dictionary = data().get("sonidos", {}).get(event, {})
	if e.is_empty():
		push_warning("catálogo: evento de sonido desconocido: " + event)
		return
	if e.has("bgm"):
		PortSound.bgm(String(e.bgm))
	elif e.has("wii"):
		PortSound.wii_se(String(e.wii), String(e.get("rom", "")))
	elif e.has("mmim"):
		PortSound.mod_se(String(e.mmim), String(e.get("rom", "")))
	elif e.has("rom"):
		PortSound.se(String(e.rom))


## Textura del cuerpo de una forma ("grande", "fuego", "hielo"…), o `fallback` si no está.
static func textura(forma: String, fallback := "") -> String:
	return String(data().get("formas", {}).get(forma, {}).get("textura", fallback))


## Aplica las sustituciones de clips del catálogo a un diccionario de clips del MMIM (devuelve una copia
## solo si cambia algo). `mvl_anims` = anims de mvl_mario.json (grupos "large"/"small").
static func sustituir_clips(src: Dictionary, mvl_anims: Dictionary) -> Dictionary:
	var out := src
	for k in data().get("sustituciones", {}):
		var s: Dictionary = data().sustituciones[k]
		var por: PackedStringArray = String(s.get("por", "")).split(":")
		if not out.has(k) or por.size() != 2 or not mvl_anims.has(por[0]) or not mvl_anims[por[0]].has(por[1]):
			continue
		if (out[k] as Array).size() <= int(s.get("si_fotogramas_mayor_que", 0)):
			continue
		if out == src:
			out = src.duplicate()
		out[k] = mvl_anims[por[0]][por[1]]
	return out
