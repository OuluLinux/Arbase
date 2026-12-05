/*
 * Arbase 7.3: the ruler format menu of the Classic Arranger style. The five formats of the Cubase
 * ruler: Bars+Beats, Seconds, Timecode, Samples and 60 fps (user).
 */
#ifndef __gtk2_ardour_cubase_ruler_menu_h__
#define __gtk2_ardour_cubase_ruler_menu_h__

#include <ytkmm/menu.h>

/* Fills `menu` with the five formats. The four that exist are Ardour's ruler toggles (they show or
 * hide the ruler, they do not change its format; to verify). The 60 fps item is NEW. */
void cubase_ruler_format_items (Gtk::Menu& menu);

#endif /* __gtk2_ardour_cubase_ruler_menu_h__ */
