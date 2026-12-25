class_name PortActors
extends RefCounted
## Registro universal de actores por número de sprite original (data/actor_registry.json).
## Cada entrada dice su `kind` (familia de comportamiento) y sus parámetros; el cargador de niveles
## llama a spawn() para todos los sprites de la zona. Lo que no está registrado no se crea (y el modo
## desarrollador lo marca), nunca se sustituye por otro actor.

static var _reg := {}


static func registry() -> Dictionary:
	if _reg.is_empty():
		var txt := FileAccess.get_file_as_string("res://data/actor_registry.json")
		var d = JSON.parse_string(txt) if txt != "" else {}
		_reg = d if d is Dictionary else {}
		# Pruebas rápidas sin tocar el registro: PORT_REG_EXTRA=archivo.json con entradas que se
		# añaden o sustituyen (mismo formato). Así se prueba una configuración en una sola ejecución.
		var extra := OS.get_environment("PORT_REG_EXTRA")
		if extra != "":
			var x = JSON.parse_string(FileAccess.get_file_as_string(extra))
			if x is Dictionary:
				_reg.merge(x, true)
	return _reg


static func entry(type: int) -> Dictionary:
	var e = registry().get(str(type))
	return e if e is Dictionary else {}


static func is_implemented(type: int) -> bool:
	return entry(type).get("status", "") in ["jugable", "verificado"]


## Crea el actor del sprite `s` ({type, cell, data}) dentro de `world`. Devuelve true si lo conoce.
static func spawn(world: Node, s: Dictionary) -> bool:
	var e := entry(s.type)
	if e.is_empty() or not is_implemented(s.type):
		return false
	var p: Dictionary = e.get("params", {})
	var pos := Vector2(s.cell) * 16.0 + Vector2(8, 16)
	match String(e.get("kind", "")):
		"walker":
			var w := PortWalker.new()
			w.species = p.get("species", "goomba")
			var lb = p.get("ledge_byte", -1)
			w.stays_on_ledges = lb >= 0 and s.data[int(lb)] == int(p.get("ledge_value", 1))
			w.position = pos
			world.add_child(w)
		"paratroopa":
			var k := PortParatroopa.new()
			k.setup(s.data)
			k.position = pos
			world.add_child(k)
		"red_ring", "red_coin":
			_red(world, s, pos, e.kind == "red_ring")
		"jump_spring":
			var j := PortJumpSpring.new()
			j.position = pos
			world.add_child(j)
		"vine":
			var vn := PortVine.new()
			vn.length = float(p.get("length", 160))
			vn.position = pos
			world.add_child(vn)
		"star_coin":
			world.spawn_star_coin(s)
		"coin":
			# Byte 2 = 1 o 2: moneda en burbuja que se mueve (bajo el agua, A06_2).
			if s.data.size() > 3 and (s.data[2] & 15) in [1, 2]:
				var bc := PortBubbleCoin.new()
				bc.setup(s.data)
				bc.position = Vector2(s.cell) * 16.0 + Vector2(8, 16)
				world.add_child(bc)
			else:
				world.spawn_coin_at(Vector2i(s.cell))
		"midway":
			world.set_midway(s)
		"goal":
			world.set_goal(s)
		"lift", "mushroom_lift", "seesaw", "scale_lift", "tightrope", "trampoline", "p_switch", \
				"p_switch_brick", "roulette_block", "flying_block", "pipe_cannon", "warp_cannon":
			return _platform(world, s, String(e.kind), p, pos)
		"pipe_piranha", "cheep_cheep", "dry_bones", "podoboo", "sushi", "sushi_spawner", \
				"pipe_generator", "bowser_jr", "bowser", "castle_boss_controller", "bridge_switch":
			_enemy(world, s, String(e.kind), p, pos)
		"generic_enemy", "pokey":
			var ge: PortGenericEnemy = PortPokey.new() if e.kind == "pokey" else PortGenericEnemy.new()
			ge.configure(p, PackedByteArray(s.data))
			ge.position = pos
			world.add_child(ge)
		"script":
			# Actor con su propia clase: params.script = ruta del .gd; recibe setup(datos, params).
			var sc = load(String(p.get("script", "")))
			if sc == null:
				return false
			var node = sc.new()
			node.position = pos
			if node.has_method("setup"):
				node.setup(PackedByteArray(s.data), p)
			world.add_child(node)
		"generic_platform":
			var gp := PortLift.new()
			gp.mode = "generic"
			gp.params = p
			gp.data = PackedByteArray(s.data)
			gp.position = Vector2(s.cell) * 16.0
			world.add_child(gp)
		"controller":
			pass  # sin efecto visible comprobado; se registra para no marcarlo como pendiente
		# --- Cámara, controladores, agua y lava, decorado (fork CÁMARA) ---
		"cam_zone", "autoscroll":
			PortCamZones.of(world).marks.append(s)
		"warp_zone":
			var wz := PortWarpZone.new()
			wz.setup(s)
			world.add_child(wz)
		"checkpoint_v":
			var cv := PortCheckpointV.new()
			cv.y = s.cell.y * 16.0 + 32.0  # en A07_1 el sprite está 2 casillas sobre el suelo
			world.add_child(cv)
		"hidden_respawn":
			_hidden_respawn(world, s)
		"water", "lava":
			var lq := PortLiquid.new()
			lq.setup(world, s, e.kind == "lava")
			world.add_child(lq)
		"fg_effect":
			var fx := PortFgEffect.new()
			fx.setup(world, s)
			world.add_child(fx)
		"bubble_current":
			var bc := PortBubbleCurrent.new()
			bc.setup(world, s, s.type == 48)
			world.add_child(bc)
		"bounce_bubble":
			var bb := PortBounceBubble.new()
			bb.setup(s)
			world.add_child(bb)
		"model_decor":
			_model_decor(world, s, p, pos)
		"toad_house":   # sprite 301: Toad y el juego de la casa (byte 2: 0 verde, 2 naranja, 3 roja, 4 azul)
			var th := PortToadHouse.new()
			th.type = int(s.data[2]) & 15
			th.world = world
			th.position = Vector2(s.cell) * 16.0 + Vector2(8, 16)
			world.add_child(th)
		"house_block":   # sprite 302: bloque de la casa (byte 2: índice)
			var hb := PortToadHouse.HouseBlock.new()
			hb.index = int(s.data[2]) & 15
			hb.setup(PortBlock.Kind.QUESTION, "", PortPlatUtil.block_textures(world))
			hb.position = Vector2(s.cell) * 16.0
			world.add_child(hb)
		# --- fin fork CÁMARA ---
		_:
			return false
	return true


## Anillo rojo y monedas rojas: se emparejan por el byte 0 (grupo), en cualquier orden.
static func _red(world: Node, s: Dictionary, pos: Vector2, is_ring: bool) -> void:
	var groups: Dictionary = world.get_meta("red_groups", {})
	var g: int = s.data[0]
	var e: Dictionary = groups.get(g, {"ring": null, "coins": []})
	if is_ring:
		var r := PortRedRing.new()
		r.group = g
		r.position = pos
		r.coins = e.coins
		world.add_child(r)
		e.ring = r
	else:
		var c := PortRedRing.RedCoin.new()
		c.position = Vector2(s.cell) * 16.0
		world.add_child(c)
		e.coins.append(c)
	groups[g] = e
	world.set_meta("red_groups", groups)


# --- Fork CÁMARA: utilidades ---

## Nybble `i` (0-11) de los datos del sprite tal y como los numera la Sprite DB de NSMBHD (y
## NSMB Editor): los 6 bytes del archivo se leen en el orden 1, 0, 5, 4, 3, 2 (comprobado con la
## salida especial 155: zona, entrada y largo cuadran con las entradas de A01_1/A01_2/A05_1).
## Debajo del fondo del nivel (para borrar lo que cae): el alto real de la zona + 64 px, no un
## número fijo (las zonas altas, como la de 1-5, pasan de 700 px).
static func below_level(n: Node2D) -> bool:
	var w = n.get_parent()
	var h := 700.0
	if w and w.get("data") is Dictionary and w.data.has("size_tiles"):
		h = maxf(h, float(w.data.size_tiles.y) * 16.0 + 64.0)
	return n.global_position.y > h


static func nybble(data: PackedByteArray, i: int) -> int:
	const ORDER := [1, 0, 5, 4, 3, 2]
	var b: int = data[ORDER[i >> 1]]
	return (b >> 4) & 15 if i & 1 == 0 else b & 15


## Bloque oculto reaparecible (sprite 45): invisible hasta golpearlo desde abajo; entonces queda como
## bloque usado. Aproximado: sin contenido (solo el golpe), y sin la reaparición ni la condición de
## casilla sólida cercana de los nybbles 7-10.
static func _hidden_respawn(world: Node, s: Dictionary) -> void:
	var data: Dictionary = world.get("data")
	if data == null or not data.has("textures"):
		return
	var b := PortBlock.new()
	b.setup(PortBlock.Kind.HIDDEN, "none", {"used": ImageTexture.create_from_image(data.textures.used)})
	b.position = Vector2(s.cell) * 16.0
	world.add_child(b)


## Decorado con modelo 3D del ROM (alga 96 `obj_wakame`, cartel con flecha 93 `yajirusi_l/r`).
static func _model_decor(world: Node, s: Dictionary, p: Dictionary, pos: Vector2) -> void:
	var path: String = p.get("model", "")
	if p.get("mirror_nybble", -1) >= 0 and nybble(s.data, int(p.mirror_nybble)) & 1:
		path = p.get("model_mirror", path)
	var m := RomStore.get_model(path) if RomStore.is_ready() else null
	if m == null:
		return
	var v := PortNitroSprite.new()
	var anim_path: String = p.get("anim", "")
	v.setup(m, RomStore.get_anim(anim_path) if anim_path != "" else null)
	v.yaw = float(p.get("yaw", 0.0))
	if p.has("play"):
		v.play(p.play)
	v.position = pos
	v.z_index = int(p.get("z", -1))
	world.add_child(v)


## Plataformas y objetos (sprites 33, 66, 68, 75, 76, 88, 117, 128, 142, 162, 174, 189, 228, 244, 298).
static func _platform(world: Node, s: Dictionary, kind: String, p: Dictionary, pos: Vector2) -> bool:
	var top_left := Vector2(s.cell) * 16.0
	var data: PackedByteArray = PackedByteArray(s.data)
	var n: Node2D = null
	match kind:
		"lift":
			var l := PortLift.new()
			l.mode = p.get("mode", "updown")
			l.data = data
			l.position = top_left
			n = l
		"mushroom_lift":
			var mu := PortMushroomLift.new()
			mu.mode = p.get("mode", "tilt")
			mu.data = data
			mu.position = top_left + Vector2(8, 0)
			n = mu
		"seesaw":
			n = PortSeesaw.new()
			# MEDIDO (melonDS, A02_1): el eje está 128 px a la derecha de la casilla del sprite.
			n.position = top_left + Vector2(128, 8)
		"scale_lift":
			var sl := PortScaleLift.new()
			sl.data = data
			sl.position = top_left
			n = sl
		"tightrope":
			var t := PortTightrope.new()
			t.data = data
			t.position = pos
			n = t
		"trampoline":
			n = PortTrampoline.new()
			n.position = pos
		"p_switch":
			var ps := PortPSwitch.new()
			ps.data = data
			ps.position = pos
			n = ps
		"p_switch_brick", "roulette_block", "flying_block":
			var tex := PortPlatUtil.block_textures(world)
			var b: PortBlock
			if kind == "p_switch_brick":
				b = PortPSwitchBrick.new()
				b.setup(PortBlock.Kind.BRICK, "pswitch", tex)
			elif kind == "roulette_block":
				var rb := PortRouletteBlock.new()
				rb.data = data
				b = rb
				b.setup(PortBlock.Kind.QUESTION, "mushroom", tex)
			else:
				# Solo sale cuando se entra al nivel desde un bloque volador del mapa (el port aún no
				# tiene mapa): meta "map_flying_block" del mundo o PORT_FLYING_BLOCK=1 para probarlo.
				var from_mid := PortPlatUtil.nyb(data, 10) == 1
				var cp = world.get_script().get("checkpoint") if world.get_script() else null
				var at_mid: bool = cp is Vector2 and cp != Vector2.ZERO
				var wanted: bool = world.get_meta("map_flying_block", false) or OS.get_environment("PORT_FLYING_BLOCK") == "1"
				if not wanted or from_mid != at_mid:
					return true
				var fb := PortFlyingBlock.new()
				fb.data = data
				b = fb
				b.setup(PortBlock.Kind.QUESTION, "mushroom", tex)
			b.position = top_left
			if world.has_method("_spawn_item"):
				b.spawn_item.connect(world._spawn_item)
			if world.has_method("_add_coin"):
				b.coin_collected.connect(world._add_coin)
			n = b
		"pipe_cannon":
			var pc := PortPipeCannon.new()
			pc.data = data
			pc.position = top_left + Vector2(16, 0)
			pc.active = false
			# Se coloca en la boca de la tubería del tileset más cercana.
			var best := INF
			for c in world.get_children():
				if c is PortPipe:
					var r: Rect2 = Rect2((c as PortPipe).rect.position * 16, (c as PortPipe).rect.size * 16)
					var mouth := Vector2(r.get_center().x, r.position.y)
					var d := mouth.distance_to(top_left + Vector2(16, 0))
					if d < best and d < 64.0:
						best = d
						pc.position = mouth
						pc.active = true
			n = pc
		"warp_cannon":
			var wc := PortWarpCannon.new()
			wc.data = data
			wc.position = pos
			n = wc
	if n == null:
		return false
	world.add_child(n)
	return true


## Enemigos y jefes del agente ENEMIGOS (scripts/port/actors/: enemy_base.gd y siguientes).
static func _enemy(world: Node, s: Dictionary, kind: String, p: Dictionary, pos: Vector2) -> void:
	var cell := Vector2i(s.cell)
	var n: Node2D = null
	match kind:
		"pipe_piranha":
			var pp := PortPipePiranha.new()
			# Centrada en la tubería cuya boca está en la fila del sprite.
			pp.position = Vector2(cell.x * 16.0 + 16.0, cell.y * 16.0)
			var pd := String(p.get("dir", "up"))
			if pd != "up":
				# Aproximado: boca en el borde de la casilla del sprite, centrada en la tubería de 2 casillas.
				pp.out_dir = {"down": Vector2.DOWN, "right": Vector2.RIGHT, "left": Vector2.LEFT}[pd]
				pp.position = {"down": Vector2(cell.x * 16.0 + 16.0, cell.y * 16.0 + 32.0),
					"right": Vector2(cell.x * 16.0 + 32.0, cell.y * 16.0 + 16.0),
					"left": Vector2(cell.x * 16.0, cell.y * 16.0 + 16.0)}[pd]
			for g in ([] if pd != "up" else world.data.get("pipe_groups", [])):
				var r: Rect2i = g.rect
				if r.position.y == cell.y and cell.x >= r.position.x - 1 and cell.x <= r.end.x:
					pp.position.x = (r.position.x + r.size.x * 0.5) * 16.0
					break
			n = pp
		"cheep_cheep":
			var c := PortCheepCheep.new()
			c.setup(s.data)
			n = c
		"dry_bones":
			var d := PortDryBones.new()
			d.big = bool(p.get("big", false))
			n = d
		"podoboo":
			n = PortPodoboo.new()
		"sushi":
			var su := PortSushi.new()
			su.setup(s.data)
			n = su
		"sushi_spawner":
			var ssp := PortSushi.Spawner.new()
			ssp.zone_id = s.data[3]
			n = ssp
		"pipe_generator":
			var g := PortPipeGenerator.new()
			g.setup(s.data, world.data.get("pipe_groups", []), cell)
			world.add_child(g)
			return
		"bowser_jr":
			var j := PortBowserJr.new()
			j.setup(s.data)
			n = j
		"bowser":
			n = PortBowser.new()
		"castle_boss_controller":
			n = PortBowser.Controller.new()
			n.set_meta("data", s.data)
		"bridge_switch":
			var b := PortBowser.BridgeSwitch.new()
			b.setup(s.data, cell)
			n = b
	if n == null:
		return
	if n.position == Vector2.ZERO:
		n.position = pos
	world.add_child(n)
