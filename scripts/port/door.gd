class_name PortDoor
extends Node2D
## Puerta que se abre y se cierra cuando Mario entra (modelos /enemy/W_tobira*.nsbmd con sus
## animaciones: A = abrir, B = cerrar, 30 f cada una). Cerrada no se dibuja: la puerta de las
## baldosas queda debajo y el modelo la tapa mientras se mueve.
## MEDIDO (melonDS, puerta del castillo A08_1 de tipo 2 y la de la casa Toad I02_1), contando
## desde que se pulsa arriba: la puerta se abre (f0-15); Mario anda al centro desde f15
## (ver PortMario.start_door), se oscurece y desaparece (f15-45); la puerta se cierra (acaba
## hacia f81) y en f84 empieza la cortinilla (negro hacia f111).
## Modelos: W_tobira (puerta de la casa), W_tobira_k (puerta roja doble del castillo).
## La dorada (casa I02) también: SE_OBJ_DOOR_OPEN al pulsar y SE_OBJ_DOOR_CLOSE 76 f después.
## APROXIMADO: el oscurecido de Mario.
signal wipe_now

const T_CLOSE := 51
const T_WIPE := 84
## MEDIDO (sehook, puerta del jefe del castillo): SE_OBJ_BDOOR_OPEN al pulsar arriba y
## SE_OBJ_BDOOR_CLOSE 76 f después.
const T_CLOSE_SND := 76
const SOUNDS := {"W_tobira": "DOOR", "W_tobira_k": "BDOOR", "W_tobira_b": "BDOOR", "W_tobira_o": "DOOR"}

var model := "W_tobira"
var mario: Node2D
var _t := -1
var _view: PortNitroSprite
var _anim: NitroAnim


func _ready() -> void:
	z_index = 0   # encima del terreno (se añade después); Mario va delante (z 1)
	var m := RomStore.get_model("/enemy/%s.nsbmd" % model)
	_anim = RomStore.get_anim("/enemy/%s.nsbca" % model)
	if m == null:
		return
	_view = PortNitroSprite.new()
	_view.V = 160
	_view.setup(m, _anim)
	_view.yaw = 0.0
	_view.visible = false
	add_child(_view)


func _anim_name(k: String) -> String:
	if _anim == null:
		return ""
	for n in _anim.anims.keys():
		if String(n).ends_with(k):
			return n
	return ""


## Mario ya está en la puerta: empieza la secuencia.
func open_for(m: Node2D) -> void:
	mario = m
	_t = 0
	if _view:
		_view.visible = true
		_view.play(_anim_name("A"), false)
	PortSound.se("SE_OBJ_%s_OPEN" % SOUNDS.get(model, "DOOR"))


func _physics_process(_d: float) -> void:
	if _t < 0:
		return
	_t += 1
	if mario and is_instance_valid(mario):
		var k := clampf((_t - 15.0) / 30.0, 0.0, 1.0)
		mario.modulate = Color(1.0 - k, 1.0 - k, 1.0 - k, 1.0)
		if _t == 45:
			mario.visible = false
	if _t == T_CLOSE:
		if _view:
			_view.anim_name = ""
			_view.play(_anim_name("B"), false)
	if _t == T_CLOSE_SND:
		PortSound.se("SE_OBJ_%s_CLOSE" % SOUNDS.get(model, "DOOR"))
	if _t == T_WIPE:
		wipe_now.emit()
