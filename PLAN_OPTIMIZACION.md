# Plan para avanzar rápido gastando poco

## Ya hecho (2026-12-07)
- Plantillas por datos `generic_enemy` / `generic_platform`: un sprite sencillo = una entrada JSON.
- Herramientas de salida corta: mundo.py, rom.py, probar.sh (+ MAPA de texto), niveles.sh,
  validar_registro.py, indice.py. Nombres de los 326 sprites en data/spritedb_cache.json.
- Limpieza: prototipo viejo a `legado/` (8 escenas, 23 scripts, autoload GameState sin uso,
  7 documentos desfasados); trazas de melonDS comprimidas (171 → 19 MB) y fuera de la importación
  de Godot (202 PNG que se reimportaban); 31 pruebas viejas en port_tests/archivo.
- Plugin del editor `addons/vd_herramientas`: panel "VD" para probar cualquier zona en un punto y ver
  el estado del registro.

## Orden de trabajo por mundo (un solo hilo, sin agentes)
1. `python3 tools/mundo.py N` → lista ordenada por niveles que desbloquea.
2. Por cada sprite: si encaja en una plantilla, entrada JSON + `tools/probar.sh` (texto/mapa).
   Si no, clase propia pequeña heredando de PortEnemy / PortLift.
3. Al final del mundo: `tools/niveles.sh N` + `tools/regresion.sh` + un commit.
4. Capturas o vídeo solo si algo falla o si el usuario lo pide.

## Siguiente mejora de plantillas (cuando aparezcan en mundos 2-8)
- `generic_spawner` (Cheep Cheep aleatorio, Bullet Bill, Lakitu, Crowber): genera otro kind cada N f.
- `generic_hazard` (pinchos, quemadores, columnas): daña al tocar, con ciclo encendido/apagado.
- `generic_shooter` (plantas de fuego, hermanos martillo): proyectil del ROM cada N f hacia Mario.
Con esas tres más las dos actuales se cubre la mayoría de los ~200 tipos que faltan;
jefes y eventos siguen con clase propia.

## Pendiente fuera de esto
- PC: tanda del importador (pingüino, sonidos) — ver TANDA_PC.md.
- GitHub: subir el historial cuando se vincule.
- Comparación exacta con el original: necesita melonDS compilado en la PC.
