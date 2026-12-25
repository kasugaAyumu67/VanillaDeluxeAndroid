# VanillaDeluxeAndroid

Port Android de [VanillaDeluxeGodot](https://github.com/seiiimy/VanillaDeluxeGodot) (New Super Mario Bros. DS para PC, con Godot 4.8).

## Qué cambia en Android
- **Ultrawide sin estirar:** en el móvil el mundo se abre a lo ancho (aspecto *expand*) en vez de dejar bandas negras o estirar la imagen.
- **Controles táctiles:** cruceta, A (saltar), Y (correr) y pausa, con las imágenes de `assets/touch/`. Botón **Diseño** (arriba al centro) para moverlos, cambiar su tamaño y su opacidad. Se guardan en el propio teléfono.
- **Icono:** el bloque de Mario, en `branding/`.
- **Pantalla en horizontal** fija.

Código nuevo: `scripts/port/mobile/` (`mobile_shell.gd` y `touch_controls.gd`). En PC no cambia nada.

## Compilar
Todo se compila en GitHub Actions (`.github/workflows/android.yml`). Cada push a `main` genera `VanillaDeluxe-android`, un APK, en la pestaña Actions.

Para instalarlo en un teléfono hay que permitir instalar apps de fuentes desconocidas. El APK está firmado con una clave de depuración.

## Lo que hace falta
- Tu propia copia legal del juego (ROM `.nds`). No va incluida en el repositorio ni en el APK.

## Estado y límites
- Esta versión es la del proyecto de Godot tal como llega en el zip. El núcleo nativo en C++ (`core/`) aún no está compilado para Android.
- Los controles táctiles están pensados para la disposición de la referencia (`branding/`). El botón de correr es la Y; la asignación exacta está por confirmar en un teléfono real.
- Las pruebas de juego en Android no se han hecho todavía: las primeras comprobaciones son en el teléfono.

## Licencia
El código propio va bajo MIT (`LICENSE`). El código fuente decompilado de `core/game/` no es MIT: se usa con permiso de su autor (ver `core/README.md`).
