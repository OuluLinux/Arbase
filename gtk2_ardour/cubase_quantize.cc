/*
 * Arbase 5.7: the Quantize Value entries. See cubase_quantize.h.
 *
 * Lengths: a 1/N note is 4/N beats = 7680/N ticks. Dotted is 1.5 times that, triplet 2/3 of it.
 *
 * Grids (Ardour's GridType, as lengths in ticks): Bar 7680, Beat 1920, Div2 960, Div4 480, Div8 240,
 * Div16 120 (straight); Div3 640, Div6 320, Div12 160, Div24 80 (triplet). A straight entry uses the
 * straight grid of the same length (1/2 has no grid of its own, so it uses Beat, the nearest one). A dotted
 * entry uses its straight value. A triplet uses the triplet grid of the same length when there is one, else
 * the nearest grid of any kind (1/4 Triplet uses Div2, 1/1 and 1/2 Triplet use Bar and Beat).
 */
#include <cstdio>
#include <cstdlib>

#include "ardour/session.h"
#include "temporal/tempo.h"

#include "cubase_quantize.h"

namespace {

enum Kind { Straight, Dotted, Triplet };

const int64_t base_notes[] = { 1, 2, 4, 8, 16, 32, 64 };
const int base_count = sizeof (base_notes) / sizeof (base_notes[0]);

const int64_t grid_candidates[] = { 7680, 1920, 960, 480, 240, 120, 640, 320, 160, 80 };
const int grid_candidate_count = sizeof (grid_candidates) / sizeof (grid_candidates[0]);

void
split (int index, int& base, Kind& kind)
{
	if (index < 0 || index >= base_count * 3) {
		index = 4 * 3; /* 1/16 */
	}
	base = index / 3;
	kind = (Kind) (index % 3);
}

} // namespace

int
cubase_quantize_count ()
{
	return base_count * 3;
}

static CubaseQuantizeBase quantize_base = CubaseQuantizeBar;

/* 5.7b: the length of a bar in ticks and the meter it comes from (4/4 until cubase_quantize_follow_meter) */
static int64_t bar_ticks = 4 * cubase_quantize_ticks_per_beat;
static int meter_divisions = 4;
static int meter_note_value = 4;

CubaseQuantizeBase
cubase_current_quantize_base ()
{
	return quantize_base;
}

void
cubase_set_quantize_base (CubaseQuantizeBase b)
{
	quantize_base = b;
}

char const*
cubase_quantize_base_label (CubaseQuantizeBase b)
{
	switch (b) {
	case CubaseQuantizeBar: return "Bar";
	case CubaseQuantizeBeat: return "Beat";
	case CubaseQuantizeUseValue: return "Use Quantize";
	}
	return "Bar";
}

int64_t
cubase_quantize_length_ticks (int index)
{
	int base;
	Kind kind;
	split (index, base, kind);
	/* a straight 1/N note: N of them make a bar (4 beats), or one beat when the base is Beat */
	int64_t const measure = quantize_base == CubaseQuantizeBeat ? cubase_quantize_ticks_per_beat : bar_ticks;
	int64_t ticks = measure / base_notes[base];
	if (kind == Dotted) {
		ticks = ticks * 3 / 2;
	} else if (kind == Triplet) {
		ticks = ticks * 2 / 3;
	}
	return ticks;
}

char const*
cubase_quantize_label (int index)
{
	static char buf[32];
	int base;
	Kind kind;
	split (index, base, kind);
	static const char* names[] = { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" };
	static const char* suffix[] = { "", " Dotted", " Triplet" };
	snprintf (buf, sizeof (buf), "%s%s", names[base], suffix[kind]);
	return buf;
}

int64_t
cubase_quantize_grid_ticks (int index)
{
	int base;
	Kind kind;
	split (index, base, kind);
	int64_t const len = cubase_quantize_length_ticks (index);

	if (kind == Dotted) {
		/* a dotted value snaps to its straight grid */
		return cubase_quantize_grid_ticks (base * 3);
	}
	if (kind == Triplet) {
		/* the matching triplet grid, when there is one */
		for (int i = 6; i < grid_candidate_count; ++i) {
			if (grid_candidates[i] == len) {
				return len;
			}
		}
	}
	/* otherwise the nearest grid, by length (straight entries are exact matches, except 1/2, which goes to Beat) */
	int64_t best = grid_candidates[0];
	for (int i = 0; i < grid_candidate_count; ++i) {
		if (std::llabs (grid_candidates[i] - len) < std::llabs (best - len)) {
			best = grid_candidates[i];
		}
	}
	return best;
}

namespace {
int current_quantize = 4 * 3; /* 1/16 straight */
}

int
cubase_current_quantize ()
{
	return current_quantize;
}

void
cubase_set_current_quantize (int index)
{
	current_quantize = (index < 0 || index >= cubase_quantize_count ()) ? 4 * 3 : index;
}

void
cubase_quantize_follow_meter (ARDOUR::Session* s)
{
	if (!s) {
		return;
	}
	/* the meter at the playhead; a bar of d/n is d * 4 / n quarter notes */
	Temporal::TempoMetric const metric = Temporal::TempoMap::use ()->metric_at (Temporal::timepos_t (s->audible_sample ()));
	meter_divisions = metric.meter ().divisions_per_bar ();
	meter_note_value = metric.meter ().note_value ();
	if (meter_divisions > 0 && meter_note_value > 0) {
		bar_ticks = (int64_t) meter_divisions * 4 * cubase_quantize_ticks_per_beat / meter_note_value;
	}
}

char const*
cubase_quantize_meter_label ()
{
	static char buf[16];
	snprintf (buf, sizeof (buf), "%d/%d", meter_divisions, meter_note_value);
	return buf;
}
