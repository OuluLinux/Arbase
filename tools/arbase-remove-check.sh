#!/bin/bash
# Remove-track check: select Audio 1 (its name), Track > Remove Selected Track(s), click "Yes, remove it." on the confirm
# dialog, save (Ctrl+S); the saved .ardour must no longer hold Audio 1 and must still hold MIDI 1.
# Runs WITHOUT the window manager: the coordinates are for that layout (window at 0,0). STYLE=ardour runs the stock style.
# Prints PASS or FAIL per check; exit 0 when all pass.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-$HOME/.cache/arbase-checks}/remove.XXXXXX" 2>/dev/null || mktemp -d)
trap 'rm -rf "$TMP"' EXIT
fails=0
expect () { if [ "$1" = yes ]; then echo "PASS $2"; else echo "FAIL $2"; fails=$((fails+1)); fi; }
# the Audio 1 name: Classic at 505,428; stock at 170,400 (no window manager)
NAME_XY="505 428"; [ "${STYLE:-cubase}" = ardour ] && NAME_XY="170 400"
printf '%b' "wait 2\nclick $NAME_XY\n" > "$TMP/rm.txt"
printf '%b' "wait 1\nclick 200 12\nwait 1\nmove 250 317\nclick 250 317\nwait 2\nclick 960 526\nwait 3\nfocusname fixture\nkey ctrl+s\nwait 3\n" >> "$TMP/rm.txt"
timeout 200 "$REPO/tools/arbase-shots.sh" --fixture --mcp --ui-style "${STYLE:-cubase}" --actions "$TMP/rm.txt" --prefix rm --out "$TMP/out" >/dev/null 2>&1
f="$TMP/out/work/fixture/fixture.ardour"
expect "$( grep -q '<Route [^>]*name="Audio 1"' "$f" && echo no || echo yes)" "Audio 1 is removed from the saved session"
expect "$( grep -q '<Route [^>]*name="MIDI 1"' "$f" && echo yes || echo no)" "MIDI 1 is still there"
[ "$fails" -eq 0 ] && echo "ALL PASS" || echo "$fails FAILED"
exit "$fails"
