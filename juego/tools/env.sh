#!/usr/bin/env bash
# Se puede definir ANDROID_SDK_ROOT, ANDROID_NDK_HOME, BUILD_TOOLS y JAVA_HOME a mano.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "$ROOT"
DEV="$HOME/.cache/mmusic-dev"
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/Android/Sdk}}"
if [[ ! -d "$SDK/ndk" || ! -d "$SDK/build-tools/35.0.0" || ! -f "$SDK/platforms/android-35/android.jar" ]]; then
    if [[ -d "$DEV/sdk/ndk" && -z "${ANDROID_NDK_HOME:-}" ]]; then SDK="$DEV/sdk"; fi
fi
NDK="${ANDROID_NDK_HOME:-$(find "$SDK/ndk" -mindepth 1 -maxdepth 1 -type d | sort -V | tail -1)}"
TOOLCHAIN="$NDK/toolchains/llvm/prebuilt/linux-x86_64"
BT="${BUILD_TOOLS:-$SDK/build-tools/35.0.0}"
if [[ -z "${JAVA_HOME:-}" && -d "$DEV/jdk21" ]]; then export JAVA_HOME="$DEV/jdk21"; fi
if [[ -n "${JAVA_HOME:-}" ]]; then export PATH="$JAVA_HOME/bin:$PATH"; fi
mkdir -p build/host/include
for folder in EGL GLES3 KHR; do
  ln -sfn "$TOOLCHAIN/sysroot/usr/include/$folder" "build/host/include/$folder"
done
