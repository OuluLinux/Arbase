#!/bin/bash
# Task 5.3f check: Inspector Notepad and Quick Controls on the fixture.
# 1) select Audio 1, type a notepad line, set Quick Controls slot 1 to the fader, save (Ctrl+S);
#    grep the saved .ardour for <Arbase notepad=...> and <QuickControl slot="0" param="gain"/>.
# 2) reload: copy the saved session, open it, select Audio 1, save again; the same values must be in the new file.
# Prints PASS or FAIL per check; exit 0 when all pass. Needs the harness (tools/arbase-shots.sh) and a built Arbase.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-$HOME/.cache/arbase-checks}/5-3f.XXXXXX" 2>/dev/null || mktemp -d)
trap 'rm -rf "$TMP"' EXIT
fails=0
expect () { if [ "$1" = yes ]; then echo "PASS $2"; else echo "FAIL $2"; fails=$((fails+1)); fi; }

# Inspector rows at the scrolled position (scroll 100 400 12): notepad box at y 360-450, Quick Controls combo 1 at y 491
printf '%b' 'wait 2\nclick 520 452\nwait 1\nscroll 100 400 12\nwait 1\nfocus\nclick 90 400\nwait 1\ntype hello notepad\nwait 1\nclick 90 491\nwait 2\nclick 90 513\nwait 2\nfocus\nkey ctrl+s\nwait 3\n' > "$TMP/set.txt"
timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase --actions "$TMP/set.txt" --prefix set --out "$TMP/set" >/dev/null 2>&1
f="$TMP/set/work/fixture/fixture.ardour"
expect "$(grep -q '<Arbase notepad="hello notepad"' "$f" && echo yes || echo no)" "notepad text is saved in the route's extra XML"
expect "$(grep -q '<QuickControl slot="0" param="gain"/>' "$f" && echo yes || echo no)" "Quick Controls slot 1 is saved as the fader (gain)"

# reload from the saved session, then save again
mkdir -p "$TMP/reload" && cp -r "$TMP/set/work/fixture/." "$TMP/reload/"
printf '%b' 'wait 2\nclick 520 452\nwait 1\nfocus\nkey ctrl+s\nwait 3\n' > "$TMP/re.txt"
ARBASE_FIXTURE_DIR="$TMP/reload" timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase --actions "$TMP/re.txt" --prefix re --out "$TMP/re" >/dev/null 2>&1
g="$TMP/re/work/fixture/fixture.ardour"
expect "$(grep -q '<Arbase notepad="hello notepad"' "$g" && echo yes || echo no)" "reload: the notepad text comes back"
expect "$(grep -q '<QuickControl slot="0" param="gain"/>' "$g" && echo yes || echo no)" "reload: Quick Controls slot 1 comes back"

[ "$fails" -eq 0 ] && echo "ALL PASS" || echo "$fails FAILED"
exit "$fails"
