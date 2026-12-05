#!/bin/bash
# Task 5.8 table: for each function of the upstream editor toolbar row, the Ardour action that does it, and
# whether the action is registered (gtk2_ardour sources) and reachable from a menu (ardour.menus.in) or a key
# (ardour.keys.in). A function with no action cannot be reached once the row is hidden: it is listed MISSING.
# Usage: tools/arbase-toolbar-actions.sh   (run from the repository; prints one line per function)
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
SRC="$REPO/gtk2_ardour"

# function | action name (group as registered) | note
rows='
Edit mode (cycle Slide/Lock/Ripple)|cycle-edit-mode|key 1
Edit mode (Slide, drop-down in Cubase row)|set-edit-slide|drop-down (5.8)
Edit point (cycle Playhead/Mouse)|cycle-edit-point|key 2 and menu
Edit point (drop-down in Cubase row)|edit-at-playhead|drop-down (5.8)
Zoom focus Left|zoom-focus-left|
Zoom focus Right|zoom-focus-right|
Zoom to session|zoom-to-session|
Nudge later|nudge-forward|
Nudge earlier|nudge-backward|
Shrink tracks|shrink-tracks|
Expand tracks|expand-tracks|
Visible tracks (fit selected)|fit_selected_tracks|no menu or key, see task file
Follow playhead|toggle-follow-playhead|
Follow edits|ToggleFollowEdits|Transport group
Editor list (Window)|show-editor-list|
Stretch markers (Adjust Markers)|NONE|checkbox only, no action
'
printf "%-34s %-26s %-10s %-10s\n" "FUNCTION" "ACTION" "REGISTERED" "MENU/KEY"
echo "$rows" | while IFS='|' read -r fn act note; do
	[ -z "$fn" ] && continue
	if [ "$act" = "NONE" ]; then
		printf "%-34s %-26s %-10s %-10s  %s\n" "$fn" "-" "no" "MISSING" "$note"
		continue
	fi
	reg=no
	grep -rq "\"$act\"" "$SRC"/*.cc 2>/dev/null && reg=yes
	mk=no
	grep -q "$act" "$SRC/ardour.menus.in" "$SRC/ardour.keys.in" 2>/dev/null && mk=yes
	# the Window menu toggle and the Transport actions are reached through their own menu entries too
	status=$mk
	[ "$reg" = yes ] && [ "$mk" = no ] && status="registered-only"
	printf "%-34s %-26s %-10s %-10s  %s\n" "$fn" "$act" "$reg" "$status" "$note"
done
