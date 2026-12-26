# Ruta wasm32 (probe)

El decomp y la capa PC (`pc/game`) compilan a wasm32 con `tools/wasm/build_decomp.sh`. Esta prueba no ejecuta nada:
solo compila y enlaza para ver qué falta.

## Estado

- Unidades compiladas: 937 de 937 (decomp/src menos las que `tools/wasm/replaced.txt` reemplaza, más pc/game menos
  Context.S). Las 11 de `replaced.txt` son las mismas que `tools/pc/build.py` sustituye en el build PC.
- Cambios en `pc/game` para wasm (bajo `#ifdef __wasm__`; el build x86 no cambia):
  - `Memory.cpp` y `System.cpp`: sin `rep movsb/stosb`, bucle de bytes.
  - `View.cpp`: sin x87; `sin`, `cos`, `atan2` vienen del host, `sqrt` es `__builtin_sqrt`.
- `shim.h` define `__builtin_return_address` como NULL (Net.cpp, VersusLakituDuel.cpp).
- Enlace: 101 símbolos sin definir. Son lo que el host debe aportar.

## Los 101 símbolos

| Grupo | Cantidad | Qué es | Quién lo aporta |
|---|---|---|---|
| Host, `PCH_*` | 17 | API de la consola: lectura/escritura de registros, espera, log, carga de módulo, parada | El host (melonDS en Android) |
| Contexto e hilos | 3 | `OS_SaveContext`, `OS_LoadContext`, `PC_startThread` | Reemplazar `Context.S` por fibras con pthreads, como Twinsanity (`runner/te_fiber_android.c`) |
| Tabla de módulos | 2 | `PC_modules`, `PC_moduleCount` | Generada en el build (no está en el repo) |
| libm | 3 | `sin`, `cos`, `atan2` | El host |
| Datos de la ROM | 76 | Tiles, paletas, pantallas, binarios comunes, tabla de seno (`FX_SinCosTable_`) y `Math::atan2Table` (de `decomp/config/assets.txt`) | El host los carga desde la ROM en sus direcciones de DS |

## Enlace y wasm2c (probe)

- `tools/wasm/build_decomp.sh OUT` compila, enlaza y, si `WASM2C` apunta a un binario, convierte a C.
- `tools/wasm/gen_rom_slots.py` crea un símbolo vacío por cada entrada de `decomp/config/assets.txt` (77 con la tabla
  de módulos). El host copia ahí los bytes de la ROM. Los símbolos llevan el nombre de enlace (`asm label`), así que no
  hace falta conocer las direcciones de DS.
- `decomp.wasm` (9,3 MB) enlaza sin símbolos pendientes. Sus imports de host son `PCH_copySome`, `PCH_fillSome`,
  `PCH_read16`, `PCH_sendSome`, `PCH_stop`, `PCH_wait`, `PCH_write16`, `OS_SaveContext`, `OS_LoadContext`,
  `PC_startThread` (y `instance`, de wasm2c). Otros de la lista de 17 `PCH_*` quedan sin usar en este enlace.
- `wasm2c` genera `decomp.c` (62 MB), que compila como C para x86-64 (`clang -O0 -c`). Sin ejecutar.

## Arranque en el arnés (x86, probe)

- `tools/wasm/compile_units.py` compila con las mismas reescrituras de volatile y aritmética que `tools/pc/build.py`
  (importa sus funciones). Sin ellas el juego leía registros de hardware como memoria normal y se quedaba en bucle.
- `tools/wasm/run_harness.sh OUT SEGUNDOS` compila `decomp.c` con `harness.c` y los imports de `gen_stubs.py`, y
  ejecuta `PC_start`. Un watchdog corta el arranque y muestra las llamadas al host.
- Resultado: `PC_start` pasa `OS_Init`, `PXI_Init` (el handshake de sincronización PXI con un ARM7 falso que cuenta
  lecturas) y llega a `CTRDG_Init`, que espera el bit de `PXI_CALLBACKS_READY` que el ARM7 debe activar. Ahí se para.
- La memoria lineal es de 210 MB: cubre el mapa de DS hasta el área de vigilancia (0x0C880000). Con 50 MB el
  juego escribía fuera de rango.

## Pendiente

1. Modelar el ARM7 (las respuestas PXI por etiqueta, y lo que `CTRDG_Init` y el cargador de archivos esperan). En el
   host real esto lo hace melonDS; el arnés solo tiene un contador.
2. Implementar los imports de host reales (`PCH_*`, `OS_*Context`, `PC_startThread`) en el host Android.
3. Generar `PC_modules` de verdad en el build (el probe deja una tabla vacía).
4. Fibras con pthreads en lugar de `Context.S` (como `runner/te_fiber_android.c`).
5. Ejecutar hasta el primer frame y comparar con la versión x86.
