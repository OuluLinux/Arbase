/*
 * Arbase 6.2 (post-roll): GUI-only post-roll for the Classic style. See cubase_postroll.cc.
 */
#ifndef __gtk2_ardour_cubase_postroll_h__
#define __gtk2_ardour_cubase_postroll_h__

namespace ARDOUR { class Session; }

/* Post-roll in seconds, kept in the session extra XML <Arbase postroll="s"/>. 0 = off. */
double cubase_postroll_seconds (ARDOUR::Session*);
void   cubase_postroll_set_seconds (ARDOUR::Session*, double);

/* Start the 50 ms watcher once. It stops the transport postroll seconds after the playhead passes the
 * punch-out, while punch-out is on and the transport rolls. Only acts in the Classic style. */
void cubase_postroll_start_watch ();

#endif /* __gtk2_ardour_cubase_postroll_h__ */
