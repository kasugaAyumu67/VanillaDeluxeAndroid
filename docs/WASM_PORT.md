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

## Siguiente paso

1. Definir la API `PCH_*` como imports del módulo wasm y comprobar que el enlace no pide nada más.
2. Generar `PC_modules` en el build wasm.
3. Cargar los datos de la ROM en la memoria lineal en las direcciones de `assets.txt`.
4. Convertir a C con wasm2c y comprobar que el módulo se carga.
