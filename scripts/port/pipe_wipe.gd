class_name PortPipeWipe
extends ColorRect
## Cortina negra de las transiciones de tubería del original: un borde ondulado que baja
## por la pantalla en 31 fotogramas. Al salir, la pantalla negra se cubre de arriba abajo;
## al entrar en la nueva zona, la imagen se descubre también de arriba abajo.

const FRAMES := 31
var closing := true
var progress := 0.0  # 0..1 (posición del borde)

const SHADER := """
shader_type canvas_item;
uniform float progress = 0.0;
uniform bool closing = true;
uniform vec2 size = vec2(384.0, 216.0);
void fragment() {
	vec2 p = UV * size;
	float edge = progress * (size.y + 24.0) - 12.0 + 6.0 * sin(p.x * 6.2831 / 32.0);
	bool black = closing ? (p.y < edge) : (p.y > edge);
	COLOR = black ? vec4(0.0, 0.0, 0.0, 1.0) : vec4(0.0);
}
"""


func _ready() -> void:
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	position = Vector2.ZERO
	size = PortCamera.GAME_SIZE
	color = Color.WHITE
	var sh := Shader.new()
	sh.code = SHADER
	material = ShaderMaterial.new()
	material.shader = sh
	_apply()


func _apply() -> void:
	if material:
		material.set_shader_parameter("progress", progress)
		material.set_shader_parameter("closing", closing)
		material.set_shader_parameter("size", PortCamera.GAME_SIZE)


## Recorre la cortina fotograma a fotograma (a 60 Hz).
func run(close: bool) -> void:
	closing = close
	for f in FRAMES + 1:
		progress = float(f) / FRAMES
		_apply()
		await get_tree().physics_frame
