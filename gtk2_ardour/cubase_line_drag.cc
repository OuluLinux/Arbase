/*
 * Arbase 5.6: the Cubase Line tool drag. See cubase_line_drag.h.
 *
 * The points go through the lane's own line merger (MergeableLine::merge_drawn_line), the same path
 * as Draw mode, so the change is one undoable command ("draw automation").
 */
#include <algorithm>
#include <cmath>

#include "ardour/session.h"

#include "canvas/rectangle.h"

#include "editor.h"
#include "line_merger.h"
#include "mergeable_line.h"

#include "cubase_line_drag.h"

using namespace ArdourCanvas;
using Temporal::timepos_t;

/* Number of points written for one drag. Automation thinning reduces them later if needed. */
static const int shape_point_count = 64;

CubaseLineDrag::CubaseLineDrag (EditingContext& ec, Rectangle& base_rect, CubaseLineShape shape)
	: Drag (ec, &base_rect, Temporal::AudioTime, ec.get_trackview_group ())
	, _base_rect (base_rect)
	, _shape (shape)
	, _press_y (0)
{
}

CubaseLineDrag::~CubaseLineDrag ()
{
}

void
CubaseLineDrag::start_grab (GdkEvent* ev, Gdk::Cursor* c)
{
	Drag::start_grab (ev, c);
	Rect r = _base_rect.item_to_canvas (_base_rect.get ());
	_press_y = std::max (0.0, std::min (r.height (), ev->button.y - r.y0));
}

void
CubaseLineDrag::finished (GdkEvent* ev, bool motion_occured)
{
	if (!motion_occured) {
		return; /* a click draws nothing */
	}

	LineMerger* lm = static_cast<LineMerger*> (_base_rect.get_data ("linemerger"));
	if (!lm) {
		return;
	}

	Rect r = _base_rect.item_to_canvas (_base_rect.get ());
	double release_y = std::max (0.0, std::min (r.height (), ev->button.y - r.y0));

	timepos_t t0 = grab_time ();
	timepos_t t1 = adjusted_current_time (ev, true);
	double y0 = _press_y;
	double y1 = release_y;

	if (t0 == t1) {
		return;
	}

	/* Points must be in time order: a drag from right to left is swapped. */
	if (t1 < t0) {
		std::swap (t0, t1);
		std::swap (y0, y1);
	}

	samplepos_t s0 = t0.samples ();
	samplepos_t s1 = t1.samples ();

	Evoral::ControlList::OrderedPoints points;
	for (int k = 0; k < shape_point_count; ++k) {
		double const f = (double) k / (shape_point_count - 1);
		samplepos_t const s = s0 + (samplepos_t) std::llround ((double) (s1 - s0) * f);
		double const y = y0 + (y1 - y0) * cubase_line_shape_value (_shape, f);
		points.push_back (Evoral::ControlList::OrderedPoint (timepos_t (s), y));
	}

	MergeableLine* ml = lm->make_merger ();
	if (ml) {
		ml->merge_drawn_line (editing_context, *editing_context.session (), points, false);
		delete ml;
	}
}
