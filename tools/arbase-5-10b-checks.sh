#!/bin/bash
# Task 5.10b check: the folder as its own row in the editor's track list (GUI-only TimeAxisView).
# 1) make a folder from all tracks: the screen shows its row (before the fold);
# 2) fold it (the row shows the closed mark, the members are hidden): the screen changes; the saved record is collapsed;
# 3) reload from a copy of the saved session: the screen shows the same folded state as step 2;
# 4) Mute on the folder row mutes its members (saved mute controls).
# Prints PASS or FAIL per check; exit 0 when all pass. Needs the harness (tools/arbase-shots.sh) and a built Arbase.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-$HOME/.cache/arbase-checks}/5-10b.XXXXXX" 2>/dev/null || mktemp -d)
trap 'rm -rf "$TMP"' EXIT
fails=0
expect () { if [ "$1" = yes ]; then echo "PASS $2"; else echo "FAIL $2"; fails=$((fails+1)); fi; }
# the track area under the rulers: the folder row and the first member
AREA=760x330+200+120
differs () { local n; n=$(magick compare -metric AE -fuzz 2% "$1" "$2" null: 2>&1); [ "${n%%.*}" -gt 50 ] 2>/dev/null && echo yes || echo no; }

printf '%b' 'wait 2\nfocus\nkey ctrl+t\nwait 1\nclick 1120 127\nwait 1\nmove 1150 136\nclick 1150 136\nwait 2\nshot made\nclick 450 346\nwait 2\nshot fold\nfocus\nkey ctrl+s\nwait 3\n' > "$TMP/a.txt"
timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase --actions "$TMP/a.txt" --prefix a --out "$TMP/a" >/dev/null 2>&1
A="$TMP/a/a-made.png"; B="$TMP/a/a-fold.png"
magick "$A" -crop $AREA +repage "$TMP/made.png"; magick "$B" -crop $AREA +repage "$TMP/fold.png"
expect "$( [ -f "$A" ] && [ -f "$B" ] && echo yes || echo no)" "the screens for make and fold were taken"
expect "$( [ "$(differs "$TMP/made.png" "$TMP/fold.png")" = yes ] && echo yes || echo no)" "fold changes the track area (members hidden)"
f="$TMP/a/work/fixture/fixture.ardour"
expect "$( grep -q '<Folder group="Folder" collapsed="1"/>' "$f" && echo yes || echo no)" "the folder record is saved as collapsed"

mkdir -p "$TMP/reload" && cp -r "$TMP/a/work/fixture/." "$TMP/reload/"
printf '%b' 'wait 2\nclick 520 452\nwait 2\nshot re\n' > "$TMP/re.txt"
ARBASE_FIXTURE_DIR="$TMP/reload" timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase --actions "$TMP/re.txt" --prefix re --out "$TMP/re" >/dev/null 2>&1
magick "$TMP/re/re-re.png" -crop $AREA +repage "$TMP/reloaded.png"
expect "$( [ "$(differs "$TMP/fold.png" "$TMP/reloaded.png")" = no ] && echo yes || echo no)" "reload: the folded state comes back"

printf '%b' 'wait 2\nfocus\nkey ctrl+t\nwait 1\nclick 1120 127\nwait 1\nmove 1150 136\nclick 1150 136\nwait 2\nclick 557 368\nwait 2\nfocus\nkey ctrl+s\nwait 3\n' > "$TMP/m.txt"
timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase --actions "$TMP/m.txt" --prefix m --out "$TMP/m" >/dev/null 2>&1
g="$TMP/m/work/fixture/fixture.ardour"
expect "$( [ "$(grep -c 'name="mute" [^>]*value="1"' "$g")" -ge 2 ] && echo yes || echo no)" "folder Mute: both member tracks are muted in the saved file"

[ "$fails" -eq 0 ] && echo "ALL PASS" || echo "$fails FAILED"
exit "$fails"
