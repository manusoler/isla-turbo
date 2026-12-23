# AGENTS.md

Guía para agentes que trabajan en **Isla Turbo**, un juego de coches y aventuras 3D para Android escrito en C++17 + OpenGL ES 3.0, con una actividad Java mínima. Sin dependencias de red, sin Gradle, sin bibliotecas de terceros.

- Portada del repositorio (presentación, capturas, controles y descarga): `README.md`. No cita el número de versión; enlaza a la última publicación.
- Documentación para jugadores: `LEEME.md`.
- Documentación técnica detallada (compilación, pruebas, organización del código, formato de guardado): `juego/README.md`. Léela antes de tocar el motor.

## Idioma y estilo

- Todo (código de comentarios, textos del juego, documentación y mensajes de commit) está en **español**.
- Formato C++ según `juego/.clang-format` (LLVM, sangría 4, columna 110, `SortIncludes: Never`).
- Commits: `Isla Turbo X.Y.Z: resumen` y una lista de cambios en viñetas.

## Estructura

- `juego/motor/` — motor del juego (C++). `android.cpp` es el puente JNI; el resto compila también en Linux para las pruebas.
- `juego/android/` — manifiesto, actividad `es/islaturbo/juego/Isla.java` y recursos.
- `juego/tests/` — pruebas y generadores de capturas que se ejecutan en Linux con EGL en memoria (`fase2.h`, `fase3.h`, `modos.h`, `retos.h` se incluyen desde `prueba.cpp`).
- `juego/tools/` — scripts de compilación (`compilar.sh`), validación (`validar.sh`), publicación desde CI (`publicar.sh`, `ci/Dockerfile`), pruebas en host (`host.sh`), sanitizadores (`sanitizar.sh`), vídeo (`video.sh`), guía PDF (`guia.py`) y glifos (`letras.py`).
- `juego/datos/` — glifos generados (Inter Display, OFL).
- `juego/guia/` — capturas usadas por la documentación.
- `build/` — salida de compilación y capturas (ignorado por git).
- `.firma/` — clave de firma del APK. **Privada: nunca la subas, copies ni borres.** Perderla impide actualizar las instalaciones existentes.
- `.forgejo/workflows/publicar.yml` — publicación automática en Forgejo al subir una etiqueta `vX.Y.Z` (véase «Publicación automática» en `juego/README.md`).

## Ficheros que no van al repositorio

`IslaTurbo.apk`, `IslaTurbo.mp4` y `Guia-IslaTurbo.pdf` se generan en la raíz pero están en `.gitignore` (`*.apk`, `*.mp4`, `*.pdf`). No los añadas al historial: se distribuyen aparte.

## Comandos

Ejecutar siempre desde la raíz del repositorio (los scripts hacen `cd` a ella vía `juego/tools/env.sh`).

```bash
# Pruebas en Linux (G++, Mesa EGL/GLES, libpng, zlib, cabeceras del NDK)
juego/tools/host.sh prueba && build/host/prueba      # prueba principal; ejecutar siempre
juego/tools/host.sh paseo && build/host/paseo        # partida completa simulada
juego/tools/sanitizar.sh                             # ASan + UBSan sobre prueba

# APK (JDK 21, SDK 35, Build Tools 35.0.0, NDK)
juego/tools/compilar.sh
juego/tools/validar.sh

# Publicar (lo hace el CI al subir la etiqueta; el ensayo, solo en un clon limpio)
git tag vX.Y.Z && git push origin main vX.Y.Z
```

Otras pruebas (`entrada`, `reanudar`, `visibilidad`, `camara`, `vestuario`, `heroes`, `fotos`, `fotos2`, `fotos3`…) se compilan igual con `juego/tools/host.sh <nombre>` y se describen en `juego/README.md`.

## Reglas al cambiar el juego

- **Compatibilidad del guardado**: los valores `partida` y `misiones` conservan su formato; lo nuevo va en `extra0`–`extra3` (bits libres). Una versión nueva debe leer las partidas de las anteriores. Hay pruebas de esto en `prueba`.
- **Versión**: al publicar, incrementa `android:versionCode` y `android:versionName` en `juego/android/AndroidManifest.xml` y actualiza la versión en `LEEME.md` y `juego/README.md`. `validar.sh` comprueba que coinciden con el APK. La versión se publica subiendo la etiqueta `vX.Y.Z`: el CI compila, firma y crea la versión con el APK y la lista de cambios, que sale de los mensajes de commit.
- El manifiesto **no declara permisos**; `validar.sh` falla si aparece alguno.
- Las bibliotecas nativas deben quedar alineadas a 16 KiB (ya lo hace `compilar.sh`).
- Al añadir funciones de juego, añade pruebas en `juego/tests/` (siguiendo el patrón `faseN.h`) y documenta el cambio en `LEEME.md` (jugadores) y `juego/README.md` (técnico).
- El juego es para niños: sin anuncios, sin compras, sin conexión, sin cuentas.
