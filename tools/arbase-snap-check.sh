#!/bin/bash
# Task 5.7 check for the Snap Type entries: compiles gtk2_ardour/cubase_snap.cc on its own and checks the
# eight labels (spec order) and the snap targets each one turns on. No GUI is needed. Exit 0 if all pass.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-/tmp}/arbase-snap.XXXXXX")
trap 'rm -rf "$TMP"' EXIT

cat > "$TMP/check.cc" <<'CC'
#include <cstdio>
#include <cstring>
#include "cubase_snap.h"

static int fails = 0;
static void expect (bool ok, const char* what) {
	printf ("%s %s\n", ok ? "PASS" : "FAIL", what);
	if (!ok) fails++;
}

int main () {
	const char* labels[] = { "Grid", "Relative Grid", "Events", "Shuffle", "Cursor", "Grid & Cursor", "Events & Cursor", "Events, Grid & Cursor" };
	bool labels_ok = CubaseSnapTypeCount == 8;
	for (int i = 0; i < 8 && labels_ok; ++i) {
		labels_ok = strcmp (cubase_snap_type_label ((CubaseSnapType) i), labels[i]) == 0;
	}
	expect (labels_ok, "the eight Snap Type labels, in spec order");

	bool m, p, r;
	cubase_snap_targets_for (CubaseSnapGrid, m, p, r);
	expect (!m && !p && !r, "Grid turns off markers, playhead and regions (the grid combo decides the grid)");
	cubase_snap_targets_for (CubaseSnapEvents, m, p, r);
	expect (!m && !p && r, "Events turns on the region boundaries only");
	cubase_snap_targets_for (CubaseSnapCursor, m, p, r);
	expect (!m && p && !r, "Cursor turns on the playhead target only");
	cubase_snap_targets_for (CubaseSnapEventsCursor, m, p, r);
	expect (!m && p && r, "Events & Cursor turns on regions and playhead");
	cubase_snap_targets_for (CubaseSnapEventsGridCursor, m, p, r);
	expect (!m && p && r, "Events, Grid & Cursor turns on regions and playhead (grid from the grid combo)");
	cubase_snap_targets_for (CubaseSnapRelativeGrid, m, p, r);
	expect (!m && !p && !r, "Relative Grid behaves as Grid until it is built (see the 5.7 notes)");
	cubase_snap_targets_for (CubaseSnapShuffle, m, p, r);
	expect (!m && !p && !r, "Shuffle behaves as Grid until it is built (see the 5.7 notes)");

	/* snap to zero crossing: the signal 0 -1 -2 1 2 ... crosses between index 1 and 2 (sign change) */
	float const sig[] = { 0.5f, 0.4f, -0.2f, -0.6f, 0.3f, 0.8f, -0.1f };
	expect (cubase_nearest_zero_crossing (sig, 7, 0, 10) == 2, "the first crossing after the start is at sample 2");
	expect (cubase_nearest_zero_crossing (sig, 7, 4, 10) == 4, "a position on a crossing stays put");
	expect (cubase_nearest_zero_crossing (sig, 7, 5, 0) == 5, "radius 0 and no crossing at the position: the position is kept");
	expect (cubase_nearest_zero_crossing (sig, 7, 5, 1) == 4, "radius 1 from sample 5 finds the crossing at 4");
	expect (cubase_nearest_zero_crossing (sig, 7, 6, 10) == 6, "from the end the nearest crossing is at 6 (sample 5 to 6)");
	expect (cubase_nearest_zero_crossing (sig, 7, 3, 10) == 2, "from sample 3 the crossings at 2 and 4 are both one away; the earlier one (2) wins");

	cubase_remember_snap_type (CubaseSnapCursor);
	expect (cubase_current_snap_type () == CubaseSnapCursor, "the chosen type is remembered");
	return fails ? 1 : 0;
}
CC

g++ -std=c++11 -Wall -I"$REPO/gtk2_ardour" "$TMP/check.cc" "$REPO/gtk2_ardour/cubase_snap.cc" -o "$TMP/check" || { echo "FAIL build"; exit 1; }
"$TMP/check"
