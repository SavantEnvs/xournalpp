#!/usr/bin/env bash
# mayhem/build.sh — build xournalpp's fuzz harnesses and its unit-test suite.
# 1) xournalpp-core + util static libs with $SANITIZER_FLAGS + libFuzzer coverage (mayhem/build-fuzz)
# 2) each harness in mayhem/harnesses linked twice: libFuzzer -> /mayhem/<name>, run-once -> <name>-standalone
# 3) upstream's gtest unit suite (test-units) with normal flags (mayhem/build-tests)
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export CC CXX
cd "$SRC"

# Options shared by both builds: optional features off (audio, qpdf, lua plugins, sourceview);
# cpptrace off because upstream FetchContents it from GitHub (the build must run offline).
COMMON_OPTS=(-G Ninja -DENABLE_CPPTRACE=OFF -DENABLE_AUDIO=OFF -DENABLE_QPDF=OFF -DENABLE_PLUGINS=OFF
             -DENABLE_GTK_SOURCEVIEW=OFF -DHAVE_FLOAT_FROM_CHARS=1)

# The std::from_chars(double) configure probe fails in this image although libstdc++ 14 has it;
# preset its result (HAVE_FLOAT_FROM_CHARS=1) rather than switching the parser to g_ascii_strtod.
# 1) sanitized libraries.
FUZZ_CFLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link"
cmake -S . -B mayhem/build-fuzz "${COMMON_OPTS[@]}" -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_C_FLAGS="$FUZZ_CFLAGS" -DCMAKE_CXX_FLAGS="$FUZZ_CFLAGS" \
  -DCMAKE_C_FLAGS_RELWITHDEBINFO="-O1 $DEBUG_FLAGS" -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O1 $DEBUG_FLAGS"
cmake --build mayhem/build-fuzz -j"$MAYHEM_JOBS" --target xournalpp-core util

# 2) harnesses
PKGS="gtk+-3.0 poppler-glib libxml-2.0 libzip librsvg-2.0 zlib"
INC=(-I"$SRC/src/core" -I"$SRC/src/util/include" -I"$SRC/mayhem/build-fuzz/src")
LIBS=("$SRC/mayhem/build-fuzz/src/core/libxournalpp-core.a" "$SRC/mayhem/build-fuzz/src/util/libutil.a")
# shellcheck disable=SC2086
SYSLIBS=($(pkg-config --libs $PKGS) -lX11 -lXi -lXext -lpthread)
# shellcheck disable=SC2086
CXXF=(-std=c++20 $SANITIZER_FLAGS $DEBUG_FLAGS -O1 $(pkg-config --cflags $PKGS))
O=mayhem/build-fuzz/harness-obj
mkdir -p "$O"
# shellcheck disable=SC2086
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$O/lsan_off.o"
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$O/standalone_main.o"
for h in mayhem/harnesses/fuzz_*.cpp; do
  n=$(basename "$h" .cpp)
  $CXX "${CXXF[@]}" -fsanitize=fuzzer-no-link "${INC[@]}" -c "$h" -o "$O/$n.o"
  # shellcheck disable=SC2086
  $CXX "${CXXF[@]}" $LIB_FUZZING_ENGINE "$O/$n.o" "$O/lsan_off.o" "${LIBS[@]}" "${SYSLIBS[@]}" -o "/mayhem/$n"
  $CXX "${CXXF[@]}" "$O/$n.o" "$O/standalone_main.o" "$O/lsan_off.o" "${LIBS[@]}" "${SYSLIBS[@]}" \
    -o "/mayhem/$n-standalone"
done

# 3) upstream unit tests, normal flags. Debian's prebuilt libgtest is C++17 and lacks the char8_t
# printers the C++20 tests need, so build googletest from the apt-shipped sources through
# upstream's own DOWNLOAD_GTEST FetchContent, pointed at /usr/src/googletest and kept offline.
cmake -S . -B mayhem/build-tests "${COMMON_OPTS[@]}" -DCMAKE_BUILD_TYPE=RelWithDebInfo -DENABLE_GTEST=ON \
  -DDOWNLOAD_GTEST=ON -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=/usr/src/googletest -DFETCHCONTENT_FULLY_DISCONNECTED=ON \
  -DCMAKE_C_FLAGS="$COVERAGE_FLAGS" -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" \
  -DCMAKE_EXE_LINKER_FLAGS="$COVERAGE_FLAGS"
cmake --build mayhem/build-tests -j"$MAYHEM_JOBS" --target test-units
