/*
 * Arbase 8.2: the Classic (Cubase 5) presentation of the mixer strip.
 *
 * The strip's rows are packed by MixerStrip in the upstream order (name first, output last). Cubase 5 puts
 * the input and output selectors at the top and the name at the bottom, on the track colour. This helper
 * moves those rows; the other rows keep their upstream order. Used only with ui-style = cubase.
 */
#include <algorithm>
#include <cmath>

#include "cubase_mixer_strip.h"

void
cubase_mixer_strip_order (Gtk::Box& packer, Gtk::Widget& input_row, Gtk::Widget& output_row, Gtk::Widget& name_row)
{
	/* the input row goes first after the width/hide row, the output row second */
	packer.reorder_child (input_row, 1);
	packer.reorder_child (output_row, 2);
	/* the name goes to the bottom of the strip, after the comment button (the spacer stays packed at the end) */
	packer.remove (name_row);
	packer.pack_start (name_row, Gtk::PACK_SHRINK);
}

int
cubase_mixer_strip_width (int gm_width, float scale)
{
	/* 76 px at scale 1: narrow enough for several strips on a 1600 px window, wide enough for the name */
	int width = (int) rintf (std::max (76.f * scale, gm_width + 10.f * scale)) + 1;
	return width & ~1;
}

static bool _cubase_extended_view = false;

bool
cubase_extended_view ()
{
	return _cubase_extended_view;
}

void
cubase_set_extended_view (bool yn)
{
	_cubase_extended_view = yn;
}
