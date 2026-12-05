#!/bin/bash
# Task 5.10 check: folder track (GUI-only, over a route group) on the fixture.
# Make a folder from the selected tracks, collapse it, expand it; each step is read from the saved .ardour.
# Prints PASS or FAIL per check; exit 0 when all pass. Needs the harness (tools/arbase-shots.sh) and a built Arbase.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-$HOME/.cache/arbase-checks}/5-10.XXXXXX" 2>/dev/null || mktemp -d)
trap 'rm -rf "$TMP"' EXIT
fails=0
expect () { if [ "$1" = yes ]; then echo "PASS $2"; else echo "FAIL $2"; fails=$((fails+1)); fi; }

# Menu rows (Folder button at 1120,127): Folder from Selected Tracks 136, then one row per folder: 154 (Collapse/Expand Folder)
run () { # $1 = name, $2 = extra actions after the make
	printf '%b' 'wait 2\nfocus\nkey ctrl+t\nwait 1\nclick 1120 127\nwait 1\nmove 1150 136\nclick 1150 136\nwait 2\n' "$2" 'focus\nkey ctrl+s\nwait 3\n' > "$TMP/$1.txt"
	timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase --actions "$TMP/$1.txt" --prefix "$1" --out "$TMP/$1" >/dev/null 2>&1
	echo "$TMP/$1/work/fixture/fixture.ardour"
}
folder_line () { grep -o '<Folder [^>]*>' "$1" | head -1; }
hidden_count () { grep -o 'MidiTrack,Hidden\|Hidden,OrderSet' "$1" | wc -l; }

f=$(run make "")
expect "$( [ "$(folder_line "$f")" = '<Folder group="Folder" collapsed="0"/>' ] && echo yes || echo no)" "make: a folder record exists, expanded"
expect "$( grep -q '<RouteGroup .*name="Folder".*mute="1".*solo="1"' "$f" && echo yes || echo no)" "make: the folder is a route group sharing Mute and Solo"
expect "$( [ "$(hidden_count "$f")" = 0 ] && echo yes || echo no)" "make: no track is hidden"

f=$(run collapse "click 1120 127\nwait 1\nmove 1150 154\nclick 1150 154\nwait 2\n")
expect "$( [ "$(folder_line "$f")" = '<Folder group="Folder" collapsed="1"/>' ] && echo yes || echo no)" "collapse: the folder record is collapsed"
expect "$( [ "$(hidden_count "$f")" = 2 ] && echo yes || echo no)" "collapse: both members are hidden"

f=$(run expand "click 1120 127\nwait 1\nmove 1150 154\nclick 1150 154\nwait 2\nclick 1120 127\nwait 1\nmove 1150 154\nclick 1150 154\nwait 2\n")
expect "$( [ "$(folder_line "$f")" = '<Folder group="Folder" collapsed="0"/>' ] && echo yes || echo no)" "expand: the folder record is expanded again"
expect "$( [ "$(hidden_count "$f")" = 0 ] && echo yes || echo no)" "expand: no member is hidden"

[ "$fails" -eq 0 ] && echo "ALL PASS" || echo "$fails FAILED"
exit "$fails"
