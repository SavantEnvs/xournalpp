#!/usr/bin/env bash
# mayhem/test.sh — run upstream's gtest unit suite (test-units, built by mayhem/build.sh with normal
# flags). It asserts known values: LoadHandler reads test/files/load/*.xopp and checks page/layer/
# stroke/text contents, ObjectIOStream round-trips, palette parsing, preview extraction, etc.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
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

RUNNER="$SRC/mayhem/build-tests/test/test-units"
if [ ! -x "$RUNNER" ]; then
  echo "test runner $RUNNER missing — mayhem/build.sh should have built it" >&2
  emit_ctrf gtest 0 1
  exit 1
fi

XML="$(mktemp "${TMPDIR:-/tmp}/xopp-gtest-XXXXXX.xml")"
rm -f "$XML"
( cd "$SRC/mayhem/build-tests/test" && "$RUNNER" --gtest_output="xml:$XML" ); rc=$?

if [ ! -s "$XML" ]; then
  echo "gtest wrote no report (exit $rc)" >&2
  emit_ctrf gtest 0 1
  exit 1
fi
# Count <testcase> results from the gtest XML report.
total=$(grep -c '<testcase ' "$XML" || true)
failed=$(grep -c '<failure' "$XML" || true)
skipped=$(grep -c '<skipped' "$XML" || true)
passed=$(( total - failed - skipped ))
rm -f "$XML"
if [ "$total" -eq 0 ]; then failed=1; passed=0; fi
if [ "$rc" -ne 0 ] && [ "$failed" -eq 0 ]; then failed=1; fi
emit_ctrf gtest "$passed" "$failed" "$skipped"
