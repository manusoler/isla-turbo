#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"
mkdir -p build/host/san
FLAGS="-std=c++17 -O1 -g1 -fno-omit-frame-pointer -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all -D_GLIBCXX_ASSERTIONS -Wall -Wextra -Ijuego/motor -Ibuild/host/include -Ijuego/tests"
pids=()
objects=()
for f in juego/motor/*.cpp juego/tests/prueba.cpp; do
    if [[ $f = */android.cpp ]];then continue;fi
    obj="build/host/san/$(basename "$f").o"
    objects+=("$obj")
    g++ $FLAGS -c "$f" -o "$obj" &
    pids+=("$!")
    if (( ${#pids[@]} >= 3 )); then
        wait "${pids[0]}"
        pids=("${pids[@]:1}")
    fi
done
for id in "${pids[@]}";do wait "$id"; done
g++ $FLAGS "${objects[@]}" juego/motor/letras.S -l:libEGL.so.1 -l:libGLESv2.so.2 -lz -lpng -o build/host/san/check
build/host/san/check
