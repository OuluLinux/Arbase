#!/bin/bash
# Task 5.5c check: a valid loop range is drawn in the loop colour of the Classic palette (cubase:loop, 1E64FF).
# Steps: Range tool (r), drag across Audio 1, Set Loop from Selection (]); then count pixels of that colour in
# the ruler strip. Exit 0 when at least 40 pixels match. (A reversed loop cannot be made: Ardour keeps the end
# after the start, so the red state has no trigger here; see the 5.5c task file.)
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
RUN=$(mktemp -d "${TMPDIR:-/tmp}/arbase-5-5c.XXXXXX")
trap 'rm -rf "$RUN"' EXIT
printf 'wait 2\nfocus\nkey r\nwait 1\ndrag 720 480 860 480\nwait 1\nkey bracketright\nwait 2\nshot loop\n' > "$RUN/a.txt"
timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase \
	--actions "$RUN/a.txt" --prefix lp --out "$RUN/out" >"$RUN/run.log" 2>&1
magick "$RUN/out/lp-loop.png" -crop 900x80+690+160 +repage "$RUN/ruler.png"
n=$(magick "$RUN/ruler.png" -fuzz 12% -fill white -opaque "#1E64FF" -fill black -colorspace gray -threshold 99% -format "%[fx:mean*w*h]" info: 2>/dev/null)
python3 - "$n" <<'PY'
import sys
n = float(sys.argv[1])
ok = n >= 40
print(("PASS" if ok else "FAIL") + " a valid loop range is drawn in the loop colour (%d pixels)" % round(n))
sys.exit(0 if ok else 1)
PY
