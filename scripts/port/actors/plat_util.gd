class_name PortPlatUtil
extends RefCounted
## Utilidades comunes de las plataformas y objetos de sprites (todo el gráfico sale del ROM).

static var _btx := {}


## Nybble `i` (0-11) de los datos del sprite con la numeración de NSMBe / nsmbhd.net/spritedb:
## el editor muestra los 6 bytes del archivo en el orden 1,0,5,4,3,2 (comprobado con la cuerda
## floja, el muro de piedra y las plataformas champiñón del mundo 1).
static func nyb(data, i: int) -> int:
	return PortActors.nybble(PackedByteArray(data), i)


static func signed4(v: int) -> int:
	return v - 16 if v >= 8 else v


## Texturas de un NSBTX (o de la sección TEX0 de un NSBMD) del ROM: nombre -> ImageTexture.
static func btx(path: String) -> Dictionary:
	if _btx.has(path):
		return _btx[path]
	var out := {}
	var raw := RomStore.get_file(path)
	var d := NdsRom.lz77(raw) if raw.size() > 0 and (raw[0] == 0x10 or raw.slice(0, 4).get_string_from_ascii() == "LZ77") else raw
	if d.size() > 0x18 and d.slice(0, 4).get_string_from_ascii() == "BMD0" and NdsRom.u16(d, 14) >= 2:
		var o := NdsRom.u32(d, 0x14)
		d = d.duplicate()
		d.encode_u32(0, 0x30585442)  # "BTX0"
		d.encode_u32(16, o)
	if d.size() > 0:
		var t: Dictionary = NitroModel.new().parse_btx(d)
		for n in t:
			out[n] = ImageTexture.create_from_image(t[n])
	_btx[path] = out
	return out


static func first_tex(path: String) -> Texture2D:
	var t := btx(path)
	return t.values()[0] if not t.is_empty() else null


static func sub(tex: Texture2D, r: Rect2) -> AtlasTexture:
	var a := AtlasTexture.new()
	a.atlas = tex
	a.region = r
	return a


static func mario_of(node: Node) -> PortMario:
	var w := node.get_parent()
	while w and not ("mario" in w):
		w = w.get_parent()
	var m = w.get("mario") if w else null
	return m if m != null and is_instance_valid(m) else null


## ¿Mario está de pie sobre este cuerpo (último move_and_slide)?
static func stands_on(m: PortMario, body: Object) -> bool:
	if m == null or not m.is_on_floor():
		return false
	for i in m.get_slide_collision_count():
		var c := m.get_slide_collision(i)
		if c.get_collider() == body and c.get_normal().y < -0.3:
			return true
	# Sin movimiento en este fotograma Godot no registra choque: mirar justo debajo de los pies.
	var q := PhysicsPointQueryParameters2D.new()
	q.position = m.global_position + Vector2(0, 1.5)
	q.collision_mask = 1
	for r in m.get_world_2d().direct_space_state.intersect_point(q, 4):
		if r.collider == body:
			return true
	return false


## Texturas de bloque del nivel (las del tileset que ya usan los bloques ? y ladrillos).
static func block_textures(world: Node) -> Dictionary:
	for b in world.get_tree().get_nodes_in_group("blocks"):
		if b is PortBlock and not (b as PortBlock).textures.is_empty():
			return (b as PortBlock).textures
	# Sin bloques en el nivel: la textura del bloque ? del ROM (`enemy/I_hatena_block`).
	var q := first_tex("/enemy/I_hatena_block.nsbmd")
	return {"qblock": q, "used": q, "brick": q, "coin": q}
