class_name PortPipePiranha
extends PortEnemy
## Planta Piraña de tubería hacia arriba (sprite 23). Modelo `enemy/pakkun.nsbmd` con su animación
## `attack` (pakkun.nsbca). Se centra en la tubería sobre la que está colocada el sprite y se dibuja
## detrás de ella.
## Ciclo MEDIDO en melonDS (A02_1, hacia arriba): escondida 60 f → sube 32 px a 1 px/f → fuera 60 f →
## baja 32 px a 1 px/f. No sale si Mario está a menos de 24 px del centro de la tubería
## (horizontal), como en los Mario clásicos. No se puede pisar; la derriban la bola de fuego, el
## martillo, la estrella, Mega Mario, el caparazón y el coletazo (+200).
## Byte 2 (bolas de fuego que escupe): sin uso en NSMB DS; se ignora.

const RISE := 1.0
const HIDE_WAIT := 60
const OUT_WAIT := 60
const NEAR_X := 24.0
var pipe_top := 0.0
## Hacia dónde sale (sprites 23 arriba, 24 abajo, 25 derecha, 26 izquierda). La boca de la tubería
## está en `base`; la cabeza llega a base + out_dir * _out.
var out_dir := Vector2.UP
var base := Vector2.ZERO
var height_px := 32.0
var _phase := 0  # 0 escondida, 1 subiendo, 2 fuera, 3 bajando
var _pt := 0
var _out := 0.0
var _model_h := 40.0


func _setup() -> void:
	stompable = false
	z_index = -1  # detrás de la tubería
	pipe_top = position.y
	base = position
	view = add_model("/enemy/pakkun.nsbmd", "/enemy/pakkun.nsbca", "attack")
	if view:
		view.yaw = 0.0  # mira de frente, como en el original
		view.rotation = Vector2.UP.angle_to(out_dir)
		_model_h = view.target_px
		height_px = 32.0  # MEDIDO (melonDS, A02_1): sube y baja 32 px a 1 px/f
	_apply()


func _vulnerable() -> bool:
	return _out > 8.0


func current_hit_box() -> Rect2:
	# Solo la parte que asoma de la tubería (cabeza ±8 px).
	if _out <= 2.0:
		return Rect2()
	if out_dir == Vector2.UP:
		return Rect2(-8, -_out, 16, _out)
	var a := base - position
	var b := a + out_dir * _out
	var side := Vector2(out_dir.y, out_dir.x).abs() * 8.0
	return Rect2(a.min(b) - side, (b - a).abs() + side * 2.0)


func _apply() -> void:
	# Origen = borde superior de lo que asoma: así los proyectiles (caja de 16 px bajo el origen)
	# le dan en la cabeza.
	if out_dir == Vector2.UP:
		position.y = pipe_top - _out + 16.0 if _out > 16.0 else pipe_top
		if view:
			view.position.y = pipe_top + _model_h - _out - position.y
	else:
		position = base + out_dir * maxf(_out - 16.0, 0.0)
		if view:
			view.position = base + out_dir * (_out - _model_h) - position
	if view:
		view.visible = _out > 0.0


func _step() -> void:
	_pt += 1
	var m := mario()
	match _phase:
		0:
			if _pt >= HIDE_WAIT and m and (out_dir.y == 0.0 or absf(m.global_position.x - global_position.x) > NEAR_X):
				_phase = 1
				_pt = 0
		1:
			_out = minf(_out + RISE, height_px)
			if _out >= height_px:
				_phase = 2
				_pt = 0
				PortSound.se("SE_EMY_PAKKUN_MOUTH")
		2:
			if _pt >= OUT_WAIT:
				_phase = 3
				_pt = 0
		3:
			_out = maxf(_out - RISE, 0.0)
			if _out <= 0.0:
				_phase = 0
				_pt = 0
	_apply()


func _on_defeat() -> void:
	PortSound.se("SE_EMY_PAKKUN_DOWN")
	z_index = 1


func _hurt_mario(m: PortMario) -> void:
	if _out > 2.0:
		m.damage()


## Punto comparable con el original (tools/emu/comparar.py): la base de la planta, que va de 32 px
## dentro de la tubería hasta la boca.
func trace_pos() -> Vector2:
	return base + out_dir * (_out - 32.0) if out_dir != Vector2.UP else Vector2(global_position.x, pipe_top + 32.0 - _out)


func debug_state() -> String:
	return "Piranha(ph%d out%.0f)" % [_phase, _out]
