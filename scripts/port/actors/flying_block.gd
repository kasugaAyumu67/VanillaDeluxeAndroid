class_name PortFlyingBlock
extends PortBlock
## Sprite 117 «Map Flying ? Block» (en el nivel, bloque ? con alas): modelo del ROM
## `enemy/pata_block.nsbmd` con su animación `pata_block.nsbca`. Vuela según N8 (0 ida y vuelta,
## 1 avanza 4 / vuelve 8, 2 quieto), N9 sentido inicial; al golpearlo suelta un champiñón (flor si
## Mario es grande) y queda como bloque usado. Velocidad y recorrido aproximados (no medidos).

const SPEED := 0.5
const RANGE := 8 * 16.0

var data := PackedByteArray()
var _view: PortNitroSprite
var _start := Vector2.ZERO
var _x := 0.0
var _dir := 1.0
var _pattern := 0
var _t := 0.0
var _leg := 0


func _ready() -> void:
	contents = "mushroom"
	super._ready()
	_start = position
	if data.size() == 6:
		_pattern = PortPlatUtil.nyb(data, 8)
		_dir = 1.0 if PortPlatUtil.nyb(data, 9) == 1 else -1.0
	_sprite.visible = false
	var m := RomStore.get_model("/enemy/pata_block.nsbmd")
	if m:
		_view = PortNitroSprite.new()
		_view.setup(m, RomStore.get_anim("/enemy/pata_block.nsbca"))
		_view.yaw = 0.0
		_view.position = Vector2(8, 15)
		add_child(_view)
		if _view.anim and not _view.anim.anims.is_empty():
			_view.play(_view.anim.anims.keys()[0])
	else:
		_sprite.visible = true


func _physics_process(_delta: float) -> void:
	if used:
		return
	_t += 1.0
	match _pattern:
		0:
			_x += SPEED * _dir
			if absf(_x) >= RANGE:
				_dir = -_dir
		1:
			# Avanza 4 casillas, retrocede 8, y así sucesivamente.
			_x += SPEED * _dir
			var lim := 4 * 16.0 if _leg % 2 == 0 else -4 * 16.0
			if (_dir > 0.0 and _x >= lim) or (_dir < 0.0 and _x <= lim):
				_dir = -_dir
				_leg += 1
	position = _start + Vector2(_x, sin(_t * TAU / 96.0) * 6.0).round()


func _give(player) -> void:
	if _view:
		_view.visible = false
	# el del mapa ya se usó: al volver al mapa desaparece (Save::disableCurrentWorldmapActor)
	var W = load("res://scripts/port/world_1_1.gd")
	W.map_flying_block_used = true
	super._give(player)
