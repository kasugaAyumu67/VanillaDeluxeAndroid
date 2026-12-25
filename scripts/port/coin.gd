class_name PortCoin
extends Area2D
## Moneda colocada en el nivel (gráfico del ROM del jugador).

signal collected

var _sprite := Sprite2D.new()
var _frames := []
var _durations := []

func setup(tex: Texture2D, frames: Array = [], durations: Array = []) -> void:
	_sprite.texture = tex
	_sprite.centered = false
	_frames = frames
	_durations = durations
	add_child(_sprite)


func _process(_delta: float) -> void:
	if not _frames.is_empty():
		_sprite.texture = _frames[PortTileAnim.frame_for(_durations, Engine.get_physics_frames())]


func _ready() -> void:
	collision_layer = 0
	collision_mask = 2
	var cs := CollisionShape2D.new()
	var r := RectangleShape2D.new()
	r.size = Vector2(12, 14)
	cs.shape = r
	cs.position = Vector2(8, 8)
	add_child(cs)
	add_to_group("coins")


## Medido: el original recoge la moneda en el mismo fotograma en que Mario la toca (se
## comprueba desde Mario, sin el retraso de las señales de Area2D). Moneda: 12×12 centrada en la casilla.
func touch_test(m: PortMario) -> void:
	if is_queued_for_deletion():
		return
	# Como el original, que mira las casillas bajo los sensores de Mario (pies, cabeza y lados).
	var p := m.global_position
	var h: float = m.height()
	var tile := Rect2(global_position, Vector2(16, 16))
	# Medido con las monedas de la partida: sensores a 11 px sobre los pies (±7) y a 8 px (±8),
	# más el pie y el centro de la cabeza.
	var pts := [p, p + Vector2(0, 0.5 - h), p + Vector2(-7, -11), p + Vector2(7, -11), p + Vector2(-8, -8), p + Vector2(8, -8)]
	if h > 16.0:
		# Mario grande (medido en la partida 2): cabeza a 27 px de los pies y sensores laterales a 18 px.
		pts = [p, p + Vector2(0, -27), p + Vector2(-7, -18), p + Vector2(7, -18), p + Vector2(-8, -8), p + Vector2(8, -8)]
	if m.is_mega() or m.state == PortMario.State.MEGA_GROW:
		if Rect2(p.x - 20.0, p.y - PortMario.MEGA_H, 40.0, PortMario.MEGA_H).intersects(tile):
			collected.emit()
			queue_free()
			return
	for q in pts:
		if tile.has_point(q):
			collected.emit()
			queue_free()
			return
