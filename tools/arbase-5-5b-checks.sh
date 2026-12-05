#!/bin/bash
# Task 5.5b check: the clip identifier (source file name) is drawn at the bottom of the audio clip (tone-440,
# Audio 1) in the Classic style. The bottom strip of the clip is compared with a blurred copy of itself: the
# text is the local detail, so its pixels differ from the blur. Exit 0 when at least 30 pixels differ.
# (The Ardour style has no identifier: cubase_clip_identifier_attach returns 0 unless the style is cubase.)
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
RUN=$(mktemp -d "${TMPDIR:-/tmp}/arbase-5-5b.XXXXXX")
trap 'rm -rf "$RUN"' EXIT
printf 'wait 2\nshot clip\n' > "$RUN/a.txt"
timeout 400 "$REPO/tools/arbase-shots.sh" --wm --fixture --mcp --ui-style cubase \
	--actions "$RUN/a.txt" --prefix clip --out "$RUN/out" >"$RUN/run.log" 2>&1
magick "$RUN/out/clip-clip.png" -crop 90x14+706+496 +repage -colorspace gray "$RUN/strip.png"
n=$(magick "$RUN/strip.png" \( +clone -blur 0x2 \) -compose difference -composite -threshold 12% -format "%[fx:mean*w*h]" info: 2>/dev/null)
python3 - "$n" <<'PY'
import sys
n = float(sys.argv[1])
ok = n >= 30
print(("PASS" if ok else "FAIL") + " the identifier is drawn at the bottom of the Classic clip (%d detail pixels)" % round(n))
sys.exit(0 if ok else 1)
PY
