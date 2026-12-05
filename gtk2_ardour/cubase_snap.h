/*
 * Arbase 5.7: the Cubase Snap Type drop-down, mapped onto Ardour's snap targets. See cubase_snap.cc.
 */
#ifndef __gtk2_ardour_cubase_snap_h__
#define __gtk2_ardour_cubase_snap_h__

#include <cstdint>

/* The eight Snap Type entries of the Cubase 5 Scroll & Snap section, in spec order. */
enum CubaseSnapType {
	CubaseSnapGrid,
	CubaseSnapRelativeGrid,
	CubaseSnapEvents,
	CubaseSnapShuffle,
	CubaseSnapCursor,
	CubaseSnapGridCursor,
	CubaseSnapEventsCursor,
	CubaseSnapEventsGridCursor,
	CubaseSnapTypeCount
};

/* The entry's label as the spec writes it. */
char const* cubase_snap_type_label (CubaseSnapType t);

/* Which Ardour snap targets the entry turns on. Grid itself is the editor's grid type (not a target),
 * so grid entries turn all three targets off; the grid combo still decides the grid.
 * Relative Grid and Shuffle have no Ardour counterpart yet: they behave as Grid (see the 5.7 notes). */
void cubase_snap_targets_for (CubaseSnapType t, bool& marks, bool& playhead, bool& regions);

/* The entry last applied (Grid at start-up). The toolbar applies it to the Ardour settings. */
CubaseSnapType cubase_current_snap_type ();
void cubase_remember_snap_type (CubaseSnapType t);

/* Snap to Zero Crossing (Arbase 5.7, NEW: Ardour has no such option). The sample index nearest to pos,
 * within +-radius, where the signal changes sign; pos itself when there is none. */
int64_t cubase_nearest_zero_crossing (float const* data, int64_t n, int64_t pos, int64_t radius);

/* The Zero X toggle (Arbase 5.7): when on, region drags land the region's first zero crossing on the drop point. */
bool cubase_zero_crossing_on ();
void cubase_set_zero_crossing (bool on);

#endif /* __gtk2_ardour_cubase_snap_h__ */
