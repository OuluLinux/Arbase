#!/bin/bash
# Task 5.6 check for the Cubase Line shapes: compiles gtk2_ardour/cubase_line_shape.cc on its own and
# checks the curve values. No GUI is needed. Prints PASS or FAIL; exit 0 if it passes.
set -u
REPO=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-/tmp}/arbase-line-shape.XXXXXX")
trap 'rm -rf "$TMP"' EXIT

cat > "$TMP/check.cc" <<'EOF'
#include <cmath>
#include <cstdio>
#include "cubase_line_shape.h"

static int fails = 0;
static void expect (bool ok, const char* what) {
	printf ("%s %s\n", ok ? "PASS" : "FAIL", what);
	if (!ok) fails++;
}

int main () {
	const CubaseLineShape shapes[] = { CubaseLineStraight, CubaseLineParabola, CubaseLineSine, CubaseLineTriangle, CubaseLineSquare };
	const char* names[] = { "Line", "Parabola", "Sine", "Triangle", "Square" };
	for (int i = 0; i < 5; ++i) {
		bool in_range = true;
		for (int k = 0; k <= 100; ++k) {
			double v = cubase_line_shape_value (shapes[i], k / 100.0);
			if (v < 0.0 || v > 1.0 || std::isnan (v)) in_range = false;
		}
		char buf[96];
		snprintf (buf, sizeof buf, "%s stays within 0..1", names[i]);
		expect (in_range, buf);
	}
	expect (cubase_line_shape_value (CubaseLineStraight, 0.5) == 0.5, "Line is linear at the midpoint");
	expect (cubase_line_shape_value (CubaseLineParabola, 0.5) == 0.25, "Parabola at the midpoint is 0.25");
	expect (std::fabs (cubase_line_shape_value (CubaseLineSine, 0.5) - 0.5) < 1e-12, "Sine at the midpoint is 0.5");
	expect (cubase_line_shape_value (CubaseLineTriangle, 0.5) == 1.0, "Triangle peaks at the midpoint");
	expect (cubase_line_shape_value (CubaseLineSquare, 0.25) == 0.0 && cubase_line_shape_value (CubaseLineSquare, 0.75) == 1.0, "Square steps at the midpoint");
	expect (cubase_line_shape_value (CubaseLineStraight, -1.0) == 0.0 && cubase_line_shape_value (CubaseLineStraight, 2.0) == 1.0, "inputs outside 0..1 are clamped");
	return fails ? 1 : 0;
}
EOF

g++ -std=c++11 -Wall -I"$REPO/gtk2_ardour" "$TMP/check.cc" "$REPO/gtk2_ardour/cubase_line_shape.cc" -o "$TMP/check" || { echo "FAIL build"; exit 1; }
"$TMP/check"
