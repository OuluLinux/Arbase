#!/usr/bin/env bash
# arbase-7-2-key-check.sh: task 7.2 key check for the Classic (cubase) key set.
#
# Starts the build under Xvfb in the Classic style with a fixture session and the MCP surface, then:
#   - presses 1..0 and reads the active Arbase tool from the trace (ARBASE_TRACE_TOOLS, gtk2_ardour/cubase_edit_tools.cc);
#   - presses KP_Divide (loop) and KP_Multiply (record) and reads loop/record via MCP transport/get_state.
# Prints PASS or FAIL per check and a summary. Exit 0 only if every check passes.
#
# Usage: tools/arbase-7-2-key-check.sh [OUT_DIR]   (default: /yhteinen/active/sblo/Dev/arbase-shots/7-2-key-check)
# Needs: the built tree (./waf build), Xvfb, xdotool, ImageMagick import, curl, python3.
set -u
REPO="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${1:-/yhteinen/active/sblo/Dev/arbase-shots/7-2-key-check}"
TMP=$(mktemp -d "${TMPDIR:-/tmp}/arbase-7-2-keys.XXXXXX")
trap 'rm -rf "$TMP"' EXIT
ACT="$TMP/actions.txt"

{
	echo "focus"
	echo "wait 2"
	echo "mcp transport/get_state"            # base: loop and record off
	for k in 1 2 3 4 5 6 7 8 9 0; do
		echo "key $k"
		echo "wait 1"
	done
	echo "key KP_Divide"; echo "wait 1"; echo "mcp transport/get_state"   # loop on
	echo "key KP_Divide"; echo "wait 1"; echo "mcp transport/get_state"   # loop off
	echo "key KP_Multiply"; echo "wait 1"; echo "mcp transport/get_state" # record on
	echo "key KP_Multiply"; echo "wait 1"; echo "mcp transport/get_state" # record off
} > "$ACT"

ARBASE_TRACE_TOOLS=1 timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase \
	--out "$OUT" --prefix keys --actions "$ACT" > "$TMP/run.log" 2>&1
run_status=$?
if [ "$run_status" -ne 0 ]; then
	echo "FAIL run: arbase-shots.sh exited $run_status (see $TMP/run.log)"
	exit 1
fi

python3 - "$OUT" <<'PY'
import re, sys, os

out = sys.argv[1]
fails = 0

def report(ok, what):
    global fails
    print(("PASS " if ok else "FAIL ") + what)
    if not ok:
        fails += 1

log = open(os.path.join(out, "ardour.log"), encoding="utf-8", errors="replace").read().splitlines()

# 1. Start-up: the Classic key set must load (the stock "missing bindings" error must not appear)
report(not any("Global keybindings are missing" in l for l in log), "Classic key set loads (no 'Global keybindings are missing')")

# 2. Tool keys 1..0, in key order, from the trace
expected = [("1", "object"), ("2", "range"), ("3", "split"), ("4", "glue"), ("5", "erase"),
            ("6", "zoom"), ("7", "mute"), ("8", "timewarp"), ("9", "draw"), ("0", "line")]
trace = [l.split("arbase-tool: ", 1)[1].strip() for l in log if "arbase-tool: " in l]
for i, (key, want) in enumerate(expected):
    got = trace[i] if i < len(trace) else "(no trace line)"
    report(got == want, "key %s selects tool %s (trace: %s)" % (key, want, got))

# 3. Loop and record via MCP. Blocks are the JSON that precedes each "--- mcp" marker.
blocks, cur = [], []
for l in open(os.path.join(out, "mcp.log"), encoding="utf-8", errors="replace").read().splitlines():
    if l.startswith("--- mcp"):
        blocks.append("\n".join(cur))
        cur = []
    else:
        cur.append(l)

def flag(block, name):
    m = re.search(r'"%s":(true|false)' % name, block)
    return None if m is None else (m.group(1) == "true")

if len(blocks) < 5:
    report(False, "MCP transport/get_state answered 5 times (got %d)" % len(blocks))
else:
    base, loop_on, loop_off, rec_on, rec_off = blocks[:5]
    report(flag(base, "loop") is False and flag(base, "record") is False, "base: loop off, record off (MCP)")
    report(flag(loop_on, "loop") is True, "KP_Divide turns loop on (MCP loop=%s)" % flag(loop_on, "loop"))
    report(flag(loop_off, "loop") is False, "second KP_Divide turns loop off (MCP loop=%s)" % flag(loop_off, "loop"))
    report(flag(rec_on, "record") is True, "KP_Multiply turns record on (MCP record=%s)" % flag(rec_on, "record"))
    report(flag(rec_off, "record") is False, "second KP_Multiply turns record off (MCP record=%s)" % flag(rec_off, "record"))

print("RESULT: %s (%d failing)" % ("PASS" if fails == 0 else "FAIL", fails))
sys.exit(1 if fails else 0)
PY
