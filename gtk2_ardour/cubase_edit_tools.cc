/*
 * Copyright (C) 2026 Arbase contributors
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */


#include "pbd/i18n.h"

#include "ardour/playlist.h"
#include "ardour/region.h"
#include "ardour/session.h"
#include "ardour/session_object.h"
#include "pbd/stateful_diff_command.h"

#include "audio_region_view.h"
#include "editor.h"
#include "region_view.h"
#include "selection.h"

#include "cubase_edit_tools.h"
#include "editing.h"
#include "gtkmm2ext/actions.h"

using namespace Gtkmm2ext;

using namespace ARDOUR;
using PBD::StatefulDiffCommand;

namespace {

CubaseEditTool selected = CubaseEditNone;

/* The Ardour mouse mode each tool runs in. */
Editing::MouseMode
mode_for (CubaseEditTool t)
{
	switch (t) {
	case CubaseEditNone:
	case CubaseEditGlue:
	case CubaseEditErase:
	case CubaseEditZoom:
	case CubaseEditMute:
		return Editing::MouseObject;
	}
	return Editing::MouseObject;
}

} /* anonymous namespace */

void
cubase_edit_tool_select (Editor& editor, CubaseEditTool tool)
{
	selected = tool;
	editor.set_mouse_mode (mode_for (tool), true);
}

CubaseEditTool
cubase_edit_tool_active (Editor& editor)
{
	if (selected == CubaseEditNone) {
		return CubaseEditNone;
	}
	return editor.current_mouse_mode () == mode_for (selected) ? selected : CubaseEditNone;
}

/* Mute: toggle the region's mute, as an undoable step. */
static void
toggle_mute (Editor& editor, RegionView* rv)
{
	std::shared_ptr<Region> r = rv->region ();
	editor.begin_reversible_command (_("Mute region"));
	r->set_muted (!r->muted ());
	editor.session ()->add_command (new StatefulDiffCommand (r));
	editor.commit_reversible_command ();
}

/* Erase: remove the region, through the editor's delete on a selection. */
static void
erase_region (Editor& editor, RegionView* rv)
{
	editor.get_selection ().set (rv);
	editor.cubase_remove_selected_regions ();
}

/* Glue: combine the region with the next region on its playlist, through the editor's Combine. */
static void
glue_region (Editor& editor, RegionView* rv)
{
	std::shared_ptr<Region> r = rv->region ();
	std::shared_ptr<Playlist> pl = r->playlist ();
	if (!pl) {
		return;
	}
	std::shared_ptr<Region> next = pl->find_next_region (r->position () + r->length (), RegionPoint::Start, 1);
	if (!next) {
		return;
	}
	editor.get_selection ().set (rv);
	editor.set_selected_regionview_from_region_list (next, SelectionAdd);
	ActionManager::get_action (X_("Region"), X_("combine-regions"))->activate ();
}

bool
cubase_tool_event (Editor& editor, GdkEvent* event, ArdourCanvas::Item* item, ItemType item_type)
{
	if (event->type != GDK_BUTTON_PRESS) {
		return false;
	}
	CubaseEditTool t = cubase_edit_tool_active (editor);
	if (t == CubaseEditNone) {
		return false;
	}

	if (t == CubaseEditZoom) {
		editor.temporal_zoom_step_mouse_focus (event->button.button == 3);
		return true;
	}

	if (item_type != RegionItem) {
		return false;
	}
	/* The region view of this press: the canvas sets it just before the press handler runs. */
	RegionView* rv = editor.cubase_clicked_regionview ();
	if (!rv) {
		return false;
	}
	switch (t) {
	case CubaseEditMute:
		toggle_mute (editor, rv);
		return true;
	case CubaseEditErase:
		erase_region (editor, rv);
		return true;
	case CubaseEditGlue:
		glue_region (editor, rv);
		return true;
	default:
		break;
	}
	return false;
}
