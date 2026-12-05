/*
 * Arbase 5.5b: the Cubase audio clip identifier, shown at the bottom of the clip (the name is at the top).
 * Only used in the Classic Arranger style. See cubase_clip.cc.
 */
#ifndef __gtk2_ardour_cubase_clip_h__
#define __gtk2_ardour_cubase_clip_h__

#include <memory>

namespace ARDOUR {
class AudioRegion;
class Session;
}

namespace ArdourCanvas {
class Container;
class Rectangle;
class Text;
}

/* The identifier item for a clip, added to the clip's group; 0 when ui-style is not cubase. */
ArdourCanvas::Text* cubase_clip_identifier_attach (ArdourCanvas::Container* group, std::shared_ptr<ARDOUR::AudioRegion> region);

/* Places the identifier at the bottom left of a clip that is height high. */
void cubase_clip_identifier_place (ArdourCanvas::Text* text, double height);

/* Arbase 5.5f: the fade handles stay visible without a hover in the Classic style. Only positions and
 * visibility are changed here; the upstream handles are created by AudioRegionView. */
bool cubase_clip_handles_always_visible ();
void cubase_clip_fade_handles_show (ArdourCanvas::Rectangle* fade_in, ArdourCanvas::Rectangle* fade_out, double pixel_width);

/* Arbase 5.5f: the volume handle at the top centre of the clip. A vertical drag sets the region gain
 * (scale_amplitude): up is louder, 0.1 dB per pixel. The drag is one undoable command (press to release). */
ArdourCanvas::Rectangle* cubase_clip_volume_handle_attach (ArdourCanvas::Container* group, std::shared_ptr<ARDOUR::AudioRegion> region, ARDOUR::Session* session);
void cubase_clip_volume_handle_place (ArdourCanvas::Rectangle* handle, double pixel_width);

#endif /* __gtk2_ardour_cubase_clip_h__ */
