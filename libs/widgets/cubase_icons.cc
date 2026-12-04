/*
 * Arbase: original vector icons for the Classic Arranger edit tools. See cubase_icons.h.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#include <algorithm>
#include <cmath>
#include "cubase_icons.h"

namespace {

/* Every icon is drawn in a square of side s, centred at (cx, cy). The outline is black
 * and the fill/stroke is the foreground colour, as in the other Ardour icons. */
struct Frame {
	cairo_t* cr;
	double cx, cy, s, lw;
	uint32_t rgba;

	void fg () {
		cairo_set_source_rgba (cr, ((rgba >> 24) & 0xff) / 255.0, ((rgba >> 16) & 0xff) / 255.0,
		                       ((rgba >> 8) & 0xff) / 255.0, (rgba & 0xff) / 255.0);
	}
	void black () { cairo_set_source_rgba (cr, 0, 0, 0, 1.0); }
	/* x, y in units of s, relative to the centre */
	void pt (double x, double y, bool move) {
		double px = cx + x * s, py = cy + y * s;
		if (move) cairo_move_to (cr, px, py); else cairo_line_to (cr, px, py);
	}
	void stroke_outlined () {
		cairo_set_line_width (cr, lw + 1.5);
		black ();
		cairo_stroke_preserve (cr);
		cairo_set_line_width (cr, lw);
		fg ();
		cairo_stroke (cr);
	}
	void fill_outlined () {
		cairo_set_line_width (cr, 1.5);
		black ();
		cairo_stroke_preserve (cr);
		fg ();
		cairo_fill (cr);
	}
};

} // namespace

void
cubase_icon_draw (cairo_t* cr, int index, int width, int height, uint32_t rgba)
{
	Frame f;
	f.cr = cr;
	f.cx = width / 2.0;
	f.cy = height / 2.0;
	f.s = std::min (width, height) * 0.8 / 2.0;   /* half side of the icon box */
	f.lw = std::max (1.0, std::min (width, height) * 0.06);
	f.rgba = rgba;
	cairo_save (cr);
	cairo_set_line_cap (cr, CAIRO_LINE_CAP_ROUND);
	cairo_set_line_join (cr, CAIRO_LINE_JOIN_ROUND);

	switch (index) {
	case CubaseIndexObject:   /* arrow pointer */
		f.pt (-0.7, -1.0, true); f.pt (0.7, 0.1, false); f.pt (0.1, 0.2, false);
		f.pt (0.5, 0.9, false); f.pt (0.2, 1.0, false); f.pt (-0.1, 0.4, false);
		f.pt (-0.5, 0.7, false); cairo_close_path (cr);
		f.fill_outlined ();
		break;
	case CubaseIndexRange:    /* dashed rectangle */
		{
			double dash[] = { f.s * 0.35, f.s * 0.2 };
			cairo_set_dash (cr, dash, 2, 0);
			cairo_rectangle (cr, f.cx - f.s * 0.9, f.cy - f.s * 0.7, f.s * 1.8, f.s * 1.4);
			f.stroke_outlined ();
			cairo_set_dash (cr, 0, 0, 0);
		}
		break;
	case CubaseIndexSplit:    /* vertical cut line with a gap */
		f.pt (0, -1.0, true); f.pt (0, -0.15, false); f.stroke_outlined ();
		f.pt (0, 0.15, true); f.pt (0, 1.0, false); f.stroke_outlined ();
		f.pt (-0.45, -0.45, true); f.pt (0.45, -0.45, false); f.stroke_outlined ();
		break;
	case CubaseIndexGlue:     /* two blocks joined by a bar */
		cairo_rectangle (cr, f.cx - f.s * 1.0, f.cy - f.s * 0.6, f.s * 0.8, f.s * 1.2); f.fill_outlined ();
		cairo_rectangle (cr, f.cx + f.s * 0.2, f.cy - f.s * 0.6, f.s * 0.8, f.s * 1.2); f.fill_outlined ();
		f.pt (-0.2, 0, true); f.pt (0.2, 0, false); f.stroke_outlined ();
		break;
	case CubaseIndexErase:    /* eraser: tilted block with a band */
		cairo_save (cr);
		cairo_translate (cr, f.cx, f.cy);
		cairo_rotate (cr, -0.6);
		cairo_rectangle (cr, -f.s * 0.8, -f.s * 0.5, f.s * 1.6, f.s * 1.0);
		f.fill_outlined ();
		cairo_restore (cr);
		f.pt (-0.5, 0.85, true); f.pt (0.7, 0.85, false); f.stroke_outlined ();
		break;
	case CubaseIndexZoom:     /* magnifier */
		cairo_arc (cr, f.cx - f.s * 0.15, f.cy - f.s * 0.15, f.s * 0.6, 0, 2 * M_PI);
		f.fill_outlined ();
		f.pt (0.3, 0.3, true); f.pt (0.9, 0.9, false); f.stroke_outlined ();
		break;
	case CubaseIndexMute:     /* circle with a slash */
		cairo_arc (cr, f.cx, f.cy, f.s * 0.85, 0, 2 * M_PI);
		f.fill_outlined ();
		f.pt (-0.6, 0.6, true); f.pt (0.6, -0.6, false); f.stroke_outlined ();
		break;
	case CubaseIndexTimeWarp: /* two edges with a double arrow between */
		f.pt (-0.9, -1.0, true); f.pt (-0.9, 1.0, false); f.stroke_outlined ();
		f.pt (0.9, -1.0, true); f.pt (0.9, 1.0, false); f.stroke_outlined ();
		f.pt (-0.7, 0, true); f.pt (0.7, 0, false); f.stroke_outlined ();
		f.pt (0.7, 0, true); f.pt (0.45, -0.2, false); f.pt (0.45, 0.2, false); f.pt (0.7, 0, false);
		f.fill_outlined ();
		break;
	case CubaseIndexDraw:     /* pencil: tip at lower left, rotated 45 degrees */
		cairo_save (cr);
		cairo_translate (cr, f.cx, f.cy);
		cairo_rotate (cr, -M_PI / 4);
		cairo_move_to (cr, -f.s * 1.0, 0);
		cairo_line_to (cr, -f.s * 0.1, -f.s * 0.28);
		cairo_line_to (cr, -f.s * 0.1, f.s * 0.28);
		cairo_close_path (cr);
		f.fill_outlined ();
		cairo_rectangle (cr, -f.s * 0.1, -f.s * 0.28, f.s * 0.8, f.s * 0.56);
		f.fill_outlined ();
		cairo_rectangle (cr, f.s * 0.7, -f.s * 0.28, f.s * 0.25, f.s * 0.56);
		f.fill_outlined ();
		cairo_restore (cr);
		break;
	case CubaseIndexLine:     /* diagonal line with two end points */
		f.pt (-0.8, 0.8, true); f.pt (0.8, -0.8, false); f.stroke_outlined ();
		cairo_arc (cr, f.cx - f.s * 0.8, f.cy + f.s * 0.8, f.s * 0.2, 0, 2 * M_PI); f.fill_outlined ();
		cairo_arc (cr, f.cx + f.s * 0.8, f.cy - f.s * 0.8, f.s * 0.2, 0, 2 * M_PI); f.fill_outlined ();
		break;
	case CubaseIndexScrub:    /* speaker with a sound arc */
		f.pt (-1.0, -0.3, true); f.pt (-0.5, -0.3, false); f.pt (0.0, -0.8, false);
		f.pt (0.0, 0.8, false); f.pt (-0.5, 0.3, false); f.pt (-1.0, 0.3, false);
		cairo_close_path (cr); f.fill_outlined ();
		cairo_arc (cr, f.cx + f.s * 0.1, f.cy, f.s * 0.6, -0.8, 0.8); f.stroke_outlined ();
		break;
	case CubaseIndexColorize: /* drop */
		cairo_move_to (cr, f.cx, f.cy - f.s * 1.0);
		cairo_curve_to (cr, f.cx + f.s * 0.9, f.cy - f.s * 0.1, f.cx + f.s * 0.8, f.cy + f.s * 0.8,
		                f.cx, f.cy + f.s * 0.8);
		cairo_curve_to (cr, f.cx - f.s * 0.8, f.cy + f.s * 0.8, f.cx - f.s * 0.9, f.cy - f.s * 0.1,
		                f.cx, f.cy - f.s * 1.0);
		cairo_close_path (cr);
		f.fill_outlined ();
		break;
	case CubaseIndexPower:    /* power symbol: ring open at the top, with a stem */
		cairo_arc (cr, f.cx, f.cy + f.s * 0.1, f.s * 0.75, -M_PI / 2 + 0.5, -M_PI / 2 + 2 * M_PI - 0.5);
		f.stroke_outlined ();
		f.pt (0, -1.0, true); f.pt (0, -0.1, false); f.stroke_outlined ();
		break;
	case CubaseIndexDelayComp: /* timer: ring with two hands */
		cairo_arc (cr, f.cx, f.cy, f.s * 0.85, 0, 2 * M_PI);
		f.stroke_outlined ();
		f.pt (0, 0, true); f.pt (0, -0.55, false); f.stroke_outlined ();
		f.pt (0, 0, true); f.pt (0.45, 0.2, false); f.stroke_outlined ();
		break;
	case CubaseIndexInspector: /* panel with a left column */
		cairo_rectangle (cr, f.cx - f.s * 0.9, f.cy - f.s * 0.8, f.s * 1.8, f.s * 1.6);
		f.stroke_outlined ();
		f.pt (-0.1, -0.8, true); f.pt (-0.1, 0.8, false); f.stroke_outlined ();
		break;
	case CubaseIndexInfoLine:  /* bar at the top, text lines under it */
		cairo_rectangle (cr, f.cx - f.s * 0.9, f.cy - f.s * 0.9, f.s * 1.8, f.s * 0.6);
		f.fill_outlined ();
		f.pt (-0.8, 0.1, true); f.pt (0.8, 0.1, false); f.stroke_outlined ();
		f.pt (-0.8, 0.6, true); f.pt (0.2, 0.6, false); f.stroke_outlined ();
		break;
	case CubaseIndexOverview:  /* window with a strip across the middle */
		cairo_rectangle (cr, f.cx - f.s * 0.9, f.cy - f.s * 0.8, f.s * 1.8, f.s * 1.6);
		f.stroke_outlined ();
		cairo_rectangle (cr, f.cx - f.s * 0.9, f.cy - f.s * 0.15, f.s * 1.8, f.s * 0.3);
		f.fill_outlined ();
		break;
	case CubaseIndexPool:      /* three stacked records */
		cairo_rectangle (cr, f.cx - f.s * 0.8, f.cy - f.s * 0.9, f.s * 1.6, f.s * 0.45); f.fill_outlined ();
		cairo_rectangle (cr, f.cx - f.s * 0.8, f.cy - f.s * 0.2, f.s * 1.6, f.s * 0.45); f.fill_outlined ();
		cairo_rectangle (cr, f.cx - f.s * 0.8, f.cy + f.s * 0.5, f.s * 1.6, f.s * 0.45); f.fill_outlined ();
		break;
	case CubaseIndexMixer:     /* three faders, each with a cap at a different height */
		for (int k = -1; k <= 1; ++k) {
			double x = f.cx + k * f.s * 0.6;
			double cap = (k == 0) ? -0.1 : (k < 0 ? 0.3 : -0.4);
			cairo_move_to (cr, x, f.cy - f.s * 0.9); cairo_line_to (cr, x, f.cy + f.s * 0.9);
			f.stroke_outlined ();
			cairo_rectangle (cr, x - f.s * 0.2, f.cy + cap * f.s - f.s * 0.12, f.s * 0.4, f.s * 0.24);
			f.fill_outlined ();
		}
		break;
	case CubaseIndexAutomation: /* curve with two end points */
		cairo_move_to (cr, f.cx - f.s * 0.9, f.cy + f.s * 0.6);
		cairo_curve_to (cr, f.cx - f.s * 0.2, f.cy + f.s * 0.6, f.cx - f.s * 0.2, f.cy - f.s * 0.6,
		                f.cx + f.s * 0.9, f.cy - f.s * 0.6);
		f.stroke_outlined ();
		cairo_arc (cr, f.cx - f.s * 0.9, f.cy + f.s * 0.6, f.s * 0.18, 0, 2 * M_PI); f.fill_outlined ();
		cairo_arc (cr, f.cx + f.s * 0.9, f.cy - f.s * 0.6, f.s * 0.18, 0, 2 * M_PI); f.fill_outlined ();
		break;
	case CubaseIndexAutoScroll: /* arrow pointing right */
		f.pt (-0.9, -0.3, true); f.pt (0.1, -0.3, false); f.pt (0.1, -0.7, false); f.pt (0.9, 0, false);
		f.pt (0.1, 0.7, false); f.pt (0.1, 0.3, false); f.pt (-0.9, 0.3, false); cairo_close_path (cr);
		f.fill_outlined ();
		break;
	case CubaseIndexSuspendScroll: /* the same arrow, crossed out */
		f.pt (-0.9, -0.3, true); f.pt (0.1, -0.3, false); f.pt (0.1, -0.7, false); f.pt (0.9, 0, false);
		f.pt (0.1, 0.7, false); f.pt (0.1, 0.3, false); f.pt (-0.9, 0.3, false); cairo_close_path (cr);
		f.fill_outlined ();
		f.pt (-0.8, 0.8, true); f.pt (0.8, -0.8, false); f.stroke_outlined ();
		break;
	case CubaseIndexSnap:      /* magnet: a U with two tips */
		cairo_move_to (cr, f.cx - f.s * 0.8, f.cy - f.s * 0.9);
		cairo_line_to (cr, f.cx - f.s * 0.8, f.cy + f.s * 0.2);
		cairo_arc (cr, f.cx, f.cy + f.s * 0.2, f.s * 0.8, M_PI, 0);
		cairo_line_to (cr, f.cx + f.s * 0.8, f.cy - f.s * 0.9);
		f.stroke_outlined ();
		break;
	case CubaseIndexSnapZero:  /* wave crossing a zero line, with a dot on the crossing */
		f.pt (-0.9, 0, true); f.pt (0.9, 0, false); f.stroke_outlined ();
		cairo_move_to (cr, f.cx - f.s * 0.9, f.cy);
		cairo_curve_to (cr, f.cx - f.s * 0.45, f.cy - f.s * 0.9, f.cx - f.s * 0.2, f.cy - f.s * 0.9, f.cx, f.cy);
		cairo_curve_to (cr, f.cx + f.s * 0.2, f.cy + f.s * 0.9, f.cx + f.s * 0.45, f.cy + f.s * 0.9, f.cx + f.s * 0.9, f.cy);
		f.stroke_outlined ();
		cairo_arc (cr, f.cx, f.cy, f.s * 0.2, 0, 2 * M_PI); f.fill_outlined ();
		break;
	case CubaseIndexColorSwatch: /* four squares in the foreground colour at four strengths */
		for (int q = 0; q < 4; ++q) {
			double x = f.cx - f.s * 0.85 + (q % 2) * f.s * 0.85;
			double y = f.cy - f.s * 0.85 + (q / 2) * f.s * 0.85;
			cairo_rectangle (cr, x, y, f.s * 0.85, f.s * 0.85);
			cairo_set_source_rgba (cr, ((rgba >> 24) & 0xff) / 255.0, ((rgba >> 16) & 0xff) / 255.0,
			                       ((rgba >> 8) & 0xff) / 255.0, 0.35 + 0.22 * q);
			cairo_fill_preserve (cr);
			cairo_set_line_width (cr, 1.0);
			cairo_set_source_rgba (cr, 0, 0, 0, 1.0);
			cairo_stroke (cr);
		}
		break;
	default:
		break;
	}
	cairo_restore (cr);
}
