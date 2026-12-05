#!/bin/bash
# Task 1.7 checks: drive Arbase actions with keys and read the results over MCP.
#   1. Split+Glue : MCP region/split at 2.5 s, then the Arbase glue key on the left half; one region remains;
#                   session/undo of the glue is not needed, the split is undone with Ctrl+Z.
#   2. Mute+undo  : Arbase mute key on the region at the playhead; muted = true; Ctrl+Z; muted = false.
#   3. Plugin add : plugin_add_by_plugin_id on the audio track; the track lists the plugin.
# Each check runs in a fresh harness session (the fixture is copied per run).
# Usage: tools/arbase-1-7-checks.sh            prints PASS or FAIL for each check; exit 0 if all pass.
set -u

REPO=$(cd "$(dirname "$0")/.." && pwd)
SHOT_ROOT=${ARBASE_SHOT_ROOT:-/yhteinen/active/sblo/Dev/arbase-shots}
RUN=$(mktemp -d "${TMPDIR:-/tmp}/arbase-1-7.XXXXXX")
trap 'rm -rf "$RUN"' EXIT

# Each check: name, actions script (one command per line), then the python checker.
run_check() {
	local name=$1 actions=$2
	local out="$RUN/$name"
	printf '%s\n' "$actions" > "$RUN/$name.txt"
	timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase \
		--actions "$RUN/$name.txt" --prefix "$name" --out "$out" >"$RUN/$name.run" 2>&1
	printf '%s' "$out/mcp.log"
}

check_python='
import json, sys
# argv: mcp.log, actions file, mode. Pairs each "mcp" call in the actions file with its result line.
log = [l for l in open(sys.argv[1], encoding="utf-8").read().splitlines() if l.startswith("{")]
calls = [l.split(None, 2)[1] for l in open(sys.argv[2], encoding="utf-8").read().splitlines() if l.startswith("mcp ")]
res = []
for l in log:
    r = json.loads(l).get("result", {})
    try:
        res.append(json.loads(r["content"][0]["text"]))
    except Exception:
        res.append(None)
pairs = list(zip(calls, res))
def track_results(name):
    return [d for c, d in pairs if c == name]
def region_lists(name):
    # track/get_regions answers {"id", ..., "regions": [...]}
    return [d["regions"] for d in track_results(name) if isinstance(d, dict) and "regions" in d]
mode = sys.argv[3]
ok, why = False, "no result"
if mode == "split_glue":
    t = region_lists("track/get_regions")
    if len(t) == 4:
        n = [len(x) for x in t]
        ok = n == [1, 2, 1, 2]
        why = "region counts before split, after split, after glue, after Ctrl+Z = %s" % n
elif mode == "mute_undo":
    t = region_lists("track/get_regions")
    if len(t) == 3 and all(x for x in t):
        m = [x[0]["muted"] for x in t]
        ok = m == [False, True, False]
        why = "muted before key, after key, after Ctrl+Z = %s" % m
elif mode == "plugin_add":
    t = track_results("track_get_info")
    if len(t) == 2 and all(isinstance(x, dict) for x in t):
        before = [p.get("name") for p in t[0].get("plugins", [])]
        after = [p.get("name") for p in t[1].get("plugins", [])]
        ok = before == [] and after == ["Mono Amplifier"]
        why = "plugins before=%s after=%s" % (before, after)
print(("PASS " if ok else "FAIL ") + why)
sys.exit(0 if ok else 1)
'

status=0

# 1. Split+Glue, then Ctrl+Z to undo the glue.
log=$(run_check split_glue "wait 2
mcp track/get_regions {\"id\":488}
mcp region/split {\"regionId\":\"701\",\"sample\":120000}
mcp track/get_regions {\"id\":488}
mcp transport/locate {\"sample\":96000}
focus
key shift+i
wait 1
mcp track/get_regions {\"id\":488}
key ctrl+z
wait 1
mcp track/get_regions {\"id\":488}")
python3 -c "$check_python" "$log" "$RUN/split_glue.txt" split_glue || status=1

# 2. Mute+undo with the Arbase mute key, undo with Ctrl+Z.
log=$(run_check mute_undo "wait 2
mcp transport/locate {\"sample\":96000}
focus
mcp track/get_regions {\"id\":488}
key shift+y
wait 1
mcp track/get_regions {\"id\":488}
key ctrl+z
wait 1
mcp track/get_regions {\"id\":488}")
python3 -c "$check_python" "$log" "$RUN/mute_undo.txt" mute_undo || status=1

# 3. Plugin add on the audio track.
log=$(run_check plugin_add "wait 2
mcp track_get_info {\"id\":\"488\"}
mcp plugin_add_by_plugin_id {\"id\":\"488\",\"pluginId\":\"ladspa:1048\"}
wait 1
mcp track_get_info {\"id\":\"488\"}")
python3 -c "$check_python" "$log" "$RUN/plugin_add.txt" plugin_add || status=1

# 4. Colorize (5.6): the colour is kept in the region's extra XML, and Ctrl+Z removes it. Each run
#    saves the session, and the saved file is read: colour present after Colorize, gone after undo.
log_on=$(run_check colorize_on "wait 2
mcp transport/locate {\"sample\":96000}
focus
key shift+o
wait 1
mcp session_save {}
wait 1")
log_undo=$(run_check colorize_undo "wait 2
mcp transport/locate {\"sample\":96000}
focus
key shift+o
wait 1
key ctrl+z
wait 1
mcp session_save {}
wait 1")
saved_on="$(dirname "$log_on")/work/fixture/fixture.ardour"
saved_undo="$(dirname "$log_undo")/work/fixture/fixture.ardour"
n_on=$(grep -c 'color="0x4D8FE0FF"' "$saved_on" 2>/dev/null); n_on=${n_on:-0}
n_undo=$(grep -c 'color="0x' "$saved_undo" 2>/dev/null); n_undo=${n_undo:-0}
if [ "$n_on" -ge 1 ] && [ "$n_undo" -eq 0 ]; then
	echo "PASS colorize: colour in the region's extra XML after Colorize, none after Ctrl+Z"
else
	echo "FAIL colorize: colour entries after Colorize=$n_on, after Ctrl+Z=$n_undo"
	status=1
fi

# 5. Line tool (5.6): with the Line tool and the Parabola shape, a drag across the shown gain lane of Audio 1
#    writes the shape into the lane (one command); Ctrl+Z removes the points. The fixture shows that lane.
#    Saved sessions are read: the gain list with events, the number of points and whether the values rise.
line_drag=$(run_check line_drag "wait 2
focus
key shift+k
wait 1
key shift+b
wait 1
drag 850 585 1200 555
wait 1
mcp session_save {}
wait 1")
line_undo=$(run_check line_undo "wait 2
focus
key shift+k
wait 1
key shift+b
wait 1
drag 850 585 1200 555
wait 1
key ctrl+z
wait 1
mcp session_save {}
wait 1")
line_check='
import sys, xml.etree.ElementTree as ET
root = ET.parse(sys.argv[1]).getroot()
lists = [e for e in root.iter("AutomationList") if e.get("automation-id") == "gain" and e.find("events") is not None and (e.find("events").text or "").strip()]
pts = []
for e in lists:
    rows = [l.split() for l in e.find("events").text.strip().splitlines()]
    vals = [float(r[1]) for r in rows if len(r) >= 2]
    pts.append(vals[1:-1])  # drop the point before the drag and the end guard point Ardour adds
n = max((len(p) for p in pts), default=0)
rise = any(all(p[i] <= p[i + 1] for i in range(len(p) - 1)) for p in pts if len(p) > 2)
ok = sys.argv[2] == "drag" and n >= 60 and rise or sys.argv[2] == "undo" and n == 0
print(("PASS" if ok else "FAIL") + " line tool %s: gain events %d, values rise %s" % (sys.argv[2], n, rise))
sys.exit(0 if ok else 1)
'
python3 -c "$line_check" "$(dirname "$line_drag")/work/fixture/fixture.ardour" drag || status=1
python3 -c "$line_check" "$(dirname "$line_undo")/work/fixture/fixture.ardour" undo || status=1

# 6. Colorize redraw (5.6): the open editor shows the colour right after Colorize. The shot is taken
#    in the middle of the actions (shot NAME), after the action. Blue: the blue channel is well above the red.
live_out="$RUN/colorize_live"
timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase \
	--actions <(printf 'wait 2\nmcp transport/locate {"sample":96000}\nfocus\nkey shift+o\nwait 2\nshot after\nwait 1\n') \
	--prefix colorize_live --out "$live_out" >"$RUN/colorize_live.run" 2>&1
px=$(magick "$live_out/colorize_live-after.png" -crop 1x1+720+500 +repage -format "%[fx:255*r],%[fx:255*g],%[fx:255*b]" info: 2>/dev/null)
if [ -n "$px" ] && awk -F, '{ exit !($3 > $1 + 60) }' <<<"$px"; then
	echo "PASS colorize live: pixel (720,500) after Colorize = $px (blue)"
else
	echo "FAIL colorize live: pixel (720,500) after Colorize = ${px:-none}"
	status=1
fi

exit $status
