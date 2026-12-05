#!/bin/bash
# Task 5.7 check for the Quantize Value entries: compiles gtk2_ardour/cubase_quantize.cc on its own and checks
# the count, labels, exact lengths and grid targets. No GUI is needed. Exit 0 if all pass.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-/tmp}/arbase-quant.XXXXXX")
trap 'rm -rf "$TMP"' EXIT

cat > "$TMP/check.cc" <<'CC'
#include <cstdio>
#include <cstring>
#include "cubase_quantize.h"

static int fails = 0;
static void expect (bool ok, const char* what) {
	printf ("%s %s\n", ok ? "PASS" : "FAIL", what);
	if (!ok) fails++;
}

int main () {
	expect (cubase_quantize_count () == 21, "21 Quantize Value entries");
	expect (strcmp (cubase_quantize_label (0), "1/1") == 0 && strcmp (cubase_quantize_label (1), "1/1 Dotted") == 0
	        && strcmp (cubase_quantize_label (2), "1/1 Triplet") == 0, "the first three labels: 1/1, 1/1 Dotted, 1/1 Triplet");
	expect (strcmp (cubase_quantize_label (cubase_current_quantize ()), "1/16") == 0, "the default is 1/16 (straight)");
	expect (strcmp (cubase_quantize_label (20), "1/64 Triplet") == 0, "the last label is 1/64 Triplet");

	/* exact lengths, 1920 ticks per quarter note */
	expect (cubase_quantize_length_ticks (12) == 480, "1/16 is 480 ticks");
	expect (cubase_quantize_length_ticks (13) == 720, "1/16 Dotted is 720 ticks");
	expect (cubase_quantize_length_ticks (14) == 320, "1/16 Triplet is 320 ticks");
	expect (cubase_quantize_length_ticks (0) == 7680 && cubase_quantize_length_ticks (1) == 11520, "1/1 is 7680, dotted 11520");
	expect (strcmp (cubase_quantize_label (6), "1/4") == 0 && strcmp (cubase_quantize_label (3), "1/2") == 0, "index = 3 * base + kind: 1/2 is 3, 1/4 is 6");
	expect (cubase_quantize_length_ticks (2) == 5120, "1/1 Triplet is 5120 ticks (8/3 beats)");
	expect (cubase_quantize_length_ticks (20) == 80, "1/64 Triplet is 80 ticks");

	/* grid targets: straight to the same grid, dotted to the straight grid, triplet to the matching triplet */
	expect (cubase_quantize_grid_ticks (12) == 480, "1/16 snaps to the 1/16 grid (Div4)");
	expect (cubase_quantize_grid_ticks (13) == 480, "1/16 Dotted snaps to the straight 1/16 grid");
	expect (cubase_quantize_grid_ticks (14) == 320, "1/16 Triplet snaps to the triplet 1/16 grid (Div6)");
	expect (cubase_quantize_grid_ticks (9) == 960, "1/8 snaps to Div2");
	expect (cubase_quantize_grid_ticks (6) == 1920, "1/4 snaps to Beat");
	expect (cubase_quantize_grid_ticks (3) == 1920, "1/2 snaps to Beat (nearest of Beat and Bar)");
	expect (cubase_quantize_grid_ticks (5) == 1920, "1/2 Triplet snaps to Beat (nearest)");

	cubase_set_current_quantize (20);
	expect (cubase_current_quantize () == 20, "the chosen entry is remembered");
	cubase_set_current_quantize (99);
	expect (cubase_current_quantize () == 12, "an out-of-range index falls back to 1/16");
	return fails ? 1 : 0;
}
CC

g++ -std=c++11 -Wall -I"$REPO/gtk2_ardour" "$TMP/check.cc" "$REPO/gtk2_ardour/cubase_quantize.cc" -o "$TMP/check" || { echo "FAIL build"; exit 1; }
"$TMP/check"
