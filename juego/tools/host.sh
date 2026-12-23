#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"
target="${1:-prueba}"
test="juego/tests/$target.cpp"
if [[ ! -f "$test" ]]; then test="build/host/$target.cpp"; fi
objects=()
tasks=()
extra=()
if [[ "$target" == "entrada" ]]; then
    jdk="${JAVA_HOME:-$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")}"
    extra+=("-I$jdk/include" "-I$jdk/include/linux")
fi
for file in juego/motor/*.cpp "$test"; do
    [[ "$file" == */android.cpp ]] && continue
    obj="build/host/$(basename "$(dirname "$file")")-$(basename "$file").o"
    objects+=("$obj")
    if [[ ! -f "$obj" || "$file" -nt "$obj" || ("$file" == */entrada.cpp && juego/motor/android.cpp -nt "$obj") ]] ||
       [[ -n "$(find juego/motor juego/datos juego/tests -name '*.h' -newer "$obj" -print -quit)" ]]; then
        g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -g -Ijuego/motor -Ibuild/host/include -Ijuego/tests "${extra[@]}" -c "$file" -o "$obj" &
        tasks+=("$!")
        # ISLA_SERIE=1 compila los ficheros de uno en uno (máquinas con poca memoria).
        if [[ -n "${ISLA_SERIE:-}" ]]; then wait "$!" || exit 1; fi
    fi
done
failed=0
for job in "${tasks[@]}"; do wait "$job" || failed=1; done
if [[ $failed != 0 ]]; then exit 1; fi
g++ -o "build/host/$target" "${objects[@]}" juego/motor/letras.S -l:libEGL.so.1 -l:libGLESv2.so.2 -lpng -lz -pthread
