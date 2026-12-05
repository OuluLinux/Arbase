/*
 * Arbase 7.3: the clip palette of the Classic Arranger style (the 12 tools in 2 rows of 6).
 * A right click on a clip shows it; a tool button runs the tool's Arbase action (7.2); "Menu..."
 * opens the clip menu that the right click would have shown without the palette.
 */
#ifndef __gtk2_ardour_cubase_clip_palette_h__
#define __gtk2_ardour_cubase_clip_palette_h__

#include <sigc++/sigc++.h>

/* Shows the palette at the root position (x_root, y_root) of the right click. `more` runs when
 * "Menu..." is pressed. A tool button, "Menu...", Escape or a click outside closes it. */
void cubase_clip_palette_show (int x_root, int y_root, sigc::slot<void> more);

#endif /* __gtk2_ardour_cubase_clip_palette_h__ */
