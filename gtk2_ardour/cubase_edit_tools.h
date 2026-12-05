/*
 * Copyright (C) 2026 Arbase contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef __gtk2_ardour_cubase_edit_tools_h__
#define __gtk2_ardour_cubase_edit_tools_h__

#include <sigc++/signal.h>
#include "editor_items.h"
#include "editing.h" /* Arbase 7.2: Editing::MouseMode */

class Editor;
typedef union _GdkEvent GdkEvent;

namespace ArdourCanvas {
class Item;
}

/* The Cubase edit tools that Ardour has no mouse mode for (5.6). They sit on top of the existing
 * mouse modes: a tool is active only while the editor is in the mouse mode it maps to, so the
 * upstream modes keep working when a tool is not selected. Ardour's MouseMode enum is not
 * changed. Only the Classic Arranger style uses these. */
enum CubaseEditTool {
	CubaseEditNone,
	CubaseEditGlue,   /* click a region: join it with the next region on its playlist */
	CubaseEditErase,  /* click a region: remove it */
	CubaseEditZoom,   /* click: zoom in (right click: zoom out) */
	CubaseEditMute,   /* click a region: toggle its mute */
	CubaseEditTimeWarp, /* runs in Ardour's Grid mode; no own click */
	CubaseEditLine,   /* runs in Ardour's Draw mode; no own click */
	CubaseEditScrub,  /* press: move the playhead to the pointer */
	CubaseEditColorize, /* click a region (or the selection): apply the current colour preset (5.6) */
};

/* Selects a tool, or CubaseEditNone to leave the tools (the mouse mode is then Object). */
void cubase_edit_tool_select (Editor& editor, CubaseEditTool tool);

/* Arbase 7.2: an Ardour mouse mode with no Cubase tool (Object, Range, Split, Draw). Clears the tool. */
void cubase_edit_mouse_mode (Editor& editor, Editing::MouseMode mode);

/* Emitted after the tool changes, by any path (toolbar buttons, actions, keys). Arbase 5.6. */
sigc::signal<void>& cubase_tool_changed ();

/* The tool that is active now: the selected one, if the editor is still in its mouse mode. */
CubaseEditTool cubase_edit_tool_active (Editor const& editor);

/* The canvas cursor of the active tool (Arbase 5.6, the tool cursor hook), or 0 when no Cubase tool
 * is active or the tool has no cursor of its own. */
namespace Gdk { class Cursor; }
class MouseCursors;
Gdk::Cursor* cubase_tool_cursor (Editor const& editor, MouseCursors& cursors);

/* Canvas press handler hook: true when the tool consumed the event. */
bool cubase_tool_event (Editor& editor, GdkEvent* event, ArdourCanvas::Item* item, ItemType item_type);

/* Registers the Arbase actions (group "Arbase") for the Classic Arranger style (task 1.7). */
void cubase_register_actions (Editor& editor, void* bindings);

#endif /* __gtk2_ardour_cubase_edit_tools_h__ */
