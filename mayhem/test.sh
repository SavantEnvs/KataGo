#!/usr/bin/env bash
# mayhem/test.sh — run KataGo's own unit-test suite (`katago runtests`, built by build.sh with normal
# flags), its config tests, and its golden-output suite (`katago runoutputtests`, see below). runtests checks known answers (board/rules/SGF/scoring/book outputs
# against expected text) and aborts on the first failed testAssert; each suite reports "<name> OK" and
# the run ends with "All tests passed". Counts are taken from those lines.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"
: "${SRC:=/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

KATAGO="$SRC/mayhem/build-test/katago"
if [ ! -x "$KATAGO" ]; then
  echo "test.sh: $KATAGO missing — mayhem/build.sh must build it" >&2
  emit_ctrf "katago-runtests" 0 1
  exit 1
fi

out="$(mktemp)"
passed=0
failed=0

# runtests must be run from cpp/ (it reads tests/data and configs relative to it).
(cd "$SRC/cpp" && "$KATAGO" runtests) >"$out" 2>&1
rc=$?
tail -n 5 "$out"
ok_lines=$(grep -c ' OK$' "$out" || true)
if [ "$rc" -eq 0 ] && grep -qx 'All tests passed' "$out" && [ "$ok_lines" -gt 0 ]; then
  passed=$((passed + ok_lines))
else
  echo "runtests FAILED (rc=$rc, OK lines=$ok_lines)" >&2
  passed=$((passed + ok_lines)); failed=$((failed + 1))
fi

# runconfigtests parses every shipped config and prints the resolved search parameters; check a few
# known defaults from cpp/configs come out with their documented values.
(cd "$SRC/cpp" && "$KATAGO" runconfigtests) >"$out" 2>&1
rc=$?
if [ "$rc" -eq 0 ] && grep -qx 'winLossUtilityFactor = 1.0' "$out" && grep -qx 'valueWeightExponent = 0.5' "$out"; then
  passed=$((passed + 1))
else
  echo "runconfigtests FAILED (rc=$rc)" >&2
  failed=$((failed + 1))
fi
# runoutputtests: upstream's golden-output suite (cpp/runoutputtests.sh writes it to the committed
# tests/results/runOutputTests.txt). 14 suites (NN inputs, NN-less search, training-data writing,
# scoring, SGF files, model loading, task parsing, book) that need no real neural net, so the
# dummy-backend binary runs them offline. Output is diffed against the golden; every blank-line-
# separated block of the golden that comes out unchanged counts as one passed test, every block
# the diff touches as one failed test (not every suite prints a header, so blocks, not suites).
# Excluded: the single line "All task parsing tests passed!", printed only under
# #ifdef BUILD_DISTRIBUTED (tests/testconfig.cpp:876); this build has no distributed client
# (it needs OpenSSL/httplib), and upstream's golden was generated with one.
# Not run: cpp/runcmdtests.sh — its GTP/analysis cases search with the real network
# tests/models/g170-*.bin.gz, which the dummy backend cannot evaluate.
golden="$(mktemp)"
grep -vx 'All task parsing tests passed!' "$SRC/cpp/tests/results/runOutputTests.txt" >"$golden"
(cd "$SRC/cpp" && "$KATAGO" runoutputtests) >"$out" 2>/dev/null
rc=$?
bad="$(mktemp)"
diff --unchanged-group-format='' \
     --old-group-format='%df %dl
' --changed-group-format='%df %dl
' --new-group-format='%dE %dM
' "$golden" "$out" >"$bad"
read -r blk_pass blk_fail < <(awk -v rc="$rc" -v badf="$bad" '
  FILENAME == badf { for (i = $1; i <= $2; i++) badline[i] = 1; next }
  /^$/ { inblk = 0; next }
  { if (!inblk) { nb++; inblk = 1 } if (FNR in badline) badblk[nb] = 1 }
  END { nf = 0; for (b in badblk) nf++; if (rc != 0 && nf == 0) nf = 1; print nb - nf, nf }
' "$bad" "$golden")
echo "runoutputtests: rc=$rc, golden blocks passed=$blk_pass failed=$blk_fail"
if [ "$blk_fail" -ne 0 ]; then
  diff "$golden" "$out" | head -n 40 >&2
fi
passed=$((passed + blk_pass)); failed=$((failed + blk_fail))
rm -f "$out" "$golden" "$bad"

emit_ctrf "katago-runtests" "$passed" "$failed"
