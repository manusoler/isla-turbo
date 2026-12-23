#!/bin/sh
# Deja del NDK solo lo que usa la compilación: clang, lld, strip/readelf, sus bibliotecas y el sysroot.
set -eu
ndk="$1"; t="$ndk/toolchains/llvm/prebuilt/linux-x86_64"
rm -rf "$ndk"/simpleperf "$ndk"/shader-tools "$ndk"/sources "$ndk"/prebuilt "$ndk"/build \
       "$ndk"/python-packages "$ndk"/wrap.sh "$t"/python3 "$t"/musl "$t"/share \
       "$t"/lib/liblldb.so* "$t"/lib/libclang.so* "$t"/lib/libclang-cpp.so* "$t"/lib/LLVMPolly.so "$t"/lib/x86_64-w64-windows-gnu \
       "$t"/lib/python3* "$t"/sysroot/usr/lib/riscv64-linux-android
find "$t/bin" -mindepth 1 -maxdepth 1 \
     ! -name 'clang' ! -name 'clang++' ! -name 'clang-[0-9]*' ! -name '*-clang' ! -name '*-clang++' \
     ! -name 'lld' ! -name 'ld.lld' ! -name 'ld' ! -name 'llvm-strip' ! -name 'llvm-objcopy' \
     ! -name 'llvm-readelf' ! -name 'llvm-readobj' ! -name 'llvm-ar' -exec rm -rf {} +
# Del runtime de clang, fuera sanitizadores, perfilado y fuzzing.
find "$t/lib/clang" \( -name '*asan*' -o -name '*tsan*' -o -name '*ubsan*' -o -name '*hwasan*' -o -name '*msan*' \
     -o -name '*fuzzer*' -o -name '*profile*' -o -name '*scudo*' -o -name '*xray*' -o -name '*memtag*' \
     -o -name '*riscv64*' -o -name '*musl*' -o -name '*lsan*' -o -name '*rtsan*' -o -name '*tysan*' \) -exec rm -rf {} +
