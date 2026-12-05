/*
 * Arbase 5.6: the Cubase Line tool drag. Drag across an automation lane: the chosen shape is written
 * into that lane from the press point to the release point. See cubase_line_drag.cc.
 */
#ifndef __gtk2_ardour_cubase_line_drag_h__
#define __gtk2_ardour_cubase_line_drag_h__

#include "editor_drag.h"
#include "cubase_line_shape.h"

class CubaseLineDrag : public Drag
{
public:
	CubaseLineDrag (EditingContext&, ArdourCanvas::Rectangle& base_rect, CubaseLineShape shape);
	~CubaseLineDrag ();

	void start_grab (GdkEvent*, Gdk::Cursor* c = 0);
	void motion (GdkEvent*, bool) {}
	void finished (GdkEvent*, bool motion_occured);
	void aborted (bool) {}

private:
	ArdourCanvas::Rectangle& _base_rect; /* the lane's base rectangle; we do not own it */
	CubaseLineShape _shape;
	double _press_y; /* press position in the lane's coordinates */
};

#endif /* __gtk2_ardour_cubase_line_drag_h__ */
