/*
 * Arbase: original vector icons for the Classic Arranger edit tools (task 4.3).
 *
 * The designs are ours, drawn from the tool roles in the Cubase 5 specs
 * (cubase5_main_window.md, Edit tools). They are not copied from any Steinberg artwork.
 * Author: Arbase project (Claude Haiku 5.5, 2026-12-04). Drawn in code, no image files.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour. It depends on cairo only, so it can be tested alone.
 */

#ifndef __libwidgets_cubase_icons_h__
#define __libwidgets_cubase_icons_h__

#include <stdint.h>
#include <cairo.h>

/** Tool indices, in this order. ardour_icon.cc maps the Cubase* enum values to them. */
enum CubaseToolIndex {
	CubaseIndexObject = 0,
	CubaseIndexRange,
	CubaseIndexSplit,
	CubaseIndexGlue,
	CubaseIndexErase,
	CubaseIndexZoom,
	CubaseIndexMute,
	CubaseIndexTimeWarp,
	CubaseIndexDraw,
	CubaseIndexLine,
	CubaseIndexScrub,
	CubaseIndexColorize,
	CubaseIndexPower,           /* toolbar items (4.6) */
	CubaseIndexDelayComp,
	CubaseIndexInspector,
	CubaseIndexInfoLine,
	CubaseIndexOverview,
	CubaseIndexPool,
	CubaseIndexMixer,
	CubaseIndexAutomation,
	CubaseIndexAutoScroll,
	CubaseIndexSuspendScroll,
	CubaseIndexSnap,
	CubaseIndexSnapZero,
	CubaseIndexColorSwatch,
	CubaseIndexCount
};

/** Draw one tool icon centred in width x height.
 *  @param rgba foreground colour as 0xRRGGBBAA
 */
void cubase_icon_draw (cairo_t* cr, int index, int width, int height, uint32_t rgba);

#endif
