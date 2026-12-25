# VanillaDeluxeAndroid

Port Android de [Replumbed](docs/README_PC.md), el port de PC de New Super Mario Bros. (Nintendo DS) basado en una decompilación del juego.

## Estado
- Este repo contiene ahora el port de escritorio de Replumbed (C++ con CMake, SDL2 y OpenGL 3.3) y aún no compila para Android.
- Lo que ya hay: el icono (`branding/`) y las imágenes de los controles táctiles de referencia (`assets/touch/`: cruceta, A, Y y pausa).
- El port a Android (objetivo de compilación del juego, renderizado en OpenGL ES, controles táctiles editables, modo ancho sin estirar y compilación con GitHub Actions) está por hacer.

## Lo que hará falta tener
- Tu propia copia legal del juego: un `.nds` de la versión USA (`A2DE`). No va incluida en el repo ni en el APK.

## Licencia
GPL-3.0, como el original (ver `LICENSE`). El código de la decompilación en `decomp/` se usa con permiso de su autor.
