# Isla Turbo 2.4.0

El APK se instala directamente desde la [carpeta principal](../LEEME.md). Este documento explica cómo modificar, probar y volver a compilar el proyecto.

## Compilación para Android

Desde la carpeta que contiene `juego/`, en Linux x86-64, utiliza Bash, Python 3, JDK 21, Android SDK Platform 35, Build Tools 35.0.0 y el NDK con LLVM. La compilación de referencia utiliza el NDK 30.0.16248370. No se descargan paquetes al compilar.

```bash
export ANDROID_SDK_ROOT="$HOME/Android/Sdk"
export ANDROID_NDK_HOME="$ANDROID_SDK_ROOT/ndk/30.0.16248370"
juego/tools/compilar.sh
juego/tools/validar.sh
```

Si utilizas otro directorio de instalación, ajusta las rutas o deja que `juego/tools/env.sh` detecte el SDK local. Puedes especificar `JAVA_HOME` y `BUILD_TOOLS` si hay varias instalaciones. El script compila C++17, genera el DEX y los recursos de Android, alinea las bibliotecas y firma `IslaTurbo.apk`. Las arquitecturas incluidas son arm64-v8a, armeabi-v7a, x86 y x86_64.

El paquete es `es.islaturbo.juego`. La versión 2.4.0 tiene código 9, nivel mínimo 23, destino 35 y requiere OpenGL ES 3.0. El validador comprueba la firma, la versión, el manifiesto sin permisos, el contenido del ZIP, los nombres de los héroes, las funciones JNI y la alineación de las bibliotecas a 16 KiB.

### Actualizaciones

La primera compilación crea una clave local en el directorio privado `.firma/` de la carpeta principal. Para publicar una actualización, conserva esa carpeta en privado, compila con la misma clave e incrementa `android:versionCode` en `android/AndroidManifest.xml`. Puedes usar `ISLA_FIRMA` para indicar otra ubicación de la clave. Distribuye solo el APK. Al perder la clave no podrás actualizar las instalaciones anteriores con el mismo identificador.

### Publicación automática

Al subir una etiqueta `vX.Y.Z`, Forgejo Actions ejecuta [`.forgejo/workflows/publicar.yml`](../.forgejo/workflows/publicar.yml), que llama a `juego/tools/publicar.sh`. El script comprueba que la etiqueta coincide con `android:versionName`, ejecuta `prueba`, compila, valida el APK, comprueba que la huella del certificado es la de [`tools/firma.sha256`](tools/firma.sha256) y crea la versión en la forja con `IslaTurbo.apk` y la lista de cambios. La lista sale de los mensajes de commit desde la etiqueta anterior: los commits «Isla Turbo X.Y.Z: …» aparecen con sus viñetas y el resto, como «Otros cambios».

```bash
# Con la versión ya incrementada en el manifiesto, LEEME.md y este documento, y el commit hecho:
git tag v2.4.1
git push origin main v2.4.1
```

- El job corre en el runner con la etiqueta `android`, cuya imagen se construye con [`tools/ci/Dockerfile`](tools/ci/Dockerfile) (JDK 21, SDK 35, Build Tools 35.0.0, NDK r30, G++ y Mesa). `ISLA_SERIE=1` hace que `compilar.sh` y `host.sh` compilen de uno en uno, para máquinas con poca memoria.
- La clave de firma solo está en la forja, como secretos del repositorio: `ISLA_FIRMA_P12` (`isla.p12` en base64) e `ISLA_FIRMA_CLAVE` (el contenido de `clave`). Sin ellos el script no publica: nunca firma una versión con una clave nueva.
- Si existen la variable `ESPEJO_GITHUB_REPO` (`usuario/repositorio`) y el secreto `ESPEJO_GITHUB_TOKEN` (permiso de escritura sobre el contenido de ese repositorio), la misma versión se repite en GitHub con el mismo APK. GitHub no compila ni firma nada; el commit de la etiqueta tiene que haber llegado antes al espejo.
- [`.forgejo/workflows/ensayo.yml`](../.forgejo/workflows/ensayo.yml) hace un ensayo: los mismos pasos con una clave desechable y sin publicar. Se lanza a mano desde la pestaña Actions y también solo, al cambiar los workflows o los scripts de compilación. En local, `juego/tools/publicar.sh ensayo` solo funciona en un clon limpio, porque deja en la raíz un APK firmado con otra clave.
- El script se puede repetir: si la versión ya existe, solo añade el APK que falte.

## Pruebas en Linux

Usa G++ con C++17, Mesa con EGL y OpenGL ES, los encabezados del NDK, libpng y zlib con sus archivos de desarrollo. Las pruebas gráficas crean una superficie EGL en memoria y pueden ejecutarse sin un escritorio.

```bash
juego/tools/host.sh prueba
build/host/prueba
juego/tools/host.sh paseo
build/host/paseo
juego/tools/host.sh capturas
build/host/capturas 1280 720
juego/tools/host.sh aventura
build/host/aventura 1152 648
juego/tools/host.sh vestuario
build/host/vestuario
build/host/vestuario heroes
build/host/vestuario heroes espalda
juego/tools/host.sh heroes
build/host/heroes 1280 720
juego/tools/host.sh camara
build/host/camara
juego/tools/host.sh visibilidad
build/host/visibilidad 960 480 0
build/host/visibilidad 1280 720 4
juego/tools/host.sh entrada
build/host/entrada
juego/tools/host.sh reanudar
build/host/reanudar
```

`prueba` comprueba la accesibilidad de las estrellas y las armas, el manejo con uno y dos dedos, las colisiones, el recorrido a pie, el garaje, los menús, las preferencias y las vueltas en ambos modos de velocidad. Después de recuperar una partida con las tres misiones completas, equipa cada uno de los 14 trajes, prueba el láser doble y la espada gigante y vuelve a subir al coche. También verifica las reapariciones, los avisos de desbloqueo, la selección de los retratos en diez formatos de pantalla y la compatibilidad con partidas anteriores.

`entrada` utiliza la interfaz JNI desde C++ para probar los gestos en coordenadas normalizadas. `reanudar` simula la pérdida y recuperación del contexto gráfico en plena partida. Las capturas se escriben en `build/`. Para comprobar accesos a memoria y comportamiento indefinido, ejecuta `juego/tools/sanitizar.sh` con los sanitizadores de GCC.

`prueba` incluye también `tests/modos.h`, que comprueba las rondas, los umbrales de las medallas, una vuelta de oro con trazada interior, el fantasma, las oleadas con un jugador quieto, 400 planes del reto del día y el guardado de los retos. `juego/tools/host.sh fotos` y `build/host/fotos 1280 720` escriben capturas de las pantallas de los retos en `build/fotos/`. `tests/fase2.h` cubre la versión 2.3: las seis rampas en los dos sentidos, la carrera con un jugador que no gira y otro con trazada interior en las tres copas, el taxi, el jefe con y sin esquivar y los monstruos veloz, volador y gordo. `fotos2` captura sus pantallas. `tests/fase3.h` cubre la versión 2.4: el guardado de `extra1` y `extra2`, las compras de la tienda en siete formatos de pantalla, las llaves y los cofres (accesibles a pie según la misma inundación de la prueba del mapa) y el viaje a Isla Nevada, con sus 24 estrellas accesibles, la frenada sobre nieve y la reanudación de la partida en cada isla. `fotos3` captura sus pantallas.

`paseo` ensaya una partida desde cero mediante entradas táctiles. Recoge las dos armas, completa las tres misiones y comprueba que se pueden equipar el Piloto de oro y Rai. Después recorre las calles con el joystick hasta reunir las 24 estrellas, reinicia la búsqueda y termina una vuelta al circuito. Al volver a cargar se comprueba que se conservan los 14 trajes. `vestuario` genera las fotos de grupo y `heroes` captura la selección de personajes y el aviso de premio.

`visibilidad` coloca siete monstruos alrededor del jugador y prueba los 14 trajes desde cuatro ángulos. Compara los píxeles de la zona central con una referencia sin obstáculos y comprueba que, cuando los rivales están al fondo, la imagen permanece idéntica. Las capturas muestran la escena [sin transparencia](guia/grupo-anterior.png) y [con la corrección de la versión 2.1.1](guia/grupo.png). El motor atenúa la parte de los monstruos que tapa al héroe. La cámara mantiene su orientación y los controles no cambian.

Para generar [el vídeo](../IslaTurbo.mp4), ejecuta `juego/tools/video.sh` con FFmpeg, libx264 y ffprobe instalados. Reproduce una secuencia de entradas táctiles de `tests/demo.cpp` en el mismo motor y mezcla el audio local a 24 kHz. Los círculos blancos indican los toques durante la grabación. La frecuencia del vídeo no mide el rendimiento de un teléfono.

La [guía de bolsillo](../Guia-IslaTurbo.pdf) se genera con `juego/tools/guia.py` usando las capturas guardadas en `guia/`. El script utiliza Python 3 del sistema con Pycairo, PyGObject, PangoCairo e Inter Display.

## Comprobación en Android

La instalación de la versión **2.1.1** sobre la 2.1.0 conservó los cinco héroes conseguidos y [la selección de Rai](guia/actualizacion-android.png). En [la calle de salida](guia/rai-calle-android.png) se ven la primera estrella ya registrada, las dos armas disponibles y el contador de ocho monstruos morados de la partida anterior. [Al llegar al cruce](guia/rodeado-android.png) se comprobó que la transparencia mantiene visibles a Rai y su espada cuando lo rodean varios monstruos.

Con la espada se terminaron las misiones pendientes. [La pantalla de misiones](guia/metas-android.png) confirmó los tres objetivos y el traje de oro. Al pulsar Volver, [el juego recuperó los mandos de conducción](guia/volver-android.png) y ocultó los controles de ataque.

### Actualización de la versión 2.0.1 a la 2.1.0

En un emulador Android 15 x86_64 con OpenGL ES 3.0 se recogió [una estrella con la versión 2.0.1](guia/primera-estrella-android.png). Se instaló el APK 2.1.0 con `cmd package install -r` sobre el paquete existente. Android mantuvo la fecha de la primera instalación y cambió el código de versión de 4 a 5. Al abrir [Trajes](guia/vestuario-android.png), Pipo aparecía disponible. Se eligió su retrato y se usaron los botones Jugar y Bajar. [La captura de Pipo en la calle](guia/pipo-android.png) muestra la estrella conservada en el contador.

Con Pipo a pie se recogió la pistola y se derrotó a tres monstruos morados. El juego mostró [el aviso de DJ Pico](guia/premio-android.png). Después de detener el proceso con `cmd activity force-stop es.islaturbo.juego` y volver a abrir la aplicación, [el vestuario](guia/elegido-android.png) conservaba a Pipo equipado y permitía elegir a DJ Pico. Las capturas del mapa [antes del cierre](guia/antes-android.png) y [tras reiniciar y cambiar de traje](guia/despues-android.png) muestran la misma pistola y los mismos contadores de misión, con 3 verdes, 3 morados y 1 naranja.

Con [DJ Pico](guia/tucan-android.png) se completó [la misión de los verdes](guia/mision-android.png). Al recoger la espada se recibió [el aviso de Vera Prisma](guia/vera-premio-android.png). Después del combate, [el mapa](guia/espada-android.png) mostraba las dos armas y el láser doble. En [el vestuario](guia/rai-android.png) se podían elegir cinco de los seis héroes, incluido Rai.

Esta prueba se realizó con emulación de CPU por software y SwiftShader. Durante el arranque en frío de Android se reiniciaron servicios del sistema y la interfaz de Android tardó en responder. Se reabrió la versión anterior y se pudo completar la prueba de actualización. Queda por medir el rendimiento en un teléfono físico.

### Pruebas de versiones anteriores

Se instaló la versión 2.0.1 sobre la 2.0 en un emulador con Android 15, x86_64 y OpenGL ES 3.0. Las capturas del emulador muestran la [pantalla de inicio](guia/inicio-android.png), [la salida del coche](guia/bajar-android.png) y [la primera racha con la pistola](guia/laser-android.png).

Para comprobar el guardado se detuvo el proceso del juego y se volvió a iniciar. En este segundo arranque se agotó la espera de `am start -W` en el emulador sin aceleración. El juego terminó de abrirse y respondió a los toques. El [mapa de la partida recuperada](guia/guardado-android.png) muestra la pistola equipada y los dos contadores de misión con el progreso anterior.

## Organización

- `android/` contiene la actividad Java, la configuración de pantalla completa, el audio, las preferencias, los recursos y el manifiesto.
- `motor/android.cpp` conecta Android con el juego. La lógica y el dibujo se ejecutan en el hilo de OpenGL. El sonido se mezcla en otro hilo.
- `motor/juego.cpp` controla los vehículos, el personaje, el tráfico, los mandos y las reglas de puntuación. El guardado local incluye el vehículo, las preferencias, las 24 estrellas y el mejor tiempo.
- `motor/aventura.h` define las misiones, los puntos de recogida y los trajes. `misiones.cpp` gestiona los enemigos, los ataques, la reaparición y los premios. `personajes.cpp` y `criaturas.cpp` dibujan las armas y los personajes. `interfaz_misiones.h` contiene los controles y el mapa de la aventura.
- `motor/extras.h` y `retos.cpp` contienen los retos de la versión 2.2: medallas y coche fantasma del circuito, oleadas y reto del día. `interfaz_retos.h` dibuja el menú de retos, sus marcadores y la pantalla de resultado. Las rondas de misiones se calculan en `aventura.h` a partir de los contadores acumulados. La versión 2.3 añade en `retos.cpp` la carrera con rivales sobre raíles (`trackPoint`), el taxi y los saltos (`stunt`, con las rampas definidas en `isla.h`); el jefe y las variantes de monstruo están en `misiones.cpp` y se dibujan en `criaturas.cpp`. Todo lo nuevo se guarda en los bits libres de `extra0`. La versión 2.4 guarda monedas, tienda, cofres e isla en `extra1` y las estrellas de la otra isla en `extra2`. Isla Nevada no es otro mapa: `Island::create` genera la misma ciudad y, con `theme == 1`, `frost()` repinta los vértices por material y `scatter()` reparte otras 24 estrellas en la variable `prizes`. Al viajar, `Game::travel` vuelve a crear el paisaje y `Render::reload` lo sube de nuevo sin recrear el contexto.
- Los retos se guardan en cuatro valores nuevos, `extra0` a `extra3`. Las versiones anteriores no los leen y sus dos valores no cambian de formato. La actividad pasa también el número de día local para el reto del día.
- `motor/heroes.cpp` genera los seis nuevos modelos con sus animaciones y accesorios. `Render::makePortraits` dibuja las caras de los 14 personajes en una textura compartida de 768 × 768 una sola vez por contexto gráfico. El vestuario usa las miniaturas y un modelo tridimensional interactivo.
- El valor de preferencias `partida` de la primera versión conserva su formato. Un segundo valor, `misiones`, guarda las armas, los contadores de cada color, el máximo de estrellas alcanzado, el traje elegido y la opción de mostrar monstruos. La actividad escribe los dos valores en la misma operación.
- Los tres bits de índice de traje originales se conservan en las posiciones 53 a 55. La versión 2.1.0 añade un cuarto bit en la posición 47, libre en versiones anteriores. El acceso a cada traje se calcula a partir de los logros guardados.
- `motor/isla.cpp`, `modelos.cpp`, `malla.h` y `geo.h` generan los edificios, los objetos y las superficies de colisión. `escena.cpp`, `interfaz.cpp` y `vista.cpp` se ocupan de la cámara y el dibujo. `audio.cpp` sintetiza el sonido.
- Los glifos y el rótulo se generaron con Inter Display Black 4.001, de The Inter Project Authors, bajo la [licencia SIL Open Font License 1.1](datos/OFL.txt). En `datos/` se incluyen las imágenes rasterizadas de los glifos. Solo para regenerarlas hace falta instalar Inter Display, Fontconfig y Pillow y ejecutar `python3 juego/tools/letras.py`.
- Los iconos de Android se dibujan con el modelo 3D del juego. Para regenerarlos ejecuta `juego/tools/host.sh icono`, `build/host/icono` y `build/host/icono adaptativo`.
