#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Snails' checks: the sound engine by itself, then the whole firmware in the simulator. Any FAIL line or warning fails the run.
set -e
cd "$(dirname "$0")/.."
out=app/build/host/shots
mkdir -p "$out"
fail=0
./build.sh --host > "$out/build.log" 2>&1 || { cat "$out/build.log"; exit 1; }
if grep -E "^[^ ]*app/[^ ]*: warning:" "$out/build.log"; then echo "FAIL: warnings in the app's code"; fail=1; fi
cc -O2 -std=gnu11 -Wall -Wextra -Wshadow -Wdouble-promotion -Werror -ffp-contract=off -DSNAIL_TOOL -Ibase/include \
    -c app/dsp/snail.c -o /dev/null && cc -O2 -std=gnu11 -Wall -Wextra -Wshadow -Wdouble-promotion -Werror -DSNAIL_TOOL \
    -Ibase/include -c app/dsp/look.c -o /dev/null || { echo "FAIL: warnings in the sound or the picture"; fail=1; }
# the device's compiler is freestanding: no size_t, no memmove, no stdio
if grep -nE "\bsize_t\b|\bmemmove *\(|\b(printf|fprintf|sprintf|snprintf) *\(|#include <(stdio|stdlib|math)\.h>" app/app.c app/dsp/*.c app/dsp/*.h; then
    echo "FAIL: the app uses something the FM-1's compiler doesn't have"; fail=1
fi
# the device build's own source rules (base/tools/build.py): no number like a hardware register's address, no volatile
# pointer cast, no inline asm but the one barrier it allows, spelled its way
python3 - <<'PY' || fail=1
import re, sys, pathlib
src = pathlib.Path("base/tools/build.py").read_text()
RULES = {n: eval(re.search(n + r' = (re\.compile\(.*?\))\n', src, re.S).group(1)) for n in ("MMIO_LIT", "MMIO_CAST", "MMIO_ASM")}
bad = 0
for f in sorted(pathlib.Path("app").rglob("*.[ch]")):
    if "build" in f.parts or "tools" in f.parts: continue
    s = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), f.read_text(), flags=re.S)
    for no, ln in enumerate(s.splitlines(), 1):
        for name, rule in RULES.items():
            m = rule.search(ln)
            if m: print(f"FAIL: {f}:{no}: {m.group(0)!r} breaks the FM-1 build's rule {name}"); bad = 1
sys.exit(bad)
PY
if command -v clang > /dev/null; then
    for f in app/dsp/*.c; do
        clang -ffreestanding -nostdlibinc -fsyntax-only -Wno-everything -Ibase/include "$f" || { echo "FAIL: $f won't build freestanding"; fail=1; }
    done
fi
echo "== the sound engine"
cc -O2 -std=gnu11 -ffp-contract=off -DSNAIL_TOOL -Ibase/include -o tests/dsp_test tests/dsp_test.c app/dsp/trip.c -lm
tests/dsp_test || fail=1
for t in app/tests/*.txt; do
    echo "== $t"
    log="$out/$(basename "$t" .txt).log"
    rc=0; app/build/host/snails_host "$t" "$out" > "$log" 2>&1 || rc=$?
    if [ "$rc" -gt 1 ]; then echo "FAIL: $t crashed (exit $rc)"; fail=1; fi
    grep -v "^  ok" "$log" || true
    if grep -q FAIL "$log"; then fail=1; fi
done
exit $fail
