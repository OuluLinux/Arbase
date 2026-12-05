/*
 * Arbase 5.7: Snap to Zero Crossing for region drags (the Ardour-facing part; the finder is in cubase_snap.cc).
 */
#ifndef __gtk2_ardour_cubase_region_snap_h__
#define __gtk2_ardour_cubase_region_snap_h__

#include <memory>

#include "ardour/region.h"
#include "temporal/timeline.h"

/* The drop position with the region's first zero crossing on it (Zero X on, Classic style); pending unchanged otherwise. */
Temporal::timepos_t cubase_zero_crossing_drop (Temporal::timepos_t const& pending, std::shared_ptr<ARDOUR::Region> region);

#endif /* __gtk2_ardour_cubase_region_snap_h__ */
