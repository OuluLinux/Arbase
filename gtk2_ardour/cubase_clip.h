/*
 * Arbase 5.5b: the Cubase audio clip identifier, shown at the bottom of the clip (the name is at the top).
 * Only used in the Classic Arranger style. See cubase_clip.cc.
 */
#ifndef __gtk2_ardour_cubase_clip_h__
#define __gtk2_ardour_cubase_clip_h__

#include <memory>

namespace ARDOUR {
class AudioRegion;
}

namespace ArdourCanvas {
class Container;
class Text;
}

/* The identifier item for a clip, added to the clip's group; 0 when ui-style is not cubase. */
ArdourCanvas::Text* cubase_clip_identifier_attach (ArdourCanvas::Container* group, std::shared_ptr<ARDOUR::AudioRegion> region);

/* Places the identifier at the bottom left of a clip that is height high. */
void cubase_clip_identifier_place (ArdourCanvas::Text* text, double height);

#endif /* __gtk2_ardour_cubase_clip_h__ */
