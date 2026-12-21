# Microsoft Store — Gel Merge

Identidad asignada a buttclap-dev, Store ID 9NJSH9XGX3PV. Win32 x64, sin servicios Xbox. MicrosoftGame.config omite TitleId, MSAAppId y ExtendedAttributeList deliberadamente.

Requisitos: compilación Windows de distribución con DLLs, créditos y licencias completos; icono cuadrado aprobado; derechos de distribución de todos los activos confirmados; GDK público de octubre de 2026 (https://github.com/microsoft/GDK/releases). No requiere reescribir el motor ni comprar certificado comercial.

En una consola PowerShell con makepkg.exe del GDK en PATH, ejecutar:

```powershell
.\store\pack.ps1 -GameDirectory C:\GelMerge\release -Icon C:\GelMerge\icon.png -OutputDirectory C:\GelMerge\submission -PrivateKeyPath C:\Private\GelMerge.lekb -RightsConfirmed
```

No usar -RightsConfirmed hasta verificar las licencias de música y otros activos. El script no publica ni inicia sesión. Revisar el informe Submission Validator, comprobar dependencias de runtime (incluidas las DLL de SDL_mixer), instalar y ejecutar el paquete de prueba conforme a las instrucciones GDK. Subir MSIXVC y EKB y los informes/símbolos requeridos por Partner Center; nunca subir el LEKB privado al repositorio ni compartirlo. Conservarlo para futuras actualizaciones. La versión de paquete 1.0.0.0 es provisional, incrementar en futuras entregas.

Documentación oficial:
https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/packaging/overviews/packaging-getting-started-for-pc-msixvc2?view=gdk-2610
https://learn.microsoft.com/en-us/gaming/game-publishing/tutorial-xbox-managed/how-to-create-a-package

El manifiesto y script aún necesitan ejecución y validación en Windows con GDK instalado. El paquete comercial no está generado. No se han resuelto los derechos de la música.
