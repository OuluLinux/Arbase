#!/bin/bash
# Remove-track check (Classic style, 5.10b crash sweep): select Audio 1, Track > Remove Selected Track(s), confirm,
# save (Ctrl+S); the saved .ardour must no longer hold Audio 1 and must still hold MIDI 1.
# Run WITHOUT the window manager. Known FAIL (open release blocker): the Classic remove does not remove the track in this harness;
# with --wm the confirm dialog stalls the X server. Stock style (--ui-style ardour) is not checked here yet.
# Prints PASS or FAIL per check; exit 0 when all pass.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-$HOME/.cache/arbase-checks}/remove.XXXXXX" 2>/dev/null || mktemp -d)
trap 'rm -rf "$TMP"' EXIT
fails=0
expect () { if [ "$1" = yes ]; then echo "PASS $2"; else echo "FAIL $2"; fails=$((fails+1)); fi; }
printf '%b' 'wait 2\nclick 520 452\nwait 1\nclick 201 34\nwait 1\nmove 210 340\nclick 210 340\nwait 3\nkey Return\nwait 4\nfocus\nkey ctrl+s\nwait 3\n' > "$TMP/rm.txt"
timeout 200 "$REPO/tools/arbase-shots.sh" --fixture --mcp --ui-style cubase --actions "$TMP/rm.txt" --prefix rm --out "$TMP/out" >/dev/null 2>&1
f="$TMP/out/work/fixture/fixture.ardour"
expect "$( grep -q '<Route [^>]*name="Audio 1"' "$f" && echo no || echo yes)" "Audio 1 is removed from the saved session"
expect "$( grep -q '<Route [^>]*name="MIDI 1"' "$f" && echo yes || echo no)" "MIDI 1 is still there"
[ "$fails" -eq 0 ] && echo "ALL PASS" || echo "$fails FAILED"
exit "$fails"
