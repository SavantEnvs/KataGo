#!/usr/bin/env bash
# mayhem/build.sh — KataGo fuzz harnesses + the upstream test binary.
#
# 1) Sanitized + SanCov build of the upstream `katago` CMake target (Eigen CPU backend, so the
#    gtp/analysis harnesses can evaluate the bundled 9 KB test model). CMake has no library target, so
#    the harnesses link the target's object files (main.cpp.o with main() renamed).
# 2) Each harness in mayhem/harnesses/ linked twice: libFuzzer binary and -standalone reproducer,
#    into mayhem/bin/.
# 3) A separate normal-flags build of `katago` (dummy NN backend) for mayhem/test.sh.
# Air-gapped: zlib and Eigen come from apt, everything else is vendored in cpp/external;
# KATAGO_AUTO_FETCH_DEPS=OFF keeps CMake away from vcpkg/network. Re-runnable: incremental CMake.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
M="$SRC/mayhem"
FUZZ_BUILD="$M/build-fuzz"
TEST_BUILD="$M/build-test"
BIN="$M/bin"
mkdir -p "$BIN"

COMMON_CMAKE=(-DNO_GIT_REVISION=1 -DKATAGO_AUTO_FETCH_DEPS=OFF)

# 1) Sanitized project build. RelWithDebInfo appends "-g -O2"; -g keeps the -gdwarf-3 version.
FUZZ_CXXFLAGS="$SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS"
cmake -S "$SRC/cpp" -B "$FUZZ_BUILD" "${COMMON_CMAKE[@]}" \
  -DUSE_BACKEND=EIGEN -DEIGEN3_INCLUDE_DIRS=/usr/include/eigen3 \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_CXX_FLAGS="$FUZZ_CXXFLAGS" -DCMAKE_C_FLAGS="$FUZZ_CXXFLAGS"
cmake --build "$FUZZ_BUILD" -j"$MAYHEM_JOBS" --target katago

mapfile -t OBJS < <(find "$FUZZ_BUILD/CMakeFiles/katago.dir" -name '*.o' ! -name 'main.cpp.o' | LC_ALL=C sort)
# main.cpp also defines Version::* used everywhere: keep it, with its main() renamed.
objcopy --redefine-sym main=katago_upstream_main \
  "$FUZZ_BUILD/CMakeFiles/katago.dir/main.cpp.o" "$FUZZ_BUILD/main_renamed.o"
OBJS+=("$FUZZ_BUILD/main_renamed.o")
LIBS=(-lz -pthread)

$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$M/lsan_off.cc" -o "$FUZZ_BUILD/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$FUZZ_BUILD/standalone_main.o"

# Compile harnesses with exactly the defines/includes/std the katago target uses (layout must match).
FLAGS_MAKE="$FUZZ_BUILD/CMakeFiles/katago.dir/flags.make"
read -r -a HARNESS_CXXFLAGS <<<"$(sed -n 's/^CXX_DEFINES = //p; s/^CXX_INCLUDES = //p' "$FLAGS_MAKE" | tr '\n' ' ') $(sed -n 's/^CXX_FLAGS = //p' "$FLAGS_MAKE" | grep -o -- '-std=[^ ]*' || true)"
for h in "$M"/harnesses/fuzz_*.cpp; do
  name="$(basename "$h" .cpp)"
  EXTRA_LDFLAGS=()
  # fuzz_analysis.cpp explains this: an exception escaping the analysis request loop ends the loop
  # instead of sleeping 5 s and std::terminate()-ing, so the target can fuzz past malformed queries.
  if [ "$name" = fuzz_analysis ]; then
    EXTRA_LDFLAGS=(-Wl,--wrap=_ZN6Logger17logThreadUncaughtERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEEPS_RKSt8functionIFvvEE)
  fi
  $CXX $SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS -O1 "${HARNESS_CXXFLAGS[@]}" \
    -c "$h" -o "$FUZZ_BUILD/$name.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$FUZZ_BUILD/$name.o" "${OBJS[@]}" \
    "$FUZZ_BUILD/lsan_off.o" "${LIBS[@]}" ${EXTRA_LDFLAGS[@]+"${EXTRA_LDFLAGS[@]}"} -o "$BIN/$name"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$FUZZ_BUILD/$name.o" "$FUZZ_BUILD/standalone_main.o" "${OBJS[@]}" \
    "$FUZZ_BUILD/lsan_off.o" "${LIBS[@]}" ${EXTRA_LDFLAGS[@]+"${EXTRA_LDFLAGS[@]}"} -o "$BIN/$name-standalone"
done

# 3) Test build: upstream's own flags (no sanitizers), dummy NN backend; `katago runtests` and
#    `katago runconfigtests` need no neural net.
cmake -S "$SRC/cpp" -B "$TEST_BUILD" "${COMMON_CMAKE[@]}" -DUSE_BACKEND= \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_CXX_FLAGS="$COVERAGE_FLAGS" -DCMAKE_C_FLAGS="$COVERAGE_FLAGS"
cmake --build "$TEST_BUILD" -j"$MAYHEM_JOBS" --target katago
