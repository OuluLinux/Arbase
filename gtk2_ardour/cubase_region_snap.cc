/*
 * Arbase 5.7: Snap to Zero Crossing for region drags. See cubase_region_snap.h.
 */
#include <vector>

#include "ardour/audioregion.h"

#include "cubase_region_snap.h"
#include "cubase_snap.h"
#include "cubase_ui_style.h"

using namespace ARDOUR;
using Temporal::timepos_t;
using Temporal::timecnt_t;

/*  Snap to Zero Crossing for region drags. The region's first zero crossing (searched in its own
 * samples, a few ms in) is placed on the drop point: the region moves so that crossing lands at pending.
 * Returns pending unchanged when the toggle is off, the region is not audio, or there is no crossing near the start. */
timepos_t
cubase_zero_crossing_drop (timepos_t const& pending, std::shared_ptr<Region> region)
{
	if (!cubase_ui_style_active () || !cubase_zero_crossing_on ()) {
		return pending;
	}
	std::shared_ptr<AudioRegion> ar = std::dynamic_pointer_cast<AudioRegion> (region);
	if (!ar) {
		return pending;
	}
	samplecnt_t const radius = 256;
	samplecnt_t const window = radius + 1;
	std::vector<Sample> buf (window);
	samplecnt_t got = ar->read (buf.data (), 0, window, 0);
	if (got < 2) {
		return pending;
	}
	int64_t const k = cubase_nearest_zero_crossing (buf.data (), got, 1, radius);
	/* k == 1 is also what the finder returns when it finds nothing: check that sample 1 really crosses */
	bool const crosses = (buf[0] < 0.0f && buf[1] >= 0.0f) || (buf[0] >= 0.0f && buf[1] < 0.0f);
	if (k == 1 && !crosses) {
		return pending;
	}
	return pending.earlier (timecnt_t (k));
}
