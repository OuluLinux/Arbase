#!/bin/bash
# Task 5.7 GUI check for Snap to Zero Crossing in region drags (A/B on the fixture):
# drag tone-440 (Audio 1, track 488) with Zero X off, then with Zero X on, and read its start sample through
# track/get_regions. Off must land on the grid point (355200 in the fixture); on must land a few samples before,
# so that the region's first zero crossing sits on that point. Exit 0 when both hold.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
RUN=$(mktemp -d "${TMPDIR:-/tmp}/arbase-5-7.XXXXXX")
trap 'rm -rf "$RUN"' EXIT
status=0

start_after_drag () { # $1 = zero x on|off
	local v=$1
	if [ "$v" = on ]; then
		printf 'wait 2\nclick 1029 127\nwait 1\ndrag 750 480 900 480\nwait 2\nmcp track/get_regions {"id":488}\n' > "$RUN/$v.txt"
	else
		printf 'wait 2\ndrag 750 480 900 480\nwait 2\nmcp track/get_regions {"id":488}\n' > "$RUN/$v.txt"
	fi
	timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase \
		--actions "$RUN/$v.txt" --prefix "$v" --out "$RUN/$v" >"$RUN/$v.log" 2>&1
	python3 - "$RUN/$v/mcp.log" <<'PY'
import json, sys
last = None
for l in open(sys.argv[1], encoding="utf-8"):
    try:
        d = json.loads(json.loads(l)["result"]["content"][0]["text"])
    except Exception:
        continue
    for x in d.get("regions", []):
        last = x["startSample"]
print(last if last is not None else "none")
PY
}

off=$(start_after_drag off)
on=$(start_after_drag on)
if [ "$off" = 355200 ]; then
	echo "PASS zero X off: the drop lands on the grid point ($off)"
else
	echo "FAIL zero X off: expected 355200, got $off"; status=1
fi
delta=$(( off - on ))
if [ "$on" != none ] && [ "$delta" -gt 0 ] && [ "$delta" -lt 256 ]; then
	echo "PASS zero X on: the region's first zero crossing moved onto the drop point ($on, $delta samples earlier)"
else
	echo "FAIL zero X on: start $on, off $off (expected a shift of 1..255 samples earlier)"; status=1
fi
exit $status
