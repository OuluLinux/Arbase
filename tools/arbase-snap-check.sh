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

	cubase_remember_snap_type (CubaseSnapCursor);
	expect (cubase_current_snap_type () == CubaseSnapCursor, "the chosen type is remembered");
	return fails ? 1 : 0;
}
CC

g++ -std=c++11 -Wall -I"$REPO/gtk2_ardour" "$TMP/check.cc" "$REPO/gtk2_ardour/cubase_snap.cc" -o "$TMP/check" || { echo "FAIL build"; exit 1; }
"$TMP/check"
