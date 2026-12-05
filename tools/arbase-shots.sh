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
#   tools/arbase-shots.sh --ui-style VALUE  seed ui-style (ardour|cubase) in the test profile
#   tools/arbase-shots.sh --font-scale PCT  seed font-scale (e.g. 125) in the test profile
#   tools/arbase-shots.sh --color-file NAME seed color-file (e.g. arbase_cubase) in the test profile
#   tools/arbase-shots.sh --prefix NAME     file names become NAME-editor.png, NAME-mixer.png, ...
#   tools/arbase-shots.sh --wm              run twm on the Xvfb display (focus and typing, task 5.9)
#   tools/arbase-shots.sh --fixture         open the test session with an audio and a MIDI region
#                                           (tools/make-arbase-fixture.py), instead of a new one
#   tools/arbase-shots.sh --select          with --fixture: select all regions (Ctrl+A) and capture
#                                           NAME-selected-editor.png too
#   tools/arbase-shots.sh --actions FILE    after the start, run the steps in FILE, one per line:
#                                           drag X1 Y1 X2 Y2 | rclick X Y | move X Y | click X Y | dclick X Y | key KEYSYM | type TEXT | wait SECS | capture NAME | focus
#
# Needs: Xvfb (unless --live), xdotool, import (ImageMagick).
# Status: NOT RUN YET. Needs a successful build (task 1.2). Keyboard shortcuts
# and window names are taken from gtk2_ardour/ardour.keys.in and are "to verify".

set -euo pipefail

REPO="$(cd "$(dirname "$0")/.." && pwd)"
ARDEV="${ARBASE_ARDEV:-$REPO/gtk2_ardour/ardev}"
SHOT_ROOT=/yhteinen/active/sblo/Dev/arbase-shots
DATE=$(date +%Y-%m-%d)
OUT="$SHOT_ROOT/$DATE"
DISPLAY_NUM=:99
SCREEN=1600x1000x24
WAIT_WINDOW=120   # seconds to wait for the main window
CHECK=0
LIVE=0
UI_STYLE=""
FONT_SCALE=""   # percent, e.g. 125 (task 4.5)
COLOR_FILE=""
PREFIX=""
FIXTURE=0
MCP=0
MCP_PORT=4820
WM=0
WM_PID=""
ACTIONS=""
SELECT=0
FIXTURE_DIR=${ARBASE_FIXTURE_DIR:-/yhteinen/active/sblo/Dev/arbase-fixtures/fixture}

while [ $# -gt 0 ]; do
	case "$1" in
		--check) CHECK=1 ;;
		--live)  LIVE=1 ;;
		--out)   shift; OUT="$1" ;;
		--ui-style) shift; UI_STYLE="$1" ;;
		--font-scale) shift; FONT_SCALE="$1" ;;
		--color-file) shift; COLOR_FILE="$1" ;;
		--prefix) shift; PREFIX="$1" ;;
		--fixture) FIXTURE=1 ;;
		--mcp) MCP=1 ;;   # enable the upstream MCP HTTP surface on $MCP_PORT (task 1.7)
		--wm) WM=1 ;;
		--select) SELECT=1 ;;
		--actions) shift; ACTIONS="$1" ;;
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
	[ -n "$WM_PID" ] && kill "$WM_PID" 2>/dev/null || true
	[ -n "$XVFB_PID" ] && kill "$XVFB_PID" 2>/dev/null || true
	[ -n "${ARDOUR_PID:-}" ] && kill "$ARDOUR_PID" 2>/dev/null || true
}
trap cleanup EXIT

# A stale ArdourGUI from an earlier run keeps MCP port 4820 and the session, so the new run
# would talk to the old instance. Stop it before starting.
if [ "$LIVE" -eq 0 ] || [ "$MCP" -eq 1 ]; then
	pkill -x ArdourGUI 2>/dev/null || true
	pkill -x ardour-9.11.4 2>/dev/null || true
	sleep 2
fi

if [ "$LIVE" -eq 0 ]; then
	# a stale Xvfb on :99 (left by a killed run) makes the next run fail: stop it and clear its lock (task 4.5 / remove check)
	{ pgrep -f "^Xvfb :99 " | xargs -r kill; } 2>/dev/null || true
	sleep 1
	rm -f /tmp/.X99-lock /tmp/.X11-unix/X99
	mkdir -p "$OUT"
	Xvfb "$DISPLAY_NUM" -screen 0 "$SCREEN" -nolisten tcp >"$OUT/xvfb.log" 2>&1 &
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
# Skip the first-run "Welcome to Ardour" wizard: Ardour checks for this marker
# (libs/ardour/filesystem_paths.cc, been_here_before_path: <config>/ardour9/.a9).
mkdir -p "$HOME/.config/ardour9"
touch "$HOME/.config/ardour9/.a9"
# Seed the UI options (ui_config is Ardour's own XML; Option name/value pairs under <UI>).
if [ -n "$UI_STYLE" ] || [ -n "$COLOR_FILE" ] || [ -n "$FONT_SCALE" ]; then
	{
		echo '<?xml version="1.0" encoding="UTF-8"?>'
		echo '<Ardour><UI>'
		[ -n "$UI_STYLE" ] && echo "  <Option name=\"ui-style\" value=\"$UI_STYLE\"/>"
		[ -n "$COLOR_FILE" ] && echo "  <Option name=\"color-file\" value=\"$COLOR_FILE\"/>"
		# font-scale is in 1024ths: 100% = 102400 (ui_config_vars.inc.h), so percent * 1024
		[ -n "$FONT_SCALE" ] && echo "  <Option name=\"font-scale\" value=\"$((FONT_SCALE * 1024))\"/>"
		echo '</UI></Ardour>'
	} > "$HOME/.config/ardour9/ui_config"
fi
# The upstream MCP HTTP surface (libs/surfaces/mcp_http) is a control protocol. Its state lives in the
# global config (ardour9/config, <ControlProtocols>), and it needs name, active and config attributes.
if [ "$MCP" -eq 1 ]; then
	{
		echo '<?xml version="1.0" encoding="UTF-8"?>'
		echo '<Ardour><ControlProtocols>'
		echo "  <Protocol name=\"MCP HTTP Server (Experimental)\" active=\"yes\" config=\"arbase-mcp\" port=\"$MCP_PORT\" debug-level=\"0\"/>"
		echo '</ControlProtocols></Ardour>'
	} > "$HOME/.config/ardour9/config"
fi
export UBUNTU_MENUPROXY=""

# ---- test keys (task 1.7) ----------------------------------------------
# With --mcp, Ardour loads the stock bindings plus the Arbase test keys (Shift+F1..F3), so the
# scripted checks can run actions without a click. The keys are not in ardour.keys.in.
KEYS_FILE="$WORK/arbase-test.keys"
if [ "$MCP" -eq 1 ]; then
	# Insert the Arbase test bindings into the Global block of the stock file (Space, the transport key, is
# bound there, so this block is active in the editor).
	# Arbase 7.2: the Classic style runs the Cubase key set, so the test keys go into that file
	BASE_KEYS="$REPO/build/gtk2_ardour/ardour.keys"
	[ "$UI_STYLE" = "cubase" ] && BASE_KEYS="$REPO/build/gtk2_ardour/cubase.keys"
	python3 - "$BASE_KEYS" "$KEYS_FILE" <<'PYKEYS'
import sys
src, dst = sys.argv[1], sys.argv[2]
text = open(src, encoding="utf-8").read()
marker = '<Bindings name="Global">\n  <Press>\n'
assert text.count(marker) == 1, "Editor Press block not found"
keys = ('    <Binding key="Tertiary-y" action="Arbase/arbase-mute" group="Arbase"/>\n'
        '    <Binding key="Tertiary-u" action="Arbase/arbase-erase" group="Arbase"/>\n'
        '    <Binding key="Tertiary-i" action="Arbase/arbase-glue" group="Arbase"/>\n'
        '    <Binding key="Tertiary-o" action="Arbase/arbase-colorize" group="Arbase"/>\n'
        '    <Binding key="Tertiary-k" action="Arbase/arbase-line-tool" group="Arbase"/>\n'
        '    <Binding key="Tertiary-b" action="Arbase/arbase-line-parabola" group="Arbase"/>\n'
        '    <Binding key="Tertiary-g" action="Arbase/arbase-folder-from-selected" group="Arbase"/>\n'
        '    <Binding key="Tertiary-e" action="Arbase/arbase-extended-view" group="Arbase"/>\n'
        '    <Binding key="Tertiary-p" action="Common/menu-show-preferences" group="Common"/>\n'
        '    <Binding key="Tertiary-j" action="Arbase/arbase-quantize-setup" group="Arbase"/>\n'
        '    <Binding key="Tertiary-q" action="Common/deselect-all" group="Common"/>\n'
        '    <Binding key="Tertiary-n" action="Editor/show-editor-props" group="Editor"/>\n')
open(dst, "w", encoding="utf-8").write(text.replace(marker, marker + keys))
PYKEYS
fi

# ---- launch -----------------------------------------------------------
if [ "$FIXTURE" -eq 1 ]; then
	# The fixture is generated by tools/make-arbase-fixture.py (task 1.6) and copied, so the
	# run never writes into the fixture itself.
	# Regenerate when the generator is newer than the cached fixture.
	if [ ! -f "$FIXTURE_DIR/fixture.ardour" ] || [ "$REPO/tools/make-arbase-fixture.py" -nt "$FIXTURE_DIR/fixture.ardour" ]; then
		rm -rf "$FIXTURE_DIR"
		python3 "$REPO/tools/make-arbase-fixture.py" "$FIXTURE_DIR" >/dev/null
	fi
	rm -rf "$WORK/fixture"   # a second run in the same folder must not load the first run's session state
	cp -r "$FIXTURE_DIR" "$WORK/fixture"
	KEYS_ARG=()
	[ "$MCP" -eq 1 ] && KEYS_ARG=(-k "$KEYS_FILE")
	"$ARDEV" "${KEYS_ARG[@]}" -P "$WORK/fixture/fixture.ardour" >"$OUT/ardour.log" 2>&1 &
else
	KEYS_ARG=()
	[ "$MCP" -eq 1 ] && KEYS_ARG=(-k "$KEYS_FILE")
	"$ARDEV" "${KEYS_ARG[@]}" -P -N "$WORK/shot-session" >"$OUT/ardour.log" 2>&1 &
fi
ARDOUR_PID=$!

# Pick the largest visible window whose name matches. A small dialog can carry
# the same name as the main window, so size decides.
wait_for_window() {
	local pattern="$1" tries=$((WAIT_WINDOW))
	while [ "$tries" -gt 0 ]; do
		local best="" best_area=0 wid w h
		for wid in $(xdotool search --onlyvisible --name "$pattern" 2>/dev/null || true); do
			w=$(xdotool getwindowgeometry --shell "$wid" 2>/dev/null | sed -n 's/^WIDTH=//p')
			h=$(xdotool getwindowgeometry --shell "$wid" 2>/dev/null | sed -n 's/^HEIGHT=//p')
			if [ -n "$w" ] && [ -n "$h" ] && [ $((w * h)) -gt "$best_area" ]; then
				best="$wid"; best_area=$((w * h))
			fi
		done
		if [ -n "$best" ]; then echo "$best"; return 0; fi
		sleep 1
		tries=$((tries - 1))
	done
	return 1
}

MAIN=$(wait_for_window "Arbase|Ardour") || { echo "main window did not appear; see $OUT/ardour.log" >&2; exit 3; }
sleep 3

# The audio setup dialog appears at start-up when no audio engine is running
# (no JACK, ALSA device not started). Press its "Start" button. Coordinates are for
# the 1600x1000 screen used here; with another size they must be changed.
# On the Editor these clicks land outside the window, so they do nothing there.
xdotool mousemove 1011 690 click 1
sleep 15

if [ "$WM" -eq 1 ]; then
	# twm, started after the dialog (its clicks are by coordinates): the main window gets a frame
	# and X focus, so typed text and key presses reach GTK entries (task 5.9)
	twm >/dev/null 2>&1 &
	WM_PID=$!
	sleep 3
fi

# Give the Editor canvas keyboard focus (no window manager, so a click is the only
# way to focus it). The empty canvas area is below the track list.
focus_canvas() { xdotool mousemove 800 500 click 1; sleep 1; }

capture() {  # capture <name>: the whole screen (window-id capture failed, see the task file)
	local f="$OUT/${PREFIX:+$PREFIX-}$1.png"
	# 1.9: a capture that hangs (seen with twm and the Preferences window open) must not stall the run
	if timeout 20 import -window root "$f"; then
		echo "captured $f"
	else
		echo "capture FAILED (import hung or failed, see 1-baseline/9-harness-click-stall.md): $f" >&2
	fi
}

# Park the pointer away from the menubar and let the window finish repainting, so that
# two runs of the same build give the same pixels (the menubar strip differed otherwise).
xdotool mousemove 1550 950
sleep 3
capture editor

focus_canvas
if [ "$SELECT" -eq 1 ]; then
	focus_canvas
	xdotool key ctrl+a   # select all regions (Edit > Select All Objects)
	sleep 1
	capture selected-editor
	xdotool key Escape
fi
if [ -n "$ACTIONS" ]; then
	while read -r verb rest; do
		case "$verb" in
			click)  xdotool mousemove ${rest% *} ${rest#* } click 1; sleep 1 ;;
			rclick) xdotool mousemove ${rest% *} ${rest#* } click 3; sleep 1 ;;
			ctrlclick) set -- $rest; xdotool mousemove $1 $2 keydown ctrl click 1 keyup ctrl; sleep 1 ;;  # ctrlclick X Y: click with Ctrl held (adds a track to the selection)
		scroll) set -- $rest; xdotool mousemove $1 $2; for i in $(seq ${3:-3}); do xdotool click 5; sleep 0.2; done; sleep 1 ;;  # scroll X Y N: wheel down N steps at X Y
		geometry) { xwininfo -root -tree 2>/dev/null | grep "fixture - Ardour\"" | awk '{print $1}' | while read w; do xwininfo -id "$w" | grep -E "Width|Height"; done; } >> "$OUT/geometry.txt" 2>/dev/null || true; sleep 0.5 ;;  # geometry: the main window size, in OUT/geometry.txt (task 4.5)
		dclick) xdotool mousemove ${rest% *} ${rest#* } click --repeat 3 --delay 120 1; sleep 1 ;;
			move)   xdotool mousemove ${rest% *} ${rest#* }; sleep 1 ;;  # enter a button before a click
			drag)   set -- $rest; xdotool mousemove $1 $2 mousedown 1; sleep 0.5; xdotool mousemove --sync $3 $4; sleep 0.5; xdotool mouseup 1; sleep 1 ;;  # drag X1 Y1 X2 Y2
			key)    xdotool key "$rest"; sleep 1 ;;
			type)   xdotool type --delay 90 "$rest"; sleep 1 ;;
			wait)   sleep "$rest" ;;
			shot)   sleep 1; capture "$rest" ;;  # shot NAME: capture the screen at this point of the actions
			capture) capture "$rest" ;;
			mcp)    "$REPO/tools/arbase-mcp.sh" "$MCP_PORT" $rest >>"$OUT/mcp.log" 2>&1; echo "--- mcp $rest" >>"$OUT/mcp.log"; sleep 1 ;;  # mcp TOOL JSON-ARGS
			focus)  xdotool windowfocus --sync "$MAIN" 2>/dev/null || true; sleep 1 ;;
			focusname) w=$(xdotool search --name "$rest" 2>/dev/null | tail -1 || true); [ -n "$w" ] && xdotool windowfocus --sync "$w" 2>/dev/null; sleep 1 ;;  # focusname TITLE: focus the window whose title matches (a dialog without a window manager)  # X input focus: no window manager
			"") ;;
			*) echo "unknown action: $verb" >&2 ;;
		esac
	done < "$ACTIONS"
fi
xdotool key alt+m          # show-mixer (ardour.keys.in)
sleep 3
capture mixer
xdotool key alt+m          # back to the Editor
sleep 2

# 1.9: the Edit > Preferences steps use the no-wm coordinates below. Under --wm the first click (123,11) lands on
# the twm title bar, and the X display stalls. So they run only without the window manager.
if [ "$WM" -eq 0 ]; then
	# Global Preferences is Edit > Preferences (Alt+O opens Session Properties, not this).
	# Coordinates are for the top-left menubar at 1600x1000 with no window manager.
	xdotool mousemove 123 11 click 1      # Edit menu
	sleep 2
	xdotool mousemove 165 643 click 1     # Preferences item (bottom of the Edit menu)
	sleep 4
	xdotool mousemove 63 38 click 1       # Appearance category (UI Style combo lives here)
	sleep 2
	capture preferences
	xdotool key Escape
	sleep 1
else
	echo "preferences shot skipped under --wm (1.9: the no-wm coordinates hit the twm title bar)" >&2
fi

# ---- manifest -----------------------------------------------------------
{
	echo "date: $DATE"
	echo "arbase commit: $(git -C "$REPO" rev-parse --short HEAD)"
	echo "branch: $(git -C "$REPO" branch --show-current)"
	echo "display: $DISPLAY (live: $LIVE)"
	echo "shots: editor mixer preferences"
} > "$OUT/manifest.txt"
echo "done: $OUT"
