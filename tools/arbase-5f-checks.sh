#!/bin/bash
# Task 5.5f check (Classic style, --wm): the volume handle at the top centre of tone-440 (Audio 1) sets the
# region gain with one undoable command. Drag it up 40 px (louder), save (Ctrl+S), read the region's scale-amplitude
# from the .ardour file; then Ctrl+Z, save, read again. Exit 0 when the gain rises above 1 and Ctrl+Z restores 1.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$HOME/.cache/arbase-checks"
RUN=$(mktemp -d "${TMPDIR:-$HOME/.cache/arbase-checks}/arbase-5f.XXXXXX")  # not /tmp: a save under /tmp was cut short
trap 'rm -rf "$RUN"' EXIT
gain_of () { # $1 = run dir
	python3 - "$1/work/fixture/fixture.ardour" <<'PY'
import re, sys
t = open(sys.argv[1], encoding="utf-8").read()
m = re.search(r'<Region [^>]*name="tone-440"[^>]*scale-amplitude="([^"]+)"', t) or re.search(r'<Region [^>]*scale-amplitude="([^"]+)"[^>]*name="tone-440"', t)
print(m.group(1) if m else "none")
PY
}
printf 'wait 2\nmove 751 438\nwait 1\ndrag 751 438 751 398\nwait 2\nfocus\nkey ctrl+s\nwait 8\n' > "$RUN/d.txt"
timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase --actions "$RUN/d.txt" --prefix d --out "$RUN/d" >"$RUN/d.log" 2>&1
after_drag=$(gain_of "$RUN/d")
printf 'wait 2\nmove 751 438\nwait 1\ndrag 751 438 751 398\nwait 2\nclick 1300 300\nwait 1\nkey ctrl+z\nwait 2\nfocus\nkey ctrl+s\nwait 15\n' > "$RUN/u.txt"
timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase --actions "$RUN/u.txt" --prefix u --out "$RUN/u" >"$RUN/u.log" 2>&1
after_undo=$(gain_of "$RUN/u")
echo "scale-amplitude: after drag=$after_drag after drag+undo=$after_undo"
python3 - "$after_drag" "$after_undo" <<'PY'
import sys
d, u = sys.argv[1], sys.argv[2]
try:
    ok = float(d) > 1.0 and abs(float(u) - 1.0) < 1e-3
except ValueError:
    ok = False
print(("PASS" if ok else "FAIL") + " the volume drag raises the gain and undo restores it")
sys.exit(0 if ok else 1)
PY
