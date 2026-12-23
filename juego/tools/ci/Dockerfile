# Imagen de los jobs de Forgejo Actions que compilan y prueban para Android
# (etiqueta de runner «android»). No lleva claves: la firma llega como secreto del job.
#
#   docker build -t ci-android:local juego/tools/ci
FROM debian:trixie-slim

ENV ANDROID_SDK_ROOT=/opt/android-sdk \
    JAVA_HOME=/usr/lib/jvm/java-21-openjdk-amd64 \
    LANG=C.UTF-8

# Compilador y bibliotecas de las pruebas en Linux (Mesa dibuja por software, sin pantalla).
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      ca-certificates curl git unzip python3 openjdk-21-jdk-headless g++ \
      libegl1 libgles2 libegl-mesa0 libgl1-mesa-dri libpng-dev zlib1g-dev \
 && rm -rf /var/lib/apt/lists/*

# SDK Platform 35, Build Tools 35.0.0 y NDK r30, los de la compilación de referencia.
# Del NDK solo se conserva lo que usa compilar.sh (unos 700 MB de 2,3 GB): véase podar-ndk.sh.
COPY podar-ndk.sh /usr/local/bin/podar-ndk
# Los tres paquetes se bajan del repositorio oficial con su suma del índice repository2-3.xml.
RUN set -eux; \
    bajar() { \
        curl -fsSL --retry 5 --retry-all-errors --speed-limit 10000 --speed-time 60 \
             -o /tmp/paquete.zip "https://dl.google.com/android/repository/$1"; \
        echo "$2  /tmp/paquete.zip" | sha1sum -c -; \
        rm -rf /tmp/paquete; mkdir -p /tmp/paquete "$(dirname "$3")"; \
        unzip -q /tmp/paquete.zip -d /tmp/paquete; \
        mv /tmp/paquete/* "$3"; \
        rm -rf /tmp/paquete.zip /tmp/paquete; \
    }; \
    bajar platform-35_r02.zip        0bb560a90a7a2cbd0dd8348224d518b638fe7949 "$ANDROID_SDK_ROOT/platforms/android-35"; \
    bajar build-tools_r35_linux.zip  2cfaa0bbb2336e9ec18ed3ecea84fa2e2af607bc "$ANDROID_SDK_ROOT/build-tools/35.0.0"; \
    bajar android-ndk-r30-linux.zip  5107f898313790e449e87eee2183d9a20602dee9 "$ANDROID_SDK_ROOT/ndk/30.0.16248370"; \
    podar-ndk "$ANDROID_SDK_ROOT/ndk/30.0.16248370"; \
    test -x "$ANDROID_SDK_ROOT/build-tools/35.0.0/apksigner"; \
    test -f "$ANDROID_SDK_ROOT/platforms/android-35/android.jar"; \
    test -x "$ANDROID_SDK_ROOT/ndk/30.0.16248370/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
