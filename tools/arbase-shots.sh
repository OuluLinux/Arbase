#!/usr/bin/env bash
# arbase-shots.sh: capture Arbase windows for visual checks (task 1.5).
#
# Starts the build tree's ardev under Xvfb (or on the current display with
# --live), opens a fresh test session in an isolated HOME, and captures the
# Editor, the Mixer and the Preferences dialog with ImageMagick's `import`.
# Output: /yhteinen/active/sblo/Dev/arbase-shots/<date>/ (never under /).
#
# Usage:
#   tools/arbase-shots.sh --check            list the tools and the plan, change nothing
#   tools/arbase-shots.sh                    run under Xvfb
#   tools/arbase-shots.sh --live             run on the current $DISPLAY
#   tools/arbase-shots.sh --out DIR          write to DIR instead of the default
#
# Needs: Xvfb (unless --live), xdotool, import (ImageMagick).
# Status: NOT RUN YET. Needs a successful build (task 1.2). Keyboard shortcuts
# and window names are taken from gtk2_ardour/ardour.keys.in and are "to verify".

set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
ARDEV="$REPO/gtk2_ardour/ardev"
SHOT_ROOT=/yhteinen/active/sblo/Dev/arbase-shots
DATE=$(date +%Y-%m-%d)
OUT="$SHOT_ROOT/$DATE"
DISPLAY_NUM=:99
SCREEN=1600x1000x24
WAIT_WINDOW=120   # seconds to wait for the main window
CHECK=0
LIVE=0

while [ $# -gt 0 ]; do
	case "$1" in
		--check) CHECK=1 ;;
		--live)  LIVE=1 ;;
		--out)   shift; OUT="$1" ;;
		-h|--help) sed -n '2,16p' "$0"; exit 0 ;;
		*) echo "unknown option: $1" >&2; exit 1 ;;
	esac
	shift
done

# ---- tools -------------------------------------------------------------
missing=()
need() { command -v "$1" >/dev/null 2>&1 || missing+=("$1"); }
[ "$LIVE" -eq 1 ] || need Xvfb
need xdotool
need import
if [ "${#missing[@]}" -gt 0 ]; then
	echo "missing tools: ${missing[*]}" >&2
	echo "emerge line for the user (do not run it from the worker):" >&2
	echo "  emerge --ask --verbose x11-base/xorg-server x11-misc/xdotool media-gfx/imagemagick" >&2
	exit 1
fi

# ardev sources build/gtk2_ardour/ardev_common_waf.sh, which only exists after a build
BUILT="$REPO/build/gtk2_ardour/ardev_common_waf.sh"
if [ ! -x "$ARDEV" ] || [ ! -f "$BUILT" ]; then
	echo "not built: $BUILT is missing. Build first (task 1.2)." >&2
	[ "$CHECK" -eq 1 ] || exit 1
fi

if [ "$CHECK" -eq 1 ]; then
	echo "tools: ok (Xvfb: $( [ "$LIVE" -eq 1 ] && echo skipped || command -v Xvfb ), xdotool: $(command -v xdotool), import: $(command -v import))"
	echo "launcher: $ARDEV; build output: $( [ -f "$BUILT" ] && echo present || echo 'NOT BUILT (task 1.2)')"
	echo "output: $OUT"
	echo "plan: start display, isolated HOME, ardev -P -N <test session>, wait for window, capture editor, mixer (Alt+M), preferences (Alt+O)"
	exit 0
fi

# ---- display -----------------------------------------------------------
XVFB_PID=""
cleanup() {
	[ -n "$XVFB_PID" ] && kill "$XVFB_PID" 2>/dev/null || true
	[ -n "${ARDOUR_PID:-}" ] && kill "$ARDOUR_PID" 2>/dev/null || true
}
trap cleanup EXIT

if [ "$LIVE" -eq 0 ]; then
	Xvfb "$DISPLAY_NUM" -screen 0 "$SCREEN" -nolisten tcp >/dev/null 2>&1 &
	XVFB_PID=$!
	export DISPLAY="$DISPLAY_NUM"
	sleep 2
fi
: "${DISPLAY:?no display: use Xvfb or set DISPLAY for --live}"

# ---- isolated profile and test session ----------------------------------
mkdir -p "$OUT"
WORK="$OUT/work"
mkdir -p "$WORK/home"
export HOME="$WORK/home"      # keeps the user's own Arbase profile out of the run
export UBUNTU_MENUPROXY=""

# ---- launch -----------------------------------------------------------
"$ARDEV" -P -N "$WORK/shot-session" >"$OUT/ardour.log" 2>&1 &
ARDOUR_PID=$!

wait_for_window() {
	local pattern="$1" tries=$((WAIT_WINDOW))
	while [ "$tries" -gt 0 ]; do
		local wid
		wid=$(xdotool search --name "$pattern" 2>/dev/null | head -1 || true)
		if [ -n "$wid" ]; then echo "$wid"; return 0; fi
		sleep 1
		tries=$((tries - 1))
	done
	return 1
}

MAIN=$(wait_for_window "Arbase|Ardour") || { echo "main window did not appear; see $OUT/ardour.log" >&2; exit 3; }
sleep 3

capture() {  # capture <window-id> <name>
	import -window "$1" "$OUT/$2.png"
	echo "captured $OUT/$2.png"
}

capture_root_of() {  # capture the focused window after a shortcut
	local name="$1" key="$2" wid
	xdotool windowactivate --sync "$MAIN" 2>/dev/null || true
	xdotool key --window "$MAIN" "$key"
	sleep 2
	wid=$(xdotool getactivewindow 2>/dev/null || echo "$MAIN")
	capture "$wid" "$name"
	xdotool key Escape || true
	sleep 1
}

capture "$MAIN" editor
capture_root_of mixer alt+m
capture_root_of preferences alt+o

# ---- manifest -----------------------------------------------------------
{
	echo "date: $DATE"
	echo "arbase commit: $(git -C "$REPO" rev-parse --short HEAD)"
	echo "branch: $(git -C "$REPO" branch --show-current)"
	echo "display: $DISPLAY (live: $LIVE)"
	echo "shots: editor mixer preferences"
} > "$OUT/manifest.txt"
echo "done: $OUT"
