class_name PortDeathWipe
extends ColorRect
## Cortina al morir con la silueta original de Bowser: textura A3I5 de 64×128 del modelo
## `enemy/window_LZ.bin` (comprimido LZ, NSBMD; textura en el byte 13212), que el juego pinta
## espejada (128×128) en un cuadrado centrado en la pantalla. Medido en el original: el cuadrado
## mide 288 px al empezar y encoge 12 px por fotograma durante 24 fotogramas; fuera de él, negro.

const FILE := "/enemy/window_LZ.bin"
const TEX_OFFSET := 13212
const START_SIZE := 288.0   # en píxeles de la pantalla de la DS
## Fin de nivel: silueta de la cabeza de Mario (A3I5 128×128 en el byte 21404 del mismo archivo; comprobado igual a la VRAM).
## Medido: el cuadrado empieza en 384 px y encoge 12 px por fotograma (32 fotogramas).
const MARIO_OFFSET := 21404
const MARIO_START := 384.0

var mario_head := false

var progress := 0.0
var center := Vector2.ZERO

const SHADER := """
shader_type canvas_item;
uniform sampler2D mask : filter_nearest;
uniform vec2 box_pos = vec2(0.0);
uniform float box_size = 288.0;
uniform vec2 size = vec2(384.0, 216.0);
void fragment() {
	vec2 p = UV * size;
	vec2 q = (p - box_pos) / max(box_size, 0.0001);
	if (q.x < 0.0 || q.y < 0.0 || q.x >= 1.0 || q.y >= 1.0) {
		COLOR = vec4(0.0, 0.0, 0.0, 1.0);
	} else {
		COLOR = vec4(0.0, 0.0, 0.0, texture(mask, q).a);
	}
}
"""


static func _mask(head: bool) -> ImageTexture:
	var d := NdsRom.lz77(RomStore.get_file(FILE))
	var img := Image.create_empty(128, 128, false, Image.FORMAT_RGBA8)
	if head:
		if d.size() < MARIO_OFFSET + 16384:
			return null
		for y in 128:
			for x in 128:
				img.set_pixel(x, y, Color(0, 0, 0, float(d[MARIO_OFFSET + y * 128 + x] >> 5) / 7.0))
		return ImageTexture.create_from_image(img)
	if d.size() < TEX_OFFSET + 8192:
		return null
	for y in 128:
		for x in 64:
			var a := float(d[TEX_OFFSET + y * 64 + x] >> 5) / 7.0
			img.set_pixel(x, y, Color(0, 0, 0, a))
			img.set_pixel(127 - x, y, Color(0, 0, 0, a))  # el juego la espeja en horizontal
	return ImageTexture.create_from_image(img)


func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	size = PortCamera.GAME_SIZE
	var sh := Shader.new()
	sh.code = SHADER
	material = ShaderMaterial.new()
	material.shader = sh
	var m := _mask(mario_head)
	if m:
		material.set_shader_parameter("mask", m)


func _process(_d: float) -> void:
	var vs := PortCamera.GAME_SIZE
	size = vs
	var L := (MARIO_START if mario_head else START_SIZE) * (1.0 - clampf(progress, 0.0, 1.0))
	material.set_shader_parameter("size", vs)
	material.set_shader_parameter("box_size", L)
	material.set_shader_parameter("box_pos", center - Vector2(L, L) / 2.0)
