#!/bin/bash
# Task 5.9 checks (Info Line edits, Classic style, --wm): select tone-440 (Audio 1, track 488), then
#   1. Mute: click Mute (x 824, y 152) -> muted; Ctrl+Z -> unmuted
#   2. Name: click the Name value, type "renamed", Enter -> name; Ctrl+Z -> tone-440
#   3. Start clock: type 00000200 -> start sample 96000 (from 48000); Ctrl+Z -> 48000
# Region state is read with track/get_regions (MCP). Exit 0 when all pass.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
RUN=$(mktemp -d "${TMPDIR:-/tmp}/arbase-5-9.XXXXXX")
trap 'rm -rf "$RUN"' EXIT
cat > "$RUN/a.txt" <<'ACT'
wait 2
click 750 480
wait 1
mcp track/get_regions {"id":488}
click 824 152
wait 2
mcp track/get_regions {"id":488}
key ctrl+z
wait 2
mcp track/get_regions {"id":488}
click 750 480
wait 1
click 277 152
wait 1
type renamed
key Return
wait 2
mcp track/get_regions {"id":488}
key ctrl+z
wait 2
mcp track/get_regions {"id":488}
click 750 480
wait 1
click 435 152
wait 1
type 00000200
key Return
wait 2
mcp track/get_regions {"id":488}
key ctrl+z
wait 2
mcp track/get_regions {"id":488}
ACT
timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase --actions "$RUN/a.txt" --prefix r --out "$RUN/out" >"$RUN/run.log" 2>&1
python3 - "$RUN/out/mcp.log" <<'PY'
import json, sys
states = []
for l in open(sys.argv[1], encoding="utf-8"):
    try:
        d = json.loads(json.loads(l)["result"]["content"][0]["text"])
    except Exception:
        continue
    r = d.get("regions", [])
    if r:
        states.append((r[0]["name"], r[0]["muted"], r[0]["startSample"]))
ok = True
want = [
    ("mute", lambda s: s[1] is True), ("undo mute", lambda s: s[1] is False),
    ("rename", lambda s: s[0] == "renamed"), ("undo rename", lambda s: s[0] == "tone-440"),
    ("clock start", lambda s: s[2] == 96000), ("undo clock", lambda s: s[2] == 48000),
]
if len(states) != 7:
    print("FAIL %d region reads, expected 7" % len(states)); sys.exit(1)
# state 0 is before any edit (unmuted, tone-440, 48000)
if states[0] != ("tone-440", False, 48000):
    print("FAIL start state %s" % (states[0],)); sys.exit(1)
for (name, test), s in zip(want, states[1:]):
    print(("PASS " if test(s) else "FAIL ") + name + " " + str(s)); ok = ok and test(s)
sys.exit(0 if ok else 1)
PY
