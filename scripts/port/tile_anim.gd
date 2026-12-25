class_name PortTileAnim
extends RefCounted
## Reloj global de animaciones de tiles (como en el DS, todo el nivel va sincronizado).

static func frame_for(durations: Array, tick: int) -> int:
	var total := 0
	for d in durations:
		total += int(d)
	if total <= 0:
		return 0
	var t := tick % total
	for i in durations.size():
		t -= int(durations[i])
		if t < 0:
			return i
	return 0
