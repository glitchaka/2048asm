# 2048asm — Jelly Merge

Juego de escritorio inspirado en Jelly X2. Motor, física, lógica, interfaz y entrada escritos en ensamblador x86-64 (GNU assembler, sintaxis Intel). SDL2 proporciona la ventana, gráficos y eventos. No utiliza un motor de juegos ni código fuente C/C++.

## Mecánicas

- Selección de una de tres gelatinas, caída por gravedad, colisiones y fusiones de valores iguales.
- Puntuación, récord durante la sesión, objetivo de 256 y continuación después del objetivo.
- Gelatinas deformables con 32 nodos radiales, muelles, amortiguación y conservación aproximada del área; la malla determina los contactos y el contorno visible.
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

Versión 0.2. Pruebas deterministas de caída, límite inferior, colisiones, fusión, objetivo, recuperación elástica, conservación del área y 1200 pasos de juego con lanzamientos repetidos. La física usa cuatro subpasos por cuadro; cada nodo tiene una coordenada radial y velocidad propias. Los contactos entre piezas se aproximan mediante la proyección de los vértices sobre el eje entre centros; no es un solucionador general de mallas 2D con movimiento tangencial libre. El área se proyecta al área de reposo de cada nivel. Los contornos se rasterizan por intersecciones de líneas horizontales con los segmentos de la malla. El arte es procedural y original; no se incluyen recursos del juego de referencia. La física y la estética no son una reproducción exacta.
