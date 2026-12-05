#!/bin/bash
# Task 5.5a check (Classic style, --wm): the Rows button sets track heights and Lock Track Heights blocks it.
# Menu rows (absolute, --wm): 1 row y 136, 2 rows y 153, Lock y 295 (Rows button 1075,127).
# Four runs on the fixture, each ends with Ctrl+S (the MCP session_save does not write the track GUI state);
# the track heights are the rtav <route> height attributes in the saved .ardour file (Audio 1 = 488, MIDI 1 = 88).
# A route with no rtav entry reads -1 (never changed).
#   base:   no change
#   one:    Rows -> 1 row
#   two:    Rows -> 2 rows
#   locked: Rows -> Lock Track Heights, then Rows -> 2 rows
# Checks: two == 2 * one (for both tracks) and locked == base, and two != base. Exit 0 when all pass.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
RUN=$(mktemp -d "${TMPDIR:-/tmp}/arbase-5-5a.XXXXXX")
trap 'rm -rf "$RUN"' EXIT

run_case () { # $1 = name, $2 = the menu steps (lines of actions)
	local n=$1 steps=$2
	printf 'wait 2\n%s\nwait 1\nfocus\nkey ctrl+s\nwait 3\n' "$steps" > "$RUN/$n.txt"
	timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase \
		--actions "$RUN/$n.txt" --prefix "$n" --out "$RUN/$n" >"$RUN/$n.log" 2>&1
	python3 - "$RUN/$n/work/fixture/fixture.ardour" <<'PY'
import re, sys
t = open(sys.argv[1], encoding="utf-8").read()
h = {}
for route in ("488", "88"):
    m = re.search(r'<Object id="rtav %s" height="(\d+)"' % route, t)
    h[route] = int(m.group(1)) if m else -1
print("%d %d" % (h["488"], h["88"]))
PY
}

ROWS='click 1075 127
wait 1'
base=$(run_case base "")
one=$(run_case one "$ROWS
click 1100 136")
two=$(run_case two "$ROWS
click 1100 153")
locked=$(run_case locked "$ROWS
click 1100 295
wait 1
$ROWS
click 1100 153")
echo "heights (Audio 1, MIDI 1): base=$base one=$one two=$two locked=$locked"
python3 - "$base" "$one" "$two" "$locked" <<'PY'
import sys
b, o, t, l = [tuple(map(int, s.split())) for s in sys.argv[1:5]]
ok = True
def check(cond, what):
    global ok
    print(("PASS " if cond else "FAIL ") + what); ok = ok and cond
check(t == (2 * o[0], 2 * o[1]), "two rows is twice one row (Audio 1 %d -> %d, MIDI 1 %d -> %d)" % (o[0], t[0], o[1], t[1]))
check(t != b, "two rows changes the heights from the base")
check(l == b, "Lock Track Heights keeps the base heights through a row change")
sys.exit(0 if ok else 1)
PY
