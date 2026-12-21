# Gel Merge

Desarrollado por **ButtClapDev**.

Recreación independiente de las mecánicas de Jelly X2, escrita en ensamblador x86-64 (GNU assembler, sintaxis Intel). SDL2 proporciona ventana, renderizado e entrada. Motor del juego íntegramente en ensamblador; sin JavaScript ni motor físico externo.

## v0.9.0 — Gel Merge y música

- Gel Merge es el nombre visible del juego; el repositorio se mantiene como 2048asm.
- La música de fondo se reproduce en bucle desde el menú, durante la partida y entre rondas. Los cinco efectos se mezclan independientemente; volumen musical al 25 %.
- Música MP3 incrustada mediante `.incbin`, sin buscar archivos en tiempo de ejecución. Esta edición de prueba incluye los primeros 187,44 segundos de la pista proporcionada: la transferencia completa de 2 h 03 min no se completó. El archivo se puede sustituir en compilación por la pista completa sin cambiar el motor.
- SDL2_mixer 2.8.1 para Windows (incluido con SDL2 en el ZIP); Linux requiere SDL2_mixer y SDL2. Véase [MUSIC-CREDITS.md](MUSIC-CREDITS.md). El autor afirma que la pista es libre de copyright; la licencia de redistribución comercial de la publicación original no se ha verificado independientemente.

## v0.8.1 — Trayectoria independiente, sin publicidad

- Retirado el SDK publicitario y su puente nativo. Los paquetes de escritorio no incluyen componentes de publicidad ni necesitan configurarlos.

- Los puestos 1, 2 y 3 solo seleccionan el valor de la próxima masa. El origen central (x=240) y el vector de lanzamiento son independientes del puesto. La guía no gira ni desaparece al alternar con teclas o clics sin arrastre. Las flechas y el arrastre modifican deliberadamente el vector; el lanzamiento real comparte ese origen y vector.
- Prueba de regresión de selección por teclado y ratón, origen y velocidades de las tres masas en CI.

## Ventana sin marco, objetivo persistente y poderes

- Ventana SDL sin decoración del sistema; botón X propio y Esc para salir (o cancelar un poder activo).
- Las flechas desplazan el objetivo en cada cuadro, con aceleración gradual e independencia de la repetición de teclado del sistema. Al cambiar de pieza, se conserva íntegramente el vector y el origen. Un marcador muestra el objetivo y la guía muestra la trayectoria prevista.
- **REROLL:** cambia los tres valores disponibles. **REMOVE:** seleccionar y hacer clic sobre una masa para eliminarla. **MOVE:** arrastrar una masa existente dentro del recipiente; se pausa la simulación mientras se mantiene agarrada y se reanuda al soltar. Las partículas se trasladan juntas sin reconstruir la masa.
- Cada poder tiene una carga por partida, decisión de balance provisional. Un objetivo inválido o una cancelación sin desplazamiento no consume la carga. Se indica la disponibilidad en pantalla.

## v0.5.0 — Gráficos y apuntado con teclado

- La forma de las piezas de selección y el recipiente provienen de contornos vectoriales originales rasterizados con cobertura alfa; se componen mediante texturas SDL2. No se dibujan con óvalos o segmentos escalonados. Las superficies dinámicas usan cobertura fraccionaria calculada a partir del campo escalar y su gradiente; se recortan contra la máscara suavizada del recipiente.
- Glifos tipográficos de mayor resolución, conservando las dimensiones lógicas del texto. Los mapas de cobertura están incrustados en el ensamblador; los scripts de generación son opcionales, sin dependencia en tiempo de ejecución.
- Flechas: ajustar las componentes X e Y del vector de lanzamiento. La longitud controla la potencia y el ángulo determina la dirección. La trayectoria punteada se actualiza sin lanzar y permanece visible tras apuntar. Espacio lanza con el vector elegido; mantenerlo pulsado no repite el disparo. La posición de origen es común e independiente de la pieza seleccionada.
- Ratón: clic selecciona; arrastrar y soltar lanza, con contorno persistente. La pérdida de foco cancela el arrastre.
- Pruebas de teclado y ratón integradas en `--self-test`, incluyendo velocidades laterales y ascendentes. SDL2 >= 2.0.12.

## Motor de líquido particulado

- Reemplaza completamente la física de esferas y mallas elásticas de v0.2. Las piezas son conjuntos de partículas con posiciones y velocidades independientes, sin radios de colisión globales, muelles permanentes, vértices fijos ni forma de reposo circular.
- Presión por separación local, cohesión de corto alcance, mezcla viscosa de velocidades y gravedad. Una rejilla espacial de 16 px limita las búsquedas de vecinos. Tres subpasos por cuadro y cuatro iteraciones de presión por subpaso.
- La cohesión entre componentes desconectados favorece su reunión; no obliga a volver a una esfera. Las partículas pueden deslizarse, reorganizarse y ocupar huecos.
- La fusión cambia la propiedad de las partículas existentes. Una curva de tamaño por valor ajusta su densidad visual y escala la nube existente; no crea una nueva esfera. El número de partículas se conserva entre fusiones, pero se remuestrea al fusionar para evitar que las piezas crezcan exponencialmente de área.
- Silueta generada a partir del campo escalar de partículas (metaballs), con cobertura alfa fraccionaria, recortada a la máscara del recipiente.
- Lanzamiento vectorial: arrastrar desde una de las tres piezas en cualquier dirección. Longitud del arrastre = potencia, con límites; el ángulo no está restringido a la vertical. Guía punteada durante el arrastre. Las piezas parten de una nube aplanada y el movimiento posterior lo determina la física.

## Ejecutar

Descargas: https://github.com/glitchaka/2048asm/releases

- Windows x64: extraer el ZIP completo y ejecutar `GelMerge.exe`. El ZIP de release incluye SDL2.dll.
- Linux x64: extraer el tar.gz, instalar SDL2 y SDL2_mixer de ejecución (`libsdl2-2.0-0` y `libsdl2-mixer-2.0-0` en Debian/Ubuntu, o equivalente), ejecutar `./gel-merge-linux`.

Controles: ratón izquierdo sobre una pieza superior, arrastrar y soltar; clic sin desplazamiento solo selecciona. Teclado: 1–3 seleccionan la pieza, las cuatro flechas mueven el objetivo (mantener para ajuste continuo), Espacio lanza en la dirección indicada, R reinicia, Esc cancela un poder activo o vuelve al menú. Los poderes se activan exclusivamente mediante sus botones.

## Compilar y probar

Linux (GCC, Make, SDL2 y SDL2_mixer de desarrollo):

```sh
make
make test
./gel-merge-linux
```

Windows x64 (compilación cruzada con Clang y LLD):

```sh
make windows
```

Junto al EXE se necesitan SDL2.dll y SDL2_mixer.dll x64; se incluyen en el ZIP de release. Los sprites tipográficos se rasterizaron a partir de Lato Medium; aviso de licencia en `NOTICE-LATO.txt`. El ejecutable admite `--self-test` también en Windows, sin depender del CRT. Para pruebas sin ventana: `SDL_VIDEODRIVER=dummy`.

## Alcance y validación

Es una aproximación de fluido particulado basada en interacciones locales, no un solver Navier–Stokes exacto ni una copia del motor propietario. La curva de tamaño, viscosidad y cohesión se han ajustado a partir de los vídeos de referencia; no se han extraído sus recursos gráficos. Las pruebas deterministas incluyen lanzamiento en las cuatro direcciones cardinales y diagonal ascendente, fusión y remuestreo, conservación del número de partículas sin fusión, viscosidad, separación de distintos valores y 1200 cuadros con lanzamientos repetidos y límites del recipiente. Se ha probado la interacción real mediante arrastre y mediante eventos de teclado izquierdo/derecho en Linux. La release automatizada prueba además el ejecutable Windows con SDL2 y controlador de vídeo dummy.

## Audio y menú (0.7)

Los cinco MP3 proporcionados están en `audio/`, junto con sus versiones PCM mono S16LE de 22050 Hz. El ensamblador incorpora los PCM con `.incbin`: no se necesitan archivos de audio en tiempo de ejecución. SDL2 reproduce los efectos Start/Continue, seleccionar poder, salir, lanzar y poder agotado. El menú permite iniciar, continuar o salir; la cabecera permite desplazar la ventana sin decoración en plataformas con SDL hit-test.

## Diagnóstico oculto

Desde el menú inicial o el menú de pausa, mantener Shift y hacer clic izquierdo sobre el título GEL MERGE; escribir `test` sin Enter (el diagnóstico reinicia la partida actual). `1` precarga 48 masas reales, `2` reinicia y lanza automáticamente cada 1000 ms; reduce el intervalo 100 ms cada 5 s hasta 16 ms (máximo un lanzamiento por cuadro). `P` pausa/reanuda lanzamientos; `Esc` vuelve al menú. No aparecen controles de diagnóstico en modo normal. Se ignora solo el fin por cuello lleno durante el estrés; se conservan las fusiones y límites de cuerpos/partículas, con reinicios automáticos en la rampa. No se conserva la puntuación de prueba.

HUD: FPS, mayor intervalo entre cuadros y trabajo medio del último segundo, masas y partículas; en Windows también CPU del proceso normalizada por procesadores lógicos y conjunto de trabajo (MiB). Se registra una muestra por segundo en `%APPDATA%\ButtClapDev\GelMerge\stress.csv` (Linux: ruta de datos SDL, normalmente `~/.local/share/ButtClapDev/GelMerge/stress.csv`). Cerrar el modo para vaciar el búfer. Una sesión nueva sobrescribe el CSV. Incluye memoria pico/privada, CPU en centésimas de porcentaje, tiempos en microsegundos, lanzamientos y reinicios. Linux marca CPU/RAM como -1 (no medidos). GPU no medida. Sin telemetría ni dependencias adicionales. Pruebas automáticas de clave, precarga, lanzamiento y curva de aceleración.
