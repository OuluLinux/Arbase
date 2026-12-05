#!/bin/bash
# Task 5.8 checks (Classic Arranger style, upstream edit row hidden):
#   1. the function table has no MISSING row except the stretch checkbox (dead control in upstream)
#   2. the hidden row's actions still fire: the cycle-edit-mode key (1) changes the Cubase Edit Mode label
# Exit 0 when all pass.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
RUN=$(mktemp -d "${TMPDIR:-/tmp}/arbase-5-8.XXXXXX")
trap 'rm -rf "$RUN"' EXIT
status=0

missing=$("$REPO/tools/arbase-toolbar-actions.sh" | grep -c "MISSING")
if [ "$missing" -eq 1 ]; then
	echo "PASS table: one MISSING row (the stretch checkbox, no handler upstream)"
else
	echo "FAIL table: $missing MISSING rows (expected 1)"
	status=1
fi

timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase \
	--actions <(printf 'wait 2\nfocus\nshot before\nkey 1\nwait 1\nshot after\nwait 1\n') \
	--prefix hid --out "$RUN/out" >"$RUN/run.log" 2>&1
# the Edit Mode label is the button right of "1/16": crop it from the toolbar row (y 116-138)
crop="900x22+905+116"
magick "$RUN/out/hid-before.png" -crop $crop +repage "$RUN/b.png"
magick "$RUN/out/hid-after.png" -crop $crop +repage "$RUN/a.png"
diff_px=$(magick compare -metric AE "$RUN/b.png" "$RUN/a.png" null: 2>&1 | awk '{print $1}')
if awk -v d="${diff_px:-0}" 'BEGIN { exit !(d > 50) }'; then
	echo "PASS hidden row: key 1 (cycle-edit-mode) changed the Edit Mode label ($diff_px pixels)"
else
	echo "FAIL hidden row: the Edit Mode label did not change after key 1 (${diff_px:-none} pixels)"
	status=1
fi
exit $status
