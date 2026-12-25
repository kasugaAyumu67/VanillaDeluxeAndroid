class_name PortScorePopup
extends Sprite2D
## Puntos que salen al pisar enemigos, con los gráficos del juego (`obj/I_score_l_ncg.bin`,
## 16×16, paleta de objetos 0). Movimiento medido en el original: 40 fotogramas, sube ~25 px
## cada vez más deprisa.

const NCG := "/obj/I_score_l_ncg.bin"
const NCL := "/uiStudio/UI_O_1P_game_in_o_ud_ncl.bin"
const VALUES := [100, 200, 400, 800, 1000, 2000, 4000, 8000]
const RISE := [[0, 0.0], [4, 1.0], [7, 2.0], [11, 4.0], [15, 7.0], [19, 10.0], [24, 14.0], [30, 18.0], [36, 23.0], [40, 25.0]]
static var _cache := {}
var _t := 0
var _y0 := 0.0
## Puntos del mástil (medido en la OAM del original): se quedan 20 fotogramas junto a Mario, suben
## 1,5 px por fotograma hasta lo alto del mástil y se quedan allí hasta que acaba el nivel.
var goal_top := NAN


## points = -1: cartel "1UP" (glifos 8 y 9 de I_score_l, uno al lado del otro).
static func glyph(points: int) -> Texture2D:
	if points == -1:
		if not _cache.has(-1):
			var g1 := NdsRom.lz77(RomStore.get_file(NCG))
			var p1 := NdsRom.lz77(RomStore.get_file(NCL))
			if g1.is_empty() or p1.is_empty():
				return null
			var img := Image.create_empty(32, 16, false, Image.FORMAT_RGBA8)
			for j in 2:
				var t: Texture2D = PortHud.obj4(g1, p1, (8 + j) * 128, 16, 16, 0)
				img.blit_rect(t.get_image(), Rect2i(0, 0, 16, 16), Vector2i(16 * j, 0))
			_cache[-1] = ImageTexture.create_from_image(img)
		return _cache[-1]
	var k := VALUES.find(points)
	if k < 0:
		return null
	if not _cache.has(k):
		var g := NdsRom.lz77(RomStore.get_file(NCG))
		var p := NdsRom.lz77(RomStore.get_file(NCL))
		if g.is_empty() or p.is_empty():
			return null
		_cache[k] = PortHud.obj4(g, p, k * 128, 16, 16, 0)
	return _cache[k]


func _ready() -> void:
	centered = false
	z_index = 5
	_y0 = position.y


func _physics_process(_d: float) -> void:
	_t += 1
	if not is_nan(goal_top):
		if _t == 1:
			position.x -= 6.0   # el primer fotograma sale 6 px más a la derecha
		if _t > 19:
			position.y = maxf(_y0 - ceilf(1.5 * float(_t - 19)), goal_top)
		return
	if _t >= 40:
		queue_free()
		return
	for i in RISE.size() - 1:
		var a: Array = RISE[i]
		var b: Array = RISE[i + 1]
		if _t >= a[0] and _t <= b[0]:
			position.y = round(_y0 - lerpf(a[1], b[1], float(_t - a[0]) / float(b[0] - a[0])))
			break
