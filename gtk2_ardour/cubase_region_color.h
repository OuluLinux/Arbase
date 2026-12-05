/*
 * Arbase 5.6: Cubase Colorize. A region's colour is kept in its extra XML, as
 *   <Extra><Arbase color="0xRRGGBBAA"/></Extra>
 * so no libardour change is needed. Changes are undoable (MementoCommand<Region>).
 */
#ifndef __gtk2_ardour_cubase_region_color_h__
#define __gtk2_ardour_cubase_region_color_h__

#include <cstdint>
#include <memory>

namespace ARDOUR {
class Region;
class Session;
}

/* The 16 preset colours of the Colour Picker (0xRRGGBBAA). Index 0 is the default. */
int cubase_color_preset_count ();
uint32_t cubase_color_preset (int index);

/* The preset the Colorize tool applies (index into the presets). */
int cubase_current_color_index ();
void cubase_set_current_color_index (int index);

/* True and sets rgba when the region has a colour in its extra XML. */
bool cubase_region_color (std::shared_ptr<ARDOUR::Region> r, uint32_t& rgba);

/* Sets the region's colour. Records the step for undo, but does not begin or commit a
 * reversible command: the caller does that, so several regions can be one undo step. */
void cubase_set_region_color (ARDOUR::Session& session, std::shared_ptr<ARDOUR::Region> r, uint32_t rgba);

#endif /* __gtk2_ardour_cubase_region_color_h__ */
