/*
 * Copyright (C) 2026 Arbase contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __gtk2_ardour_cubase_track_header_h__
#define __gtk2_ardour_cubase_track_header_h__

class RouteTimeAxisView;

/* Re-lays the track header of a route as the Cubase 5 three-row header (5.4b):
 * row 1 Mute, Solo, Name, Record, Monitor, Read/Write; row 2 the channel and lane
 * buttons; row 3 the instrument preset (MIDI). Called once from the RouteTimeAxisView
 * constructor, only when ui-style is cubase. */
void cubase_track_header_apply (RouteTimeAxisView& rtav);

/* Keeps the track-number label in row 1, before the name, when it is in the upstream table.
 * Called from RouteTimeAxisView::update_track_number_visibility(), which re-attaches it. */
void cubase_track_header_place_number (RouteTimeAxisView& rtav);

#endif /* __gtk2_ardour_cubase_track_header_h__ */
