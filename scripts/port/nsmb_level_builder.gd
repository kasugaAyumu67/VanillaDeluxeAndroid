class_name NsmbLevelBuilder
extends RefCounted
## Convierte un curso de NSMB DS (archivos del ROM del jugador) en datos para Godot:
## imagen del terreno, colisiones, bloques, monedas, sprites y fondos.

const TILE := 16

const LEVEL_1_1 := {
	"course": "/course/A01_1.bin",
	"bgdat": "/course/A01_1_bgdat.bin",
	"tilesets": [
		{"unt": "/BG_unt/A_J_jyotyu.bin", "hd": "/BG_unt/A_J_jyotyu_hd.bin",
			"ncg": "/BG_ncg/d_2d_A_J_jyotyu_ncg.bin", "ncl": "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin",
			"pnl": "/BG_pnl/d_2d_PA_A_J_jyotyu.bin", "chk": ""},
		{"unt": "/BG_unt/I_M_nohara.bin", "hd": "/BG_unt/I_M_nohara_hd.bin",
			"ncg": "/BG_ncg/d_2d_I_M_tikei_nohara_ncg.bin", "ncl": "/BG_ncl/d_2d_I_M_tikei_nohara_ncl.bin",
			"pnl": "/BG_pnl/d_2d_PA_I_M_nohara.bin", "chk": "/BG_chk/NoHaRaMainUnitChangeData.bin"},
		{"unt": "/BG_unt/I_S_nohara.bin", "hd": "/BG_unt/I_S_nohara_hd.bin",
			"ncg": "/BG_ncg/d_2d_I_S_tikei_nohara_ncg.bin", "ncl": "/BG_ncl/d_2d_I_S_tikei_nohara_ncl.bin",
			"pnl": "/BG_pnl/d_2d_PA_I_S_nohara.bin", "chk": "/BG_chk/NoHaRaSubUnitChangeData.bin"},
	],
	# Ranura de paleta extendida -> [tileset, mitad del NCL]
	"palette_slots": {0: [0, 0], 1: [0, 1], 2: [1, 0], 3: [1, 1], 6: [2, 0], 7: [2, 1], 8: [2, 1]},
	"backgrounds": [
		{"ncg": "/BG_ncg/d_2d_I_M_back_nohara_W1_1_ncg.bin", "ncl": "/BG_ncl/d_2d_I_M_back_nohara_W1_1_ncl.bin",
			"nsc": "/BG_nsc/d_2d_I_M_back_nohara_W1_1_nsc.bin", "tile_offset": 576, "palette_base": 10,
			# Nubes (BG1): medido en melonDS, 3/32 de la cámara y franjas con deriva (HDMA).
			"kx": 0.09375, "c": -5.0, "bands": [[0, 0.375], [297, 0.25], [344, 0.125], [377, 0.0]]},
		{"ncg": "/BG_ncg/d_2d_I_M_free_nohara_W1_1_ncg.bin", "ncl": "/BG_ncl/d_2d_I_M_free_nohara_W1_1_ncl.bin",
			"nsc": "/BG_nsc/d_2d_I_M_free_nohara_W1_1_nsc.bin", "tile_offset": 256, "palette_base": 8,
			# Colinas y castillo (BG3 afín): medido, 13/64 de la cámara − 10.
			"kx": 0.203125, "c": -10.0, "first_once": true},
	],
}

# Zona 3 del 1-1 (sala subterránea de la tubería). Paletas comprobadas en la VRAM del original:
# ranuras 0/1 = jyotyu_B (ladrillos azules), 2/3 = tikei_chika3.
const LEVEL_1_1_BONUS := {
	"course": "/course/A01_3.bin",
	"bgdat": "/course/A01_3_bgdat.bin",
	"tilesets": [
		{"unt": "/BG_unt/A_J_jyotyu.bin", "hd": "/BG_unt/A_J_jyotyu_hd.bin",
			"ncg": "/BG_ncg/d_2d_A_J_jyotyu_ncg.bin", "ncl": "/BG_ncl/d_2d_A_J_jyotyu_B_ncl.bin",
			"pnl": "/BG_pnl/d_2d_PA_A_J_jyotyu.bin", "chk": ""},
		{"unt": "/BG_unt/I_M_chika3.bin", "hd": "/BG_unt/I_M_chika3_hd.bin",
			"ncg": "/BG_ncg/d_2d_I_M_tikei_chika3_ncg.bin", "ncl": "/BG_ncl/d_2d_I_M_tikei_chika3_ncl.bin",
			"pnl": "/BG_pnl/d_2d_PA_I_M_chika3.bin", "chk": "/BG_chk/ChiKa3MainUnitChangeData.bin"},
	],
	"palette_slots": {0: [0, 0], 1: [0, 1], 2: [1, 0], 3: [1, 1]},
	"backgrounds": [
		{"ncg": "/BG_ncg/d_2d_I_M_back_chika3_ncg.bin", "ncl": "/BG_ncl/d_2d_I_M_back_chika3_ncl.bin",
			"nsc": "/BG_nsc/d_2d_I_M_back_chika3_R_nsc.bin", "tile_offset": 576, "palette_base": 10,
			"kx": 0.5, "c": 0.0},  # medido: mitad de la cámara
	],
}

## Configuración de cualquier zona sacada de sus propios datos (bloques 2, 3 y 4 del curso) y de
## las tablas del juego. Las dos zonas del 1-1 conservan sus valores medidos a mano.
## `heuristics` lista lo que no viene directamente de los datos (para el informe).
const BG_SCROLL_KX := {1: 0.5, 7: 0.09375, 8: 0.203125}  # medidos en 1-1 (7, 8) y su sala (1)

static func config_for(area: String) -> Dictionary:
	if area == "A01_1":
		return LEVEL_1_1
	if area == "A01_3":
		return LEVEL_1_1_BONUS
	var store = Engine.get_main_loop().root.get_node("/root/RomStore")
	var course: PackedByteArray = store.get_file("/course/%s.bin" % area)
	if course.size() < 14 * 8:
		return {}
	var blk := func(n: int) -> PackedByteArray:
		return course.slice(NdsRom.u32(course, n * 8), NdsRom.u32(course, n * 8) + NdsRom.u32(course, n * 8 + 4))
	var b2: PackedByteArray = blk.call(2)
	var b3: PackedByteArray = blk.call(3)
	var b4: PackedByteArray = blk.call(4)
	var heur := []
	var ts := _u16(b3, 4) if b3.size() >= 6 else 0
	var unt: String = store.level_table("unt", ts)
	if unt == "":
		return {}
	var name := unt.get_file()
	var ts0_ncl := "/BG_ncl/d_2d_A_J_jyotyu_ncl.bin"
	if "chika" in name:
		ts0_ncl = "/BG_ncl/d_2d_A_J_jyotyu_B_ncl.bin"
		heur.append("paleta común B por ser subterráneo")
	var tilesets := [
		{"unt": "/BG_unt/A_J_jyotyu.bin", "hd": "/BG_unt/A_J_jyotyu_hd.bin",
			"ncg": "/BG_ncg/d_2d_A_J_jyotyu_ncg.bin", "ncl": ts0_ncl,
			"pnl": "/BG_pnl/d_2d_PA_A_J_jyotyu.bin", "chk": ""},
		{"unt": unt, "hd": store.level_table("unt_hd", ts), "ncg": store.level_table("ncg", ts),
			"ncl": store.level_table("ncl", ts), "pnl": store.level_table("pnl", ts), "chk": store.level_table("chk", ts)},
	]
	var slots := {0: [0, 0], 1: [0, 1], 2: [1, 0], 3: [1, 1]}
	# Ranura 2: el ROM solo trae un juego secundario (I_S_nohara) y lo usan 64 zonas de todos los
	# mundos, así que va siempre (como en el 1-1).
	tilesets.append(LEVEL_1_1.tilesets[2])
	slots.merge({6: [2, 0], 7: [2, 1], 8: [2, 1]})
	var bgs := []
	for pair in [[b2, "top", 576, 10], [b4, "bot", 256, 8]]:
		var b: PackedByteArray = pair[0]
		if b.size() < 12:
			continue
		var id := _u16(b, 2)
		var nsc: String = store.level_table(pair[1] + "_nsc", id) if id != 0xFFFF else ""
		if nsc == "":
			continue
		var sv := _u16(b, 10)
		if not BG_SCROLL_KX.has(sv):
			heur.append("scroll de fondo %d sin medir" % sv)
		bgs.append({"ncg": store.level_table(pair[1] + "_ncg", id), "ncl": store.level_table(pair[1] + "_ncl", id),
			"nsc": nsc, "tile_offset": pair[2], "palette_base": pair[3], "kx": BG_SCROLL_KX.get(sv, 0.25), "c": 0.0})
	return {"course": "/course/%s.bin" % area, "bgdat": "/course/%s_bgdat.bin" % area,
		"tilesets": tilesets, "palette_slots": slots, "backgrounds": bgs, "heuristics": heur, "tileset_index": ts}


# Tileset 0 (común) no trae tabla de comportamiento en archivo: se clasifica por map16.
const TS0_COIN := [34]
const TS0_SOLID := [25, 55, 56]
const TS0_HIDDEN := [177, 178, 179, 180]
const TS0_PIPE := [112, 113, 116, 132, 158, 159, 174, 175, 128, 129, 114, 115, 117, 130, 131, 133, 124, 125, 140, 141, 206, 207, 220, 221]
## Textura de I_dokan.nsbtx para cada tile de tubería del tileset 0 (sacado de los objetos 53-59:
## 53 vertical boca arriba, 54 boca abajo, 55 horizontal boca izquierda, 56 boca derecha, 59 cruce).
## Los que no están aquí (158/159/174/175) siguen el cálculo por vecinos.
const PIPE_TEX := {112: "I_do_lu", 113: "I_do_ru", 116: "I_do_ld", 132: "I_do_rd",
	128: "I_do_d_ld", 129: "I_do_d_rd",
	114: "I_do_yoko_lu", 130: "I_do_yoko_ld", 117: "I_do_yoko_u", 133: "I_do_yoko_d",
	115: "I_do_yoko_ru", 131: "I_do_yoko_rd",
	206: "I_do_ld", 207: "I_do_rd", 220: "I_do_d_ld", 221: "I_do_d_rd",  # objeto 112: boca abajo
	124: "I_do_kousa_y_lu", 125: "I_do_kousa_y_ru", 140: "I_do_kousa_y_ld", 141: "I_do_kousa_y_rd"}
const USED_BLOCK_MAP16 := 24  # bloque vacío (comprobado píxel a píxel con el original)
const PIPE_TEXTURES := "/polygon_unit/I_dokan.nsbtx"
const ANIM_TILES := "/BG_ncg/d_2d_TEN_A_J_jyotyu_ncg.bin"
# Animaciones de tiles del tileset común (medidas en el juego original, en fotogramas de 60 Hz).
# map16 -> [tiles que sustituye (TL,TR,BL,BR), tile inicial en TEN, duración de cada fotograma]
const TILE_ANIMS := {
	34: [[14, 15, 16, 17], 0, [8, 8, 8, 8]],     # moneda
	80: [[6, 7, 8, 9], 16, [0, 56, 6, 6]],       # ladrillo (destello)
	71: [[2, 3, 4, 5], 32, [12, 8, 8, 8]],       # bloque "?"
}
# Contenido de bloques según el map16, comprobado golpeándolos en el juego original (melonDS):
# 64 = Superchampiñón, 71 = moneda, 77 = Megachampiñón; ladrillos 84/85/86 = una moneda.
# 81 = ladrillo con champiñón/flor (comprobado en melonDS, ladrillo (118,24) del 1-1). 83 = champiñón 1UP (ladrillo (105,13), comprobado).
const QBLOCK_CONTENTS := {64: "mushroom", 65: "star", 71: "coin", 77: "mega"}  # 65/82 = estrella (orden de contenidos de los objetos 30–43 y 44–52 del tileset común)
const BRICK_CONTENTS := {80: "", 81: "mushroom", 82: "star", 83: "1up", 84: "coin", 85: "coin", 86: "coin"}

var _get: Callable
var _tiles := PackedByteArray()
var _palettes := {}       # ranura -> PackedColorArray(256)
var _map16 := []          # por tileset: Array de [e0,e1,e2,e3]
var _objects := []        # por tileset: Array de filas
var _behaviors := []      # por tileset: PackedInt32Array
var _sub_cache := {}
var _m16_cache := {}


func _init(file_getter: Callable) -> void:
	_get = file_getter


static func _u16(b: PackedByteArray, o: int) -> int:
	return b[o] | (b[o + 1] << 8)


func _file(path: String) -> PackedByteArray:
	return NdsRom.lz77(_get.call(path))


func build(cfg: Dictionary = LEVEL_1_1) -> Dictionary:
	_load_tilesets(cfg)
	var course: PackedByteArray = _get.call(cfg.course)
	var blocks := []
	for i in 14:
		blocks.append(course.slice(NdsRom.u32(course, i * 8), NdsRom.u32(course, i * 8) + NdsRom.u32(course, i * 8 + 4)))

	var cells := {}      # Vector2i -> id map16 global
	var slopes := []     # polígonos en celdas
	var slope_cells := {}
	var bg: PackedByteArray = _get.call(cfg.bgdat)
	var i := 0
	while i + 10 <= bg.size():
		var t := _u16(bg, i)
		if t == 0xFFFF:
			break
		var x := _u16(bg, i + 2)
		var y := _u16(bg, i + 4)
		var w := _u16(bg, i + 6)
		var h := _u16(bg, i + 8)
		i += 10
		# Algunas zonas traen objetos con coordenadas o tamaños fuera de rango (≥ 0x8000, p. ej.
		# E08_1, H07_1): el juego no los dibuja; aquí se ignoran para no generar mapas gigantes.
		if x >= 0x8000 or y >= 0x8000 or w >= 0x1000 or h >= 0x1000:
			continue
		var ts := (t >> 12) & 3
		var num := t & 0xFFF
		var r := _render_object(ts, num, w, h)
		for c in r.cells:
			cells[Vector2i(x, y) + c] = r.cells[c]
		if OS.get_environment("OBJDBG") != "" and ts == 0 and num >= int(OS.get_environment("OBJDBG")) and num < int(OS.get_environment("OBJDBG")) + 20:
			print("objdbg ts%d obj%d (%d,%d): %s" % [ts, num, x, y, r.cells])
		var obj_polys := []
		for poly in r.slopes:
			var moved := PackedVector2Array()
			for p in poly:
				moved.append((p + Vector2(x, y)) * TILE)
			obj_polys.append(moved)
		for mp in _merge_slope_chain(obj_polys):
			slopes.append(_extend_top(mp))
		for c in r.slope_cells:
			slope_cells[Vector2i(x, y) + c] = true

	var size := Vector2i.ZERO
	for c in cells:
		size.x = maxi(size.x, c.x + 1)
		size.y = maxi(size.y, c.y + 1)

	var result := {
		"size_tiles": size, "terrain": null, "solid_rects": [], "cap_rects": [], "slopes": slopes,
		"coins": [], "qblocks": [], "bricks": [], "hidden": [], "pipes": [], "pipe_groups": [],
		"sprites": [], "entrances": [], "view": Rect2(), "time": 400,
		"backgrounds": [], "textures": {}, "views": [], "zones": {}, "water": [],
	}

	var img := Image.create_empty(size.x * TILE, size.y * TILE, false, Image.FORMAT_RGBA8)
	var solid := {}
	if OS.get_environment("TILEDBG") != "":
		var tb := OS.get_environment("TILEDBG").split(",")
		_tiledbg = Rect2i(int(tb[0]), int(tb[1]), int(tb[2]) - int(tb[0]), int(tb[3]) - int(tb[1]))
	for c in cells:
		var id: int = cells[c]
		var kind := _kind(id)
		if _tiledbg.has_point(c):
			print("TILE %s id %d kind %s beh %08x" % [c, id, kind, _behavior(id)])
		match kind:
			"coin":
				result.coins.append(c)
				continue
			"qblock":
				result.qblocks.append({"cell": c, "contents": QBLOCK_CONTENTS.get(id, "coin")})
				continue
			"brick":
				result.bricks.append({"cell": c, "contents": BRICK_CONTENTS.get(id, ""), "id": id})
				continue
			"hidden":
				result.hidden.append(c)
				continue
			"pipe":
				result.pipes.append(c)
				_pipe_ids[c] = id
				continue
		# Tiles con comportamiento de pendiente fuera de un objeto pendiente (p. ej. la esquina donde
		# la cuesta se une al llano): el original los pisa como suelo plano (medido en el 1-1).
		if kind == "solid" and not slope_cells.has(c):
			solid[c] = true
		elif kind == "slope" and not slope_cells.has(c) and _tile_slope(id, c) != null:
			# Pendiente suelta (p. ej. el borde redondeado de una plataforma seta, 1-3): el original
			# la sigue según el tipo de pendiente del tile (CollisionMgr::SlopeType, medido en melonDS A03_1).
			slopes.append(_tile_slope(id, c))
		elif kind == "slope" and not slope_cells.has(c):
			# Remate de cuesta: suelo plano, pero 1 px más estrecho del lado de la cuesta (medido: Mario
			# no aterriza en él con el pie a 0,96 px dentro; el original sigue la cuesta por el centro).
			var r := Rect2(Vector2(c) * TILE, Vector2(TILE, TILE))
			# Si el remate queda bajo la superficie de una cuesta (escalones de relleno debajo de ella),
			# no se pone: su esquina asomaba 1 px por encima de la cuesta y los enemigos chocaban ahí
			# (trazas de melonDS, A04_1).
			var under := false
			for poly in slopes:
				if Geometry2D.is_point_in_polygon(Vector2(c) * TILE + Vector2(TILE / 2.0, 1.0), poly):
					under = true
					break
			if under:
				continue
			if slope_cells.has(c + Vector2i(-1, 0)):
				r = r.grow_individual(-1, 0, 0, 0)
			if slope_cells.has(c + Vector2i(1, 0)):
				r = r.grow_individual(0, 0, -1, 0)
			result.cap_rects.append(r)
		var tex := _map16_image(id)
		img.blend_rect(tex, Rect2i(0, 0, TILE, TILE), c * TILE)
	result.pipe_groups = _pipe_groups(result.pipes)
	result.terrain = img
	result.solid_rects = _merge_rects(solid)
	result.textures = {
		"coin": _map16_image(34), "qblock": _map16_image(71), "brick": _map16_image(80),
		"used": _map16_image(USED_BLOCK_MAP16),
	}
	result.anim = {}
	var ten := _file(ANIM_TILES)
	for id in TILE_ANIMS:
		var spec: Array = TILE_ANIMS[id]
		var frames := []
		for f in 4:
			var over := {}
			var tb: int = spec[1]
			var src := [tb + 2 * f, tb + 2 * f + 1, tb + 8 + 2 * f, tb + 9 + 2 * f]
			for k in 4:
				over[spec[0][k]] = ten.slice(src[k] * 64, src[k] * 64 + 64)
			frames.append(_map16_image_over(id, over))
		result.anim[id] = {"frames": frames, "durations": spec[2]}

	# Bloque 0: ajustes (tiempo en +4). Bloque 5: entradas. Bloque 6: sprites. Bloque 7: vistas.
	if blocks[0].size() >= 6:
		result.time = _u16(blocks[0], 4)
		result.start_entrance = blocks[0][0]  # StageHeader::entrances[0] (NSMB-Code-Reference)
	var en: PackedByteArray = blocks[5]
	for k in range(0, en.size() - 19, 20):
		# +8 número, +9 zona destino, +12 entrada destino, +14 tipo (3 tubería arriba, 4 abajo,
		# 5/6 laterales), +15 ajustes (0x80 = solo salida).
		result.entrances.append({"pos": Vector2(_u16(en, k), _u16(en, k + 2)), "id": en[k + 8],
			"dest_area": en[k + 9], "dest_id": en[k + 12], "type": en[k + 14], "flags": en[k + 15]})
	var sp: PackedByteArray = blocks[6]
	for k in range(0, sp.size() - 11, 12):
		var typ := _u16(sp, k)
		if typ == 0xFFFF:
			break
		result.sprites.append({"type": typ, "cell": Vector2i(_u16(sp, k + 2), _u16(sp, k + 4)), "data": sp.slice(k + 6, k + 12)})
	var vw: PackedByteArray = blocks[7]
	if vw.size() >= 8:
		result.view = Rect2(_u16(vw, 0), _u16(vw, 2), _u16(vw, 4), _u16(vw, 6))
	# Vistas (bloque 7, 16 bytes cada una: x, y, ancho, alto en px) y agua: el sprite 316 marca la
	# altura de la superficie (su Y) y el agua llena la vista que lo contiene desde ahí hasta abajo.
	# Está en las 7 zonas submarinas (tileset W_M_suichu) y en 2 más; en las totalmente submarinas
	# su Y coincide con el borde superior de la vista.
	result.views = []
	result.view_bgm = []  # StageView.bgmID (NSMB-Code-Reference: byte 10 de cada vista) = número de secuencia
	for k in range(0, vw.size() - 15, 16):
		result.views.append(Rect2(_u16(vw, k), _u16(vw, k + 2), _u16(vw, k + 4), _u16(vw, k + 6)))
		result.view_bgm.append(vw[k + 10])
	# Zonas (bloque 8, StageZone de NSMB-Code-Reference: x, y, ancho, alto en px, id): las usan el
	# generador de Lakitu y otros sprites que se limitan a una zona.
	result.zones = {}
	if blocks.size() > 8:
		var zb: PackedByteArray = blocks[8]
		for k in range(0, zb.size() - 11, 12):
			result.zones[int(zb[k + 8])] = Rect2(_u16(zb, k), _u16(zb, k + 2), _u16(zb, k + 4), _u16(zb, k + 6))
	result.water = []
	for s in result.sprites:
		# 316 ("Water FG effect", zonas submarinas enteras) y 231 ("Water", agua real con superficie):
		# los dos marcan la altura del agua con su Y y llenan la vista que los contiene hacia abajo.
		if s.type != 316 and s.type != 231:
			continue
		var p := Vector2(s.cell) * TILE
		var zone := Rect2()
		for v: Rect2 in result.views:
			if p.x >= v.position.x and p.x < v.end.x and p.y >= v.position.y and p.y < v.end.y:
				zone = Rect2(v.position.x, p.y, v.size.x, v.end.y - p.y)
				break
		if zone.size == Vector2.ZERO:
			zone = Rect2(0, p.y, size.x * TILE, size.y * TILE - p.y)
		result.water.append(zone)

	# Caminos (bloque 10: id, nodo inicial, nº de nodos; bloque 12: nodos de 16 bytes con x, y y
	# velocidad en 1/4096 px/f). Los usa el autoscroll (sprite 218).
	result.paths = {}
	var ph: PackedByteArray = blocks[10]
	var pn: PackedByteArray = blocks[12]
	for k in range(0, ph.size() - 7, 8):
		var nodes := []
		for n in _u16(ph, k + 4):
			var o := (_u16(ph, k + 2) + n) * 16
			if o + 16 > pn.size():
				break
			nodes.append({"pos": Vector2(_u16(pn, o), _u16(pn, o + 2)), "speed": NdsRom.u32(pn, o + 4), "accel": _u16(pn, o + 8)})
		result.paths[ph[k]] = nodes

	for b in cfg.backgrounds:
		result.backgrounds.append({"image": _render_background(b), "kx": b.kx, "c": b.c, "bands": b.get("bands", []), "first_once": b.get("first_once", false)})
	return result


# --- Tilesets ----------------------------------------------------------------

func _load_tilesets(cfg: Dictionary) -> void:
	var ncl := []
	for ts in cfg.tilesets:
		_tiles.append_array(_file(ts.ncg))
		ncl.append(_colors(_file(ts.ncl)))
		var m: PackedByteArray = _file(ts.pnl)
		var entries := []
		for k in range(0, m.size() - 7, 8):
			entries.append([_u16(m, k), _u16(m, k + 2), _u16(m, k + 4), _u16(m, k + 6)])
		_map16.append(entries)
		_objects.append(_parse_objects(_file(ts.unt), _file(ts.hd)))
		var beh := PackedInt32Array()
		if ts.chk != "":
			var c: PackedByteArray = _file(ts.chk)
			for k in range(0, c.size() - 3, 4):
				beh.append(NdsRom.u32(c, k))
		_behaviors.append(beh)
	for slot in cfg.palette_slots:
		var s: Array = cfg.palette_slots[slot]
		_palettes[slot] = ncl[s[0]].slice(s[1] * 256, s[1] * 256 + 256)


static func _colors(p: PackedByteArray) -> PackedColorArray:
	var out := PackedColorArray()
	for k in range(0, p.size() - 1, 2):
		var v := p[k] | (p[k + 1] << 8)
		out.append(Color8((v & 31) * 255 / 31, ((v >> 5) & 31) * 255 / 31, ((v >> 10) & 31) * 255 / 31))
	return out


static func _parse_objects(unt: PackedByteArray, hd: PackedByteArray) -> Array:
	var objs := []
	for o in range(hd.size() / 4):
		var i := _u16(hd, o * 4)
		var rows := []
		var row := []
		while i < unt.size():
			var b := unt[i]
			if b == 0xFF:
				break
			if b == 0xFE:
				rows.append(row)
				row = []
				i += 1
				continue
			if b & 0x80:
				row.append({"slope": b})
				i += 1
				continue
			row.append({"ctrl": b, "id": unt[i + 1] | (unt[i + 2] << 8)})
			i += 3
		if not row.is_empty():
			rows.append(row)
		objs.append(rows)
	return objs


func _m16_entry(id: int):
	if id < 256:
		return _map16[0][id] if id < _map16[0].size() else null
	if id < 1024:
		return _map16[1][id - 256] if id - 256 < _map16[1].size() else null
	if _map16.size() < 3:
		return null
	return _map16[2][id - 1024] if id - 1024 < _map16[2].size() else null


var _tiledbg := Rect2i()
## Superficie de un tile con comportamiento de pendiente (TileType::Slope, tipo en el byte bajo):
## alturas izquierda/derecha dentro del tile (0 = arriba). null si es plano (Edge) o no se
## conoce (1x2, techo).
func _tile_slope(id: int, c: Vector2i) -> Variant:
	var b := _behavior(id)
	if b & 0x400000:
		return null
	var t := b & 0xFF
	var lr: Array
	match t:
		0: lr = [16, 0]
		1: lr = [0, 16]
		2: lr = [16, 8]
		3: lr = [8, 0]
		4: lr = [0, 8]
		5: lr = [8, 16]
		11, 12, 13, 14: lr = [16 - 4 * (t - 11), 12 - 4 * (t - 11)]
		15, 16, 17, 18: lr = [4 * (t - 15), 4 * (t - 14)]
		_: return null
	var p := Vector2(c) * TILE
	var drop := 3.0 * absf(float(lr[0] - lr[1])) / TILE  # igual que las pendientes de objeto
	return PackedVector2Array([p + Vector2(0, minf(lr[0] + drop, TILE)), p + Vector2(TILE, minf(lr[1] + drop, TILE)),
		p + Vector2(TILE, TILE), p + Vector2(0, TILE)])

func _behavior(id: int) -> int:
	if id >= 256 and id < 1024:
		var j := id - 256
		return _behaviors[1][j] if j < _behaviors[1].size() else 0
	if id >= 1024 and _behaviors.size() > 2:
		var j := id - 1024
		return _behaviors[2][j] if j < _behaviors[2].size() else 0
	return 0


func _kind(id: int) -> String:
	if id < 256:
		if id in TS0_COIN: return "coin"
		if id >= 64 and id <= 79: return "qblock"
		if id >= 80 and id <= 95: return "brick"
		if id in TS0_HIDDEN: return "hidden"
		if id in TS0_PIPE: return "pipe"
		if id in TS0_SOLID: return "solid"
		return "none"
	var b := _behavior(id)
	if b & 0x200000:
		return "slope"
	return "solid" if b != 0 else "none"


func _subtile(e: int) -> Image:
	if _sub_cache.has(e):
		return _sub_cache[e]
	var t := e & 0x3FF
	var hf := (e & 0x400) != 0
	var vf := (e & 0x800) != 0
	var pal: PackedColorArray = _palettes.get(e >> 12, _palettes[0])
	var px := PackedByteArray()
	px.resize(256)
	if t != 0 and (t + 1) * 64 <= _tiles.size():
		for y in 8:
			for x in 8:
				var c := _tiles[t * 64 + y * 8 + x]
				if c == 0:
					continue
				var dx := 7 - x if hf else x
				var dy := 7 - y if vf else y
				var col := pal[c]
				var o := (dy * 8 + dx) * 4
				px[o] = col.r8
				px[o + 1] = col.g8
				px[o + 2] = col.b8
				px[o + 3] = 255
	var img := Image.create_from_data(8, 8, false, Image.FORMAT_RGBA8, px)
	_sub_cache[e] = img
	return img


func _map16_image(id: int) -> Image:
	if _m16_cache.has(id):
		return _m16_cache[id]
	var img := Image.create_empty(TILE, TILE, false, Image.FORMAT_RGBA8)
	var e = _m16_entry(id)
	if e != null:
		var offs := [Vector2i(0, 0), Vector2i(8, 0), Vector2i(0, 8), Vector2i(8, 8)]
		for k in 4:
			img.blit_rect(_subtile(e[k]), Rect2i(0, 0, 8, 8), offs[k])
	_m16_cache[id] = img
	return img


## Igual que _map16_image pero sustituyendo los datos de algunos tiles (animaciones).
func _map16_image_over(id: int, over: Dictionary) -> Image:
	var img := Image.create_empty(TILE, TILE, false, Image.FORMAT_RGBA8)
	var e = _m16_entry(id)
	if e == null:
		return img
	var offs := [Vector2i(0, 0), Vector2i(8, 0), Vector2i(0, 8), Vector2i(8, 8)]
	for k in 4:
		var ent: int = e[k]
		var t := ent & 0x3FF
		var sub: Image
		if over.has(t):
			var saved := _tiles.slice(t * 64, t * 64 + 64)
			for b in 64:
				_tiles[t * 64 + b] = over[t][b]
			_sub_cache.erase(ent)
			sub = _subtile(ent)
			for b in 64:
				_tiles[t * 64 + b] = saved[b]
			_sub_cache.erase(ent)
		else:
			sub = _subtile(ent)
		img.blit_rect(sub, Rect2i(0, 0, 8, 8), offs[k])
	return img


# --- Objetos -----------------------------------------------------------------

func _render_object(ts: int, num: int, w: int, h: int) -> Dictionary:
	var out := {"cells": {}, "slopes": [], "slope_cells": {}}
	if num >= _objects[ts].size():
		return out
	var rows: Array = _objects[ts][num]
	for r in rows:
		if not r.is_empty() and r[0].has("slope"):
			return _render_slope(rows, w, h)
	var tile_rows := []
	for r in rows:
		var tr: Array = r.filter(func(t): return t.has("id"))
		if not tr.is_empty():
			tile_rows.append(tr)
	if tile_rows.is_empty():
		return out
	var seq := _fill(tile_rows, h, func(row): return row.any(func(t): return t.ctrl & 2))
	for y in seq.size():
		var line := _fill(seq[y], w, func(t): return t.ctrl & 1)
		for x in line.size():
			out.cells[Vector2i(x, y)] = line[x].id
	return out


## Reparte inicio / parte repetible / final para llenar n posiciones (como NSMB).
static func _fill(items: Array, n: int, is_rep: Callable) -> Array:
	var rep := []
	for k in items.size():
		if is_rep.call(items[k]):
			rep.append(k)
	var out := []
	if rep.is_empty():
		for k in n:
			out.append(items[k % items.size()])
		return out
	var beg := items.slice(0, rep[0])
	var mid := items.slice(rep[0], rep[-1] + 1)
	var end := items.slice(rep[-1] + 1)
	for k in n:
		if k < beg.size():
			out.append(beg[k])
		elif k >= n - end.size():
			out.append(end[k - (n - end.size())])
		else:
			out.append(mid[(k - beg.size()) % mid.size()])
	return out


func _render_slope(rows: Array, w: int, h: int) -> Dictionary:
	var out := {"cells": {}, "slopes": [], "slope_cells": {}}
	var secs := []
	for r in rows:
		var rr: Array = r
		if not rr.is_empty() and rr[0].has("slope"):
			secs.append({"ctrl": rr[0].slope, "rows": []})
			rr = rr.slice(1)
		if not secs.is_empty():
			secs[-1].rows.append(rr.filter(func(t): return t.has("id")))
	var main: Dictionary = secs[0]
	var ctrl: int = main.ctrl
	var mr: Array = main.rows
	var sh := mr.size()
	var sw := 1
	for r in mr:
		sw = maxi(sw, r.size())
	var fill: Array = secs[1].rows if secs.size() > 1 else []
	var left := (ctrl & 1) != 0
	var is_ceil := (ctrl & 2) != 0
	var steps := maxi(1, (w + sw - 1) / sw)
	for s in steps:
		var x0 := s * sw
		var y0: int
		if not is_ceil:
			y0 = s * sh if left else h - sh - s * sh
		else:
			y0 = h - sh - s * sh if left else s * sh
		for yy in mr.size():
			for xx in mr[yy].size():
				var c := Vector2i(x0 + xx, y0 + yy)
				if c.x >= 0 and c.x < w and c.y >= 0 and c.y < h:
					out.cells[c] = mr[yy][xx].id
					out.slope_cells[c] = true
		if not is_ceil:
			var x1 := minf(x0 + sw, w)
			var poly := PackedVector2Array()
			# El original sigue las pendientes con un punto en el centro de Mario, pero su pie es
			# de ±3 px: se baja la superficie 3·pendiente px (en celdas) para que el borde del pie
			# quede a la altura que tendría el centro (medido en el 1-1).
			var drop := 3.0 / TILE * float(sh) / float(sw)
			if left:
				poly = PackedVector2Array([Vector2(x0, y0 + drop), Vector2(x1, y0 + sh + drop), Vector2(x0, y0 + sh + drop)])
			else:
				poly = PackedVector2Array([Vector2(x0, y0 + sh + drop), Vector2(x1, y0 + drop), Vector2(x1, y0 + sh + drop)])
			out.slopes.append(poly)
		if not fill.is_empty():
			var ys := range(y0 + sh, h) if not is_ceil else range(0, y0)
			var k := 0
			for y in ys:
				var r: Array = fill[k % fill.size()]
				k += 1
				for xx in r.size():
					if x0 + xx < w:
						out.cells[Vector2i(x0 + xx, y)] = r[xx].id
	return out


# --- Colisión y extras -------------------------------------------------------

static func _merge_rects(solid: Dictionary) -> Array:
	# Tramos horizontales por fila, luego se juntan verticalmente si coinciden.
	var rows := {}
	for c in solid:
		if not rows.has(c.y):
			rows[c.y] = []
		rows[c.y].append(c.x)
	var open := {}  # Vector2i(x0,x1) -> Rect2i
	var done := []
	var ys := rows.keys()
	ys.sort()
	var prev_y := -999
	for y in ys:
		var xs: Array = rows[y]
		xs.sort()
		var runs := []
		var start: int = xs[0]
		var last: int = xs[0]
		for k in range(1, xs.size()):
			if xs[k] == last + 1:
				last = xs[k]
			else:
				runs.append(Vector2i(start, last))
				start = xs[k]
				last = xs[k]
		runs.append(Vector2i(start, last))
		var next_open := {}
		for run in runs:
			if y == prev_y + 1 and open.has(run):
				var r: Rect2i = open[run]
				r.size.y += 1
				next_open[run] = r
				open.erase(run)
			else:
				next_open[run] = Rect2i(run.x, y, run.y - run.x + 1, 1)
		done.append_array(open.values())
		open = next_open
		prev_y = y
	done.append_array(open.values())
	return done


## Cada tubería (grupo de casillas de tubería conectadas) va aparte del terreno para que Mega Mario
## pueda romperla: rectángulo en casillas e imagen propia.
var _pipe_ids := {}


## Une los triángulos de una misma cuesta (uno por cada 2×1 casillas) en un solo polígono. Separados,
## cada uno deja un borde vertical en la unión y los enemigos chocaban ahí y se daban la vuelta; en el
## original la cuesta es continua (trazas de melonDS, A04_1). Solo une triángulos de suelo (ángulo
## recto abajo) encadenados con la misma pendiente.
## La cuesta se baja 3·pendiente px para el pie de ±3 px (ver _render_slope); arriba eso dejaba un
## escalón de 3 px con el llano. Se prolonga la superficie 3 px hacia el lado alto (hasta la altura
## del llano), como sigue el original la cuesta por el centro (melonDS, A01_3: el Goomba baja la
## cuesta de 45° sin caer).
func _extend_top(poly: PackedVector2Array) -> PackedVector2Array:
	var hi_i := 0
	for i in poly.size():
		if poly[i].y < poly[hi_i].y:
			hi_i = i
	var hi := poly[hi_i]
	var lo := Vector2.INF
	for q in poly:
		if not is_equal_approx(q.x, hi.x) and (lo == Vector2.INF or q.y < lo.y or (is_equal_approx(q.y, lo.y) and absf(q.x - hi.x) < absf(lo.x - hi.x))):
			lo = q
	if lo == Vector2.INF or is_equal_approx(lo.y, hi.y):
		return poly
	var sx := signf(hi.x - lo.x)
	var k := absf(hi.y - lo.y) / absf(hi.x - lo.x)
	var out := PackedVector2Array()
	for i in poly.size():
		var q := poly[i]
		if i == hi_i:
			out.append(Vector2(q.x + 3.0 * sx, q.y - 3.0 * k))
		elif is_equal_approx(q.x, hi.x):
			out.append(Vector2(q.x + 3.0 * sx, q.y))
		else:
			out.append(q)
	return out


func _merge_slope_chain(polys: Array) -> Array:
	if polys.size() < 2:
		return polys
	var surf := []  # [inicio, fin] de la superficie de cada triángulo
	for poly in polys:
		if poly.size() != 3:
			return polys
		var ys := [poly[0].y, poly[1].y, poly[2].y]
		var bottom: float = ys.max()
		var top_pts := []
		for q in poly:
			if q.y < bottom or top_pts.is_empty():
				top_pts.append(q)
		var low := []
		for q in poly:
			if is_equal_approx(q.y, bottom):
				low.append(q)
		if low.size() != 2:
			return polys
		# superficie: el punto alto y el punto bajo que no está en la vertical del alto
		var hi: Vector2 = poly[ys.find(ys.min())]
		var lo: Vector2 = low[0] if not is_equal_approx(low[0].x, hi.x) else low[1]
		surf.append([hi, lo] if hi.x < lo.x else [lo, hi])
	surf.sort_custom(func(a, b): return a[0].x < b[0].x)
	for i in range(1, surf.size()):
		if not surf[i][0].is_equal_approx(surf[i - 1][1]):
			return polys
	var a0: Vector2 = surf[0][0]
	var a1: Vector2 = surf[-1][1]
	var bottom := maxf(a0.y, a1.y)
	var out := PackedVector2Array([a0, a1])
	if not is_equal_approx(a1.y, bottom):
		out.append(Vector2(a1.x, bottom))
	if not is_equal_approx(a0.y, bottom):
		out.append(Vector2(a0.x, bottom))
	return [out]


func _pipe_groups(pipes: Array) -> Array:
	var left := {}
	for c in pipes:
		left[c] = true
	var groups := []
	while not left.is_empty():
		var start: Vector2i = left.keys()[0]
		var stack := [start]
		var cells := []
		left.erase(start)
		while not stack.is_empty():
			var c: Vector2i = stack.pop_back()
			cells.append(c)
			for d in [Vector2i(1, 0), Vector2i(-1, 0), Vector2i(0, 1), Vector2i(0, -1)]:
				if left.has(c + d):
					left.erase(c + d)
					stack.append(c + d)
		var r := Rect2i(cells[0], Vector2i.ONE)
		for c in cells:
			r = r.merge(Rect2i(c, Vector2i.ONE))
		var img := Image.create_empty(r.size.x * TILE, r.size.y * TILE, false, Image.FORMAT_RGBA8)
		var local := []
		var ids := {}
		for c in cells:
			local.append(c - r.position)
			ids[c - r.position] = _pipe_ids.get(c, 0)
		_paint_pipes(img, local, ids)
		groups.append({"rect": r, "image": img, "cells": cells})
	return groups


## Las tuberías de NSMB DS no están en los tiles del nivel: el juego las dibuja como polígonos
## con las texturas de `polygon_unit/I_dokan.nsbtx` (I_do_lu/ru = boca, I_do_ld/rd = cuerpo).
func _paint_pipes(img: Image, pipes: Array, ids := {}) -> void:
	var tex := NitroModel.new().parse_btx(NdsRom.lz77(_get.call(PIPE_TEXTURES)))
	if tex.is_empty():
		return
	var pipe_set := {}
	for c in pipes:
		pipe_set[c] = true
	for c in pipes:
		var is_top := not pipe_set.has(c + Vector2i(0, -1))
		var is_left := not pipe_set.has(c + Vector2i(-1, 0))
		var name: String = PIPE_TEX.get(ids.get(c, 0), "I_do_%s%s" % ["l" if is_left else "r", "u" if is_top else "d"])
		var t: Image = tex.get(name)
		if t:
			img.blend_rect(t, Rect2i(0, 0, TILE, TILE), c * TILE)


func _render_background(b: Dictionary) -> Image:
	var g := _file(b.ncg)
	var pal := _colors(_file(b.ncl))
	var s := _file(b.nsc)
	var w := 64
	var count := s.size() / 2
	var h := count / w
	var px := PackedByteArray()
	px.resize(w * 8 * h * 8 * 4)
	var stride := w * 8 * 4
	for k in count:
		var v := _u16(s, k * 2)
		var t := (v & 0x3FF) - int(b.tile_offset)
		if t < 0 or (t + 1) * 64 > g.size():
			continue
		var pp := ((v >> 12) - int(b.palette_base)) * 256
		var hf := (v & 0x400) != 0
		var vf := (v & 0x800) != 0
		var tx := (k % w) * 8
		var ty := (k / w) * 8
		for y in 8:
			for x in 8:
				var c := g[t * 64 + y * 8 + x]
				if c == 0 or pp + c >= pal.size() or pp < 0:
					continue
				var col := pal[pp + c]
				var o := (ty + (7 - y if vf else y)) * stride + (tx + (7 - x if hf else x)) * 4
				px[o] = col.r8
				px[o + 1] = col.g8
				px[o + 2] = col.b8
				px[o + 3] = 255
	return Image.create_from_data(w * 8, h * 8, false, Image.FORMAT_RGBA8, px)
