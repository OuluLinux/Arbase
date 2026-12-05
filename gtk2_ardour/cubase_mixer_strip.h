/*
 * Arbase 8.2: the Classic (Cubase 5) presentation of the mixer strip. See cubase_mixer_strip.cc.
 */
#ifndef __gtk2_ardour_cubase_mixer_strip_h__
#define __gtk2_ardour_cubase_mixer_strip_h__

#include <ytkmm/box.h>

/* Re-orders the rows of a mixer strip's packer for the Classic style: input and output selectors at the
 * top, the name at the bottom (the name button already carries the track colour). Call after packing. */
/* Arbase 8.2b: one uniform, narrow strip width for the Classic style, as in Cubase 5. Returns an even number of
 * pixels (the panners need that). gm_width is the fader and meter width; the strip is never narrower than it. */
int cubase_mixer_strip_width (int gm_width, float scale);

/* Arbase 8.3: the Extended view (inserts, sends and EQ in the processor box). One flag for all Classic strips. */
bool cubase_extended_view ();
void cubase_set_extended_view (bool);

void cubase_mixer_strip_order (Gtk::Box& packer, Gtk::Widget& input_row, Gtk::Widget& output_row, Gtk::Widget& name_row);

#endif /* __gtk2_ardour_cubase_mixer_strip_h__ */
