/*
 * Arbase 5.7: the Cubase Snap Type drop-down. See cubase_snap.h.
 *
 * Cubase's "Events" means the events of the tracks (region boundaries, MIDI notes). Ardour's closest
 * targets are the region start, end and sync points. "Cursor" maps onto Ardour's playhead target, since
 * Ardour has no separate edit-cursor snap target. Both are stand-ins, marked in the 5.7 task file.
 */
#include <cstdint>

#include "cubase_snap.h"

static CubaseSnapType current_snap = CubaseSnapGrid;

char const*
cubase_snap_type_label (CubaseSnapType t)
{
	switch (t) {
	case CubaseSnapGrid:              return "Grid";
	case CubaseSnapRelativeGrid:      return "Relative Grid";
	case CubaseSnapEvents:            return "Events";
	case CubaseSnapShuffle:           return "Shuffle";
	case CubaseSnapCursor:            return "Cursor";
	case CubaseSnapGridCursor:        return "Grid & Cursor";
	case CubaseSnapEventsCursor:      return "Events & Cursor";
	case CubaseSnapEventsGridCursor:  return "Events, Grid & Cursor";
	case CubaseSnapTypeCount:         break;
	}
	return "Grid";
}

void
cubase_snap_targets_for (CubaseSnapType t, bool& marks, bool& playhead, bool& regions)
{
	marks = false;
	playhead = false;
	regions = false;
	switch (t) {
	case CubaseSnapGrid:
	case CubaseSnapRelativeGrid:
	case CubaseSnapShuffle:
		break;
	case CubaseSnapEvents:
		regions = true;
		break;
	case CubaseSnapCursor:
	case CubaseSnapGridCursor:
		playhead = true;
		break;
	case CubaseSnapEventsCursor:
	case CubaseSnapEventsGridCursor:
		regions = true;
		playhead = true;
		break;
	case CubaseSnapTypeCount:
		break;
	}
}

CubaseSnapType
cubase_current_snap_type ()
{
	return current_snap;
}

void
cubase_remember_snap_type (CubaseSnapType t)
{
	current_snap = t;
}

int64_t
cubase_nearest_zero_crossing (float const* data, int64_t n, int64_t pos, int64_t radius)
{
	if (!data || n < 2) {
		return pos;
	}
	/* A crossing at i: the sign of sample i differs from sample i - 1. Search outwards from pos. */
	for (int64_t d = 0; d <= radius; ++d) {
		for (int64_t sign = -1; sign <= 1; sign += 2) {
			int64_t i = pos + sign * d;
			if (i < 1 || i >= n) {
				continue;
			}
			bool const crossing = (data[i - 1] < 0.0f && data[i] >= 0.0f) || (data[i - 1] >= 0.0f && data[i] < 0.0f);
			if (crossing) {
				return i;
			}
		}
	}
	return pos;
}

static bool zero_crossing_on = false;

bool
cubase_zero_crossing_on ()
{
	return zero_crossing_on;
}

void
cubase_set_zero_crossing (bool on)
{
	zero_crossing_on = on;
}
