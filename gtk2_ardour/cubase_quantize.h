/*
 * Arbase 5.7: the Cubase Quantize Value drop-down (21 entries). See cubase_quantize.cc.
 *
 * Decision (to verify): 1/1, 1/2, 1/4, 1/8, 1/16, 1/32, 1/64, each straight, Dotted and Triplet. Default 1/16.
 * The length is kept exact in ticks (Temporal::ticks_per_beat = 1920). The grid that snaps to it is the
 * nearest Ardour grid; a dotted value uses its straight grid, a triplet uses the matching triplet grid.
 */
#ifndef __gtk2_ardour_cubase_quantize_h__
#define __gtk2_ardour_cubase_quantize_h__

namespace ARDOUR { class Session; }

#include <cstdint>

/* Ticks per quarter note: the same as Temporal::ticks_per_beat. */
const int64_t cubase_quantize_ticks_per_beat = 1920;

/* The number of Quantize Value entries (the spec's 21). */
int cubase_quantize_count ();

/* The entry's label: "1/16", "1/16 Dotted" or "1/16 Triplet". */
char const* cubase_quantize_label (int index);

/* The exact length of the entry in ticks (1920 per quarter note). */
int64_t cubase_quantize_length_ticks (int index);

/* The length in ticks of the nearest Ardour grid, which the editor's grid combo uses for the entry. */
int64_t cubase_quantize_grid_ticks (int index);

/* The Quantize base (Arbase 5.7b part): Bar and Use Quantize measure the values against a 4/4 bar, Beat
 * against one beat (a quarter). They agree in 4/4 with the default; Bar does not follow the meter yet. */
enum CubaseQuantizeBase { CubaseQuantizeBar, CubaseQuantizeBeat, CubaseQuantizeUseValue };
CubaseQuantizeBase cubase_current_quantize_base ();
void cubase_set_quantize_base (CubaseQuantizeBase b);
/* 5.7b: the Bar base follows the meter at the playhead (bar = divisions_per_bar * 4 / note_value quarter notes).
 * Call with the session before a quantize (the Setup dialog does). 4/4 until then. */
void cubase_quantize_follow_meter (ARDOUR::Session*);
char const* cubase_quantize_meter_label ();
char const* cubase_quantize_base_label (CubaseQuantizeBase b);

/* The entry in use (default 1/16). */
int cubase_current_quantize ();
void cubase_set_current_quantize (int index);

#endif /* __gtk2_ardour_cubase_quantize_h__ */
