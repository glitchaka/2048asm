# 2048asm — Jelly Merge

Juego de escritorio inspirado en Jelly X2. Motor, física, lógica, interfaz y entrada escritos en ensamblador x86-64 (GNU assembler, sintaxis Intel). SDL2 proporciona la ventana, gráficos y eventos. No utiliza un motor de juegos ni código fuente C/C++.

## Mecánicas

- Selección de una de tres gelatinas, caída por gravedad, colisiones y fusiones de valores iguales.
- Puntuación, récord durante la sesión, objetivo de 256 y continuación después del objetivo.
- Deformación visual de las piezas, no simulación física de cuerpos blandos.
- Fin de partida por desbordamiento sostenido.

## Controles

- Ratón: seleccionar una pieza, apuntar y soltar en el recipiente.
- Teclado: 1–3 para seleccionar, flechas izquierda/derecha para apuntar, Espacio para soltar, R para reiniciar y Esc para salir.

## Compilación Linux x86-64

Instalar GCC, Make y los archivos de desarrollo de SDL2 (en Debian/Ubuntu: `sudo apt install gcc make libsdl2-dev`).

```sh
make
./jelly-merge-linux
make test
```

## Compilación Windows x64

Requiere Clang, LLD y Make. Desde Linux se puede compilar de forma cruzada:

```sh
make windows
```

Colocar `SDL2.dll` de 64 bits junto a `JellyMerge.exe`. La DLL puede obtenerse en https://github.com/libsdl-org/SDL/releases (SDL2, no SDL3). El ejecutable de Windows no se ha probado en un equipo Windows.

## Estado

Prototipo jugable, con pruebas deterministas de caída, límite inferior, colisiones, fusión y objetivo. El arte es procedural y original; no se incluyen recursos del juego de referencia. La física y la estética no son una reproducción exacta.
