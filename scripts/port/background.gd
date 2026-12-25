class_name PortBackground
extends Node2D
## Fondo de la DS medido en melonDS (scroll por línea del motor A):
## - Fijo en vertical respecto a la pantalla: la fila 288 del mapa (512×512) es la línea 0 de la DS.
## - En horizontal: x = floor(cámara·kx + c) (+ deriva por franjas de filas, para las nubes del 1-1,
##   que el juego mueve con HDMA a 3/8, 1/4, 1/8 y 0 px por fotograma).
## - `first_once`: el juego solo enseña la primera media pantalla (el castillo del 1-1) al principio;
##   después repite la segunda mitad (medido: más allá de x = 512 el fondo es la mitad derecha).
## La pantalla del port es más ancha: se dibuja igual que en la DS y se extiende a los lados.

const BG_ROW0 := 288.0
const DS_TOP_IN_VIEW := 24.0   # la pantalla de la DS ocupa las 192 líneas de abajo de las 216
const CHUNK := 256
const PIECES := 4

var camera: PortCamera
var image: Image
var kx := 0.2
var c := 0.0
var bands: Array = []    # [[fila_inicial, deriva px/fotograma], ...]
var first_once := false
var frame := 0           # fotogramas desde que empezó el nivel (para la deriva)
var _strips: Array = []  # [[Sprite2D x PIECES], deriva, y0, y1]


func _ready() -> void:
	var tex := ImageTexture.create_from_image(image)
	var h := image.get_height()
	var bl: Array = bands if not bands.is_empty() else [[0, 0.0]]
	for i in bl.size():
		var y0: int = 0 if i == 0 else int(bl[i][0])
		var y1: int = h if i == bl.size() - 1 else int(bl[i + 1][0])
		var pieces := []
		for k in PIECES:
			var s := Sprite2D.new()
			s.texture = tex
			s.centered = false
			s.region_enabled = true
			add_child(s)
			pieces.append(s)
		_strips.append([pieces, float(bl[i][1]), y0, y1])


func _physics_process(_d: float) -> void:
	frame += 1


func _chunk_src(j: int) -> int:
	var n := image.get_width() / CHUNK
	if first_once and j >= n:
		return (n - 1) * CHUNK
	return posmod(j, n) * CHUNK


func _process(_d: float) -> void:
	if camera == null:
		return
	var ds := camera.ds_left()
	var view := camera.base_center - get_viewport_rect().size / 2.0
	position = Vector2(0, view.y + DS_TOP_IN_VIEW - BG_ROW0)
	for st in _strips:
		var sx := int(floorf(ds * kx + c) + floorf(float(st[1]) * frame))
		# Píxel p del fondo (sin envolver) en la x de pantalla de la DS: x = p - sx.
		var p0 := sx - 64          # la vista del port empieza 64 px a la izquierda de la DS
		var j0 := int(floor(float(p0) / CHUNK))
		for k in PIECES:
			var j := j0 + k
			var s: Sprite2D = st[0][k]
			s.region_rect = Rect2(_chunk_src(j), st[2], CHUNK, st[3] - st[2])
			s.position = Vector2(ds - sx + j * CHUNK, st[2])
