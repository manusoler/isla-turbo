#!/usr/bin/env bash
# Compilación local sin dependencias de red ni proyectos de terceros.
set -euo pipefail
source "$(dirname "$0")/env.sh"
JAR="$SDK/platforms/android-35/android.jar"
A=build/android
RES=juego/android/res
OUT=IslaTurbo.apk
mkdir -p "$A" "$A/out" "$A/dex" "$A/classes" "$A/native"
for file in "$JAR" "$BT/aapt2" "$TOOLCHAIN/bin/clang++"; do
    [[ -e "$file" ]] || { echo "Falta $file" >&2; exit 1; }
done
build_native() {
    local abi="$1" cc="$2"
    local dir="$A/native/$abi"
    mkdir -p "$dir"
    local obj=()
    for src in juego/motor/*.cpp juego/motor/letras.S; do
        local o="$dir/$(basename "$src").o"
        obj+=("$o")
        if [[ ! -f "$o" || "$src" -nt "$o" ]] ||
           [[ -n "$(find juego/motor juego/datos -type f \( -name '*.h' -o -name '*.z' \) -newer "$o" -print -quit)" ]]; then
            "$TOOLCHAIN/bin/${cc}23-clang++" -std=c++17 -O3 -fPIC -ffunction-sections -fdata-sections -fvisibility=hidden -fvisibility-inlines-hidden -fno-exceptions -fno-rtti -DNDEBUG -Wall -Wextra -c "$src" -o "$o"
        fi
    done
    "$TOOLCHAIN/bin/${cc}23-clang++" -shared -static-libstdc++ -Wl,-soname,libisla.so -Wl,--gc-sections,-z,defs,-z,relro,-z,now,-z,max-page-size=16384,--exclude-libs,ALL -Wl,--build-id=sha1 "${obj[@]}" -landroid -llog -lGLESv3 -lz -o "$dir/completo.so"
    "$TOOLCHAIN/bin/llvm-strip" --strip-unneeded "$dir/completo.so" -o "$dir/libisla.so"
    echo "Motor listo ($abi)"
}
tasks=()
for spec in arm64-v8a:aarch64-linux-android armeabi-v7a:armv7a-linux-androideabi x86_64:x86_64-linux-android x86:i686-linux-android; do
    build_native "${spec%:*}" "${spec#*:}" &
    tasks+=("$!")
    # ISLA_SERIE=1 compila las arquitecturas de una en una (máquinas con poca memoria).
    if [[ -n "${ISLA_SERIE:-}" ]]; then wait "$!" || exit 1; fi
done
"$BT/aapt2" compile --dir "$RES" -o "$A/resources.zip"
"$BT/aapt2" link -I "$JAR" --manifest juego/android/AndroidManifest.xml --min-sdk-version 23 --target-sdk-version 35 -o "$A/resources.apk" "$A/resources.zip"
find "$A/classes" -name "*.class" -type f -delete
javac --release 8 -Xlint:-options -encoding UTF-8 -cp "$JAR" -d "$A/classes" juego/android/es/islaturbo/juego/*.java
"$BT/d8" --min-api 23 --release --lib "$JAR" --output "$A/dex" "$A/classes"/es/islaturbo/juego/*.class
ok=0
for task in "${tasks[@]}"; do wait "$task" || ok=1; done
if [[ $ok != 0 ]]; then exit 1; fi
python3 - "$A" <<'PY'
from pathlib import Path
import zipfile,sys
base=Path(sys.argv[1])
with zipfile.ZipFile(base/'resources.apk') as res,zipfile.ZipFile(base/'out/bundle.apk','w') as archive:
    for obj in res.infolist():
        archive.writestr(obj,res.read(obj))
    archive.write(base/'dex/classes.dex','classes.dex',zipfile.ZIP_DEFLATED)
    for so in sorted((base/'native').glob('*/libisla.so')):
        archive.write(so,'lib/'+so.parent.name+'/libisla.so',zipfile.ZIP_STORED)
PY
"$BT/zipalign" -P 16 -f 4 "$A/out/bundle.apk" "$A/out/aligned.apk"
(
    umask 077
    dir="${ISLA_FIRMA:-.firma}"
    mkdir -p "$dir"
    if [[ ! -e "$dir/isla.p12" && ! -e "$dir/clave" ]]; then
        python3 -c 'import secrets; print(secrets.token_hex(32))' > "$dir/clave"
        keytool -genkeypair -alias isla -keyalg RSA -keysize 3072 -validity 12000 -storetype PKCS12 \
            -keystore "$dir/isla.p12" -storepass:file "$dir/clave" -dname "CN=Isla Turbo, O=Isla Turbo"
    fi
    "$BT/apksigner" sign --ks "$dir/isla.p12" --ks-key-alias isla --ks-pass file:"$dir/clave" \
      --v1-signing-enabled true --v2-signing-enabled true --v3-signing-enabled true --v4-signing-enabled false \
      --out "$A/out/signed.apk" "$A/out/aligned.apk"
)
"$BT/apksigner" verify --verbose "$A/out/signed.apk"
"$BT/zipalign" -c -P 16 4 "$A/out/signed.apk"
install -m 0644 "$A/out/signed.apk" "$A/out/publish.apk"
mv -f "$A/out/publish.apk" "$OUT"
sha256sum "$OUT" > "$A/sha256.txt"
ls -lh "$OUT"
