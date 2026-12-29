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
echo "== no function past what the FM-1's compiler can jump across"
if command -v clang > /dev/null; then
    for f in snail look; do
        clang --target=armv7m-none-eabi -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -O2 -ffreestanding -nostdlibinc -Wno-everything -Ibase/include -c app/dsp/$f.c -o /tmp/sn_$f.o || { echo "FAIL: $f won't build for a small chip"; fail=1; }
        python3 - /tmp/sn_$f.o <<'PY' || fail=1
import subprocess, sys
r = [l.split() for l in subprocess.run(["nm", "-S", sys.argv[1]], capture_output=True, text=True).stdout.splitlines()]
n, name = max((int(p[1], 16), p[3]) for p in r if len(p) == 4 and p[2] in "tT")
print(f"the biggest: {name}, {n} bytes")
# (v1.1's block() was 146 KB here and built; 2.0's, 172 KB, didn't: "imm out of range")
sys.exit("FAIL: too long a function: make a part of it OWN_FN" if n > 90000 else 0)
PY
    done
fi
if command -v clang > /dev/null; then
    for f in app/dsp/*.c; do
        clang -ffreestanding -nostdlibinc -fsyntax-only -Wno-everything -Ibase/include "$f" || { echo "FAIL: $f won't build freestanding"; fail=1; }
    done
fi
# the FM-1's memory, as its build counts it (tools/build.py keeps 8192 bytes of the pool spare: v0.6 was refused for 244).
# The rest of the firmware's share is v0.6's own build's figure less these three files'
python3 - <<'PY' || fail=1
import subprocess, sys
pool = ram = 0
for f in ("snail", "look", "trip"):
    o = f"/tmp/snails_{f}.o"
    subprocess.run(["cc", "-O2", "-w", "-ffreestanding", "-Ibase/include", "-c", f"app/dsp/{f}.c", "-o", o], check=True)
    for ln in subprocess.run(["size", "-A", o], capture_output=True, text=True).stdout.splitlines():
        w = ln.split()
        if w and w[0].startswith(".pool"): pool += int(w[1])
        if w and (w[0].startswith(".bss") or w[0].startswith(".data")): ram += int(w[1])
pool += 41544 - 8160          # (the words over the picture are faded a third at a time now)
ram += 18752
print(f"memory, estimated: pool {pool} of 344064 (8192 kept spare), RAM {ram} of 98304")
if pool > 344064 - 8192 or ram > 98304 - 1024:
    print("FAIL: it won't fit the FM-1")
    sys.exit(1)
PY
echo "== the sound engine"
cc -O2 -std=gnu11 -ffp-contract=off -DSNAIL_TOOL -Ibase/include -o tests/dsp_test tests/dsp_test.c app/dsp/trip.c -lm
tests/dsp_test || fail=1
echo "== the pictures, one into another"
cc -O1 -g -std=gnu11 -ffp-contract=off -fsanitize=address,undefined -fno-sanitize=shift -fno-sanitize-recover=undefined -DSNAIL_TOOL -Ibase/include -o tests/film_test tests/film_test.c app/dsp/snail.c app/dsp/trip.c -lm
tests/film_test || fail=1
for t in app/tests/*.txt; do
    echo "== $t"
    log="$out/$(basename "$t" .txt).log"
    rc=0; app/build/host/snails_host "$t" "$out" > "$log" 2>&1 || rc=$?
    if [ "$rc" -gt 1 ]; then echo "FAIL: $t crashed (exit $rc)"; fail=1; fi
    grep -v "^  ok" "$log" || true
    if grep -q FAIL "$log"; then fail=1; fi
done
exit $fail
