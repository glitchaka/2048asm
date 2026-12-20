# Jelly Merge — publicidad opcional para Windows x64

SDK oficial Liftoff/Vungle Win32 7.2.0. El motor sigue siendo ensamblador y el EXE no requiere el SDK para ejecutarse. En Linux no se solicita publicidad. La DLL opcional se carga solamente desde la ruta de la aplicación / System32. Si falta o falla la inicialización, el juego sigue sin anuncios.

## Configuración de producción

En el panel de Liftoff (https://publisher.vungle.com/) crear/seleccionar la aplicación Windows y una colocación intersticial. Copiar su App ID y nombre/ID de colocación indicado por el panel al archivo JellyAds.ini (ver ejemplo). No incluir contraseñas, claves de pago ni tokens de cuenta. La publicidad queda deshabilitada por defecto; solo habilitar tras aprobar cuenta/aplicación, verificar política de privacidad, audiencia COPPA, consentimiento y pruebas con anuncios de prueba. La SDK administra el consentimiento GDPR; se configura la exclusión CCPA por defecto. WebView2 Runtime es requerido; incluirlo en el proceso de instalación según documentación oficial.

Valores propuestos, configurables por el editor: al menos 5 partidas terminadas, 1800 segundos (30 minutos) iniciales libres de publicidad por sesión y 1200 segundos (20 minutos) mínimos entre anuncios. Las tres condiciones deben cumplirse conjuntamente; no se fuerza el anuncio al cumplirse un temporizador, sino únicamente al terminar una partida. Una sesión breve no muestra publicidad obligatoria. Solo se cuenta el cambio real a GAME OVER, no pulsar R. Si no hay inventario, no se bloquea el juego ni se simulan impresiones. Durante reproducción no se avanza la física. No hay solicitudes durante --self-test.

## Compilación

En Windows x64, con Visual Studio Build Tools (prompt x64), NuGet CLI y PowerShell: ejecutar ads/build.ps1. El resultado opcional se obtiene en ads-dist; distribuir sus DLLs y JellyAds.ini junto al ejecutable y SDL2.dll. CI independiente compila el puente, comprueba las pruebas de la política y compila el juego sin dependencias obligatorias nuevas.

La configuración local no es un panel remoto: una modificación para usuarios ya instalados requiere actualizar el archivo distribuido. Los vídeos recompensados quedan pendientes de definir una recompensa y un botón voluntario; nunca otorgar recompensas por el simple cierre de un anuncio. La integración no acredita ingresos hasta asociar los identificadores reales y validar una reproducción en Windows con WebView2.

Docs: https://support.vungle.com/hc/en-us/articles/45026606409371-Integrate-Vungle-SDK-for-Win32-WinUI-3-WinForms-or-WPF
