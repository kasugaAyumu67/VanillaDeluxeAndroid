# Port a Android: resultados de las pruebas de toolchain

Probado en GitHub Actions (ubuntu-24.04, LLVM 21, binutils de aarch64/arm).

## Por qué importa la arquitectura
El juego se compila con punteros de 32 bits (ABI x32 en x86-64) porque sus estructuras y los estados guardados usan direcciones
de 32 bits. Hay que elegir un target que tenga punteros de 32 bits de forma nativa.

## arm64-v8a (aarch64) con punteros de 32 bits: no funciona
- `--target=aarch64-linux-gnu_ilp32`: LLVM 21 falla con `backend data layout ... does not match expected target description`.
- `--target=aarch64-linux-gnu -mabi=ilp32`: `error: unknown target ABI 'ilp32'`.
- `--target=aarch64_32`: solo existe para Apple (Mach-O), no para ELF de Linux/Android.
- lld no tiene emulación `aarch64elf32` (ELF32 de AArch64).
Conclusión: no hay toolchain para generar ni enlazar código arm64 con punteros de 32 bits.

## armeabi-v7a (ARMv7, 32 bits nativo): el toolchain funciona
- `clang --target=armv7a-linux-gnueabihf -mfloat-abi=hard`: objeto ELF32, máquina ARM.
- `ld.lld -m armelf`: enlaza ELF32 ARM.
- El build del juego (`tools/pc/build.py` con esos flags) compila hasta `pc/game/Context.S`, que está escrito en ensamblador x86.

## Lo que queda para ARMv7
1. `pc/game/Context.S`: cambio de contexto, llamadas al host (`PC_call`, `PC_giveBack`) y los segmentos `%gs` de x86 que guardan
   los límites de la pila. Hay que reescribirlo en ARM (TLS o una variable global).
2. `pc/game/View.cpp`: tres funciones usan x87 inline (`fsin`, `fcos`, `fsqrt`, `fpatan`). Se sustituyen por libm.
3. Revisar `tools/pc/build.py` y `pc/host/game_program.S` para el formato ELF32 ARM.
4. Renderizado: OpenGL 3.3 core → OpenGL ES 3.0 (shaders `#version 330 core` → `300 es`, glad de GLES).
5. Frontend: SDL2 para Android y un proyecto Gradle, selector de ROM con SAF, controles táctiles editables en ImGui.

## Pendiente de decidir
El usuario eligió arm64-v8a antes de estas pruebas. Con arm64 haría falta cambiar el diseño de punteros de 32 bits del juego,
que afecta a sus estructuras y a los estados guardados.
