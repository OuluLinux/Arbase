/*
 * Arbase 5.6: shapes for the Cubase Line tool. See cubase_line_shape.h.
 * The Cubase specs do not give the curve formulas. These are stand-ins, marked "to verify".
 */
#include <cmath>

#include "cubase_line_shape.h"

static CubaseLineShape current_shape = CubaseLineStraight;

CubaseLineShape
cubase_current_line_shape ()
{
	return current_shape;
}

void
cubase_set_current_line_shape (CubaseLineShape shape)
{
	current_shape = shape;
}

double
cubase_line_shape_value (CubaseLineShape shape, double t)
{
	if (t < 0.0) {
		t = 0.0;
	} else if (t > 1.0) {
		t = 1.0;
	}

	switch (shape) {
	case CubaseLineStraight:
		return t;
	case CubaseLineParabola:
		return t * t;
	case CubaseLineSine:
		/* one half-cycle, eased in and out: 0 at the start, 1 at the end */
		return 0.5 - 0.5 * std::cos (M_PI * t);
	case CubaseLineTriangle:
		/* rises to 1 at the middle and falls back to 0 at the end */
		return t < 0.5 ? 2.0 * t : 2.0 - 2.0 * t;
	case CubaseLineSquare:
		/* steps from 0 to 1 at the middle */
		return t < 0.5 ? 0.0 : 1.0;
	}
	return t;
}
