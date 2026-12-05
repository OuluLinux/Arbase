/*
 * Arbase 5.6: shapes for the Cubase Line tool (Line, Parabola, Sine, Triangle, Square).
 * The shape is a curve from a start value to an end value. See cubase_line_shape.cc.
 */
#ifndef __gtk2_ardour_cubase_line_shape_h__
#define __gtk2_ardour_cubase_line_shape_h__

enum CubaseLineShape {
	CubaseLineStraight,
	CubaseLineParabola,
	CubaseLineSine,
	CubaseLineTriangle,
	CubaseLineSquare
};

/* The value of the shape at t in [0,1], where 0 is the start point and 1 the end point.
 * The result is in [0,1], so it can be scaled to any range between the two end values. */
double cubase_line_shape_value (CubaseLineShape shape, double t);

/* The shape the Line tool draws with (set from the Line button's sub-menu). Default: Line. */
CubaseLineShape cubase_current_line_shape ();
void cubase_set_current_line_shape (CubaseLineShape shape);

#endif /* __gtk2_ardour_cubase_line_shape_h__ */
