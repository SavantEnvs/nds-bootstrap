#!/usr/bin/env bash
#
# mayhem/test.sh — RUN this repo's OWN functional test suite (already built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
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

# nds-bootstrap ships no tests (it is DS firmware), so this suite is known-answer
# checks over the host-built parsers the fuzz targets cover, run through the
# drivers mayhem/build.sh built with normal flags: the FAT driver must return
# BOOT.NDS's exact bytes from a FAT12 image, LZX/LZSS must decode/encode to known
# bytes, NitroFS must list and read a ROM's files, the INI parser must fetch and
# write back known values.
M="$SRC/mayhem"; D="$M/testdata"
for b in selftest selftest_ini lzss_test; do
  [ -x "$M/$b" ] || { echo "missing $M/$b (build.sh did not build it)" >&2; emit_ctrf nds-bootstrap-kat 0 1; exit 1; }
done
W="$(mktemp -d "${TMPDIR:-/tmp}/ndsb-test.XXXXXX")"; trap 'rm -rf "$W"' EXIT
pass=0; fail=0
check() { # check <name> <command...>; the command returns 0 iff the answer is right
  local name="$1"; shift
  if "$@"; then echo "PASS $name"; pass=$((pass+1)); else echo "FAIL $name"; fail=$((fail+1)); fi
}
fat_full()   { "$M/selftest" fat "$D/fat12.img" BOOT.NDS 0 3000 | head -c 3000 | cmp -s - "$D/BOOT.NDS"; }
fat_offset() { cmp -s <("$M/selftest" fat "$D/fat12.img" BOOT.NDS 2900 100 | head -c 100) <(tail -c +2901 "$D/BOOT.NDS" | head -c 100); }
fat_mid()    { cmp -s <("$M/selftest" fat "$D/fat12.img" BOOT.NDS 513 1024 | head -c 1024) <(tail -c +514 "$D/BOOT.NDS" | head -c 1024); }
lzx_lz11()   { [ "$("$M/selftest" lzx "$D/lz11.bin")" = "ABCABCABCABCABCABCXYZ" ]; }
nitro_list() { "$M/selftest" nitro "$D/subdir.nds" | cmp -s - "$D/subdir.expected"; }
ini_fetch()  { "$M/selftest_ini" "$D/nds-bootstrap.ini" "$W/out.ini" NDS-BOOTSTRAP NDS_PATH NDS-BOOTSTRAP LANGUAGE X Y \
                 | cmp -s - "$D/ini.expected" && cmp -s "$W/out.ini" "$D/ini_flushed.expected"; }
lzss_encode() { cp "$D/nds-bootstrap.ini" "$W/x" && "$M/lzss_test" -evn "$W/x" >/dev/null \
                 && [ "$(sha256sum < "$W/x" | cut -d' ' -f1)" = e9011e8d21d758728f3b8f22f8ba8fa07b97123a9d7b501428437689a425e8ed ]; }
lzss_roundtrip() { cp "$D/nds-bootstrap.ini" "$W/y" && "$M/lzss_test" -ewo "$W/y" >/dev/null && ! cmp -s "$W/y" "$D/nds-bootstrap.ini" \
                 && "$M/lzss_test" -d "$W/y" >/dev/null && cmp -s "$W/y" "$D/nds-bootstrap.ini"; }
check fat_full fat_full
check fat_offset fat_offset
check fat_mid fat_mid
check lzx_lz11 lzx_lz11
check nitro_list nitro_list
check ini_fetch ini_fetch
check lzss_encode lzss_encode
check lzss_roundtrip lzss_roundtrip
emit_ctrf nds-bootstrap-kat "$pass" "$fail"
