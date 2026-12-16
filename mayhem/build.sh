#!/usr/bin/env bash
#
# mayhem/build.sh — build brutal's host libraries (libbrutal.a) instrumented, the libFuzzer harnesses
# in mayhem/harnesses/ (+ a -standalone reproducer each), and upstream's unit test runner
# (sources/utils/test) with the project's normal flags for mayhem/test.sh.
#
# Everything lands under bin/ (gitignored upstream), so `git clean -ffdX` resets the tree and this
# script rebuilds it; re-running on a built tree is an incremental make. No network is used.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

SRC="${SRC:-/mayhem}"
cd "$SRC"

FUZZ_LIB_DIR=bin/mayhem-fuzz/lib      # instrumented host libraries
OUT=bin/mayhem-fuzz                   # fuzz + standalone binaries
TEST_DIR=bin/devel/x86_64-host-llvm   # upstream's default host build dir (normal flags)

# 1) Upstream's unit test runner with the project's NORMAL flags (CONFIG=devel → -Og). HOST_CC is
#    overridden only to reach the compiler by name ($CC) instead of the clang-17 the makefile probes.
make -j"$MAYHEM_JOBS" HOST_CC="$CC $COVERAGE_FLAGS" "$TEST_DIR/test"

# 2) The same host libraries instrumented for fuzzing: ASan+UBSan, SanitizerCoverage, DWARF 3.
#    UBSan's `function` check is relaxed (only that one): brutal's I/O, allocator and block-device
#    interfaces are vtables of functions taking a typed `self`, stored as `void *self` function
#    pointers (e.g. heap_alloc_resize via Alloc, io_window_write_impl via IoWriter), so the check fires
#    on every input before any parsing happens. ASan and the rest of UBSan stay on and halting.
[ -z "$SANITIZER_FLAGS" ] || SANITIZER_FLAGS="$SANITIZER_FLAGS -fno-sanitize=function"
FUZZ_CC="$CC $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
make -j"$MAYHEM_JOBS" BINDIR_HOST="$FUZZ_LIB_DIR" HOST_CC="$FUZZ_CC" "$FUZZ_LIB_DIR/libbrutal.a"

# 3) Harnesses, linked twice: libFuzzer binary + run-once standalone reproducer.
INCS=(-std=gnu2x -Isources/libs -Isources/libs/hw -Isources -Ibin/generated -Ibin/generated/headers)
# brutal-ui headers (fuzz_ui_layout) pull in SDL's headers, as upstream's HOST_CFLAGS do.
read -r -a SDL_CFLAGS <<< "$(pkg-config sdl2 --cflags)"
INCS+=("${SDL_CFLAGS[@]}")
mkdir -p "$OUT/obj"
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.c -o "$OUT/obj/lsan_off.o"
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/obj/standalone_main.o"

for h in mayhem/harnesses/fuzz_*.c; do
  name=$(basename "$h" .c)
  # shellcheck disable=SC2086
  $CC $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS "${INCS[@]}" -c "$h" -o "$OUT/obj/$name.o"
  # shellcheck disable=SC2086
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$OUT/obj/$name.o" "$OUT/obj/lsan_off.o" \
      "$FUZZ_LIB_DIR/libbrutal.a" -lm -o "$OUT/$name"
  # shellcheck disable=SC2086
  $CC $SANITIZER_FLAGS $DEBUG_FLAGS "$OUT/obj/standalone_main.o" "$OUT/obj/$name.o" "$OUT/obj/lsan_off.o" \
      "$FUZZ_LIB_DIR/libbrutal.a" -lm -o "$OUT/$name-standalone"
done

ls -l "$OUT"/fuzz_* "$TEST_DIR/test"
