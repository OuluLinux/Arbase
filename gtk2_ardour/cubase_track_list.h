/*
 * Copyright (C) 2026 Arbase contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __gtk2_ardour_cubase_track_list_h__
#define __gtk2_ardour_cubase_track_list_h__

class Editor;
struct _GdkEventButton;
typedef struct _GdkEventButton GdkEventButton;

namespace Gtk {
class Table;
}

/* Adds the Classic Arranger Track List toolbar (5.4a) to the editor's top corner
 * above the track headers. Only used when ui-style is cubase. */
/* Arbase 7.4: the Track List toolbar widget (returned, not attached: it sits above the track headers) */
Gtk::Widget* cubase_track_list_make (Editor& editor);

/* The Add menu of the empty track area (5.4c), shown on a context-menu click. */
void cubase_add_track_menu (Editor& editor, GdkEventButton* ev);

#endif /* __gtk2_ardour_cubase_track_list_h__ */
