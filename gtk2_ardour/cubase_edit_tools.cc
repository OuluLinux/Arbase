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
#include "region_selection.h"
#include "selection.h"

#include "cubase_edit_tools.h"
#include "cubase_region_color.h"
#include "cubase_line_shape.h"
#include "cubase_postroll.h" /* Arbase 6.2 */
#include "mouse_cursors.h"
#include "editing.h"
#include "gtkmm2ext/actions.h"
#include "gtkmm2ext/bindings.h" /* Arbase 6.1 */
#include "ardour/track.h"
#include "ardour/route.h"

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
	case CubaseEditColorize:
	case CubaseEditScrub:
		return Editing::MouseObject;
	case CubaseEditTimeWarp:
		return Editing::MouseGrid;
	case CubaseEditLine:
		return Editing::MouseDraw;
	}
	return Editing::MouseObject;
}

} /* anonymous namespace */

sigc::signal<void>&
cubase_tool_changed ()
{
	static sigc::signal<void> s;
	return s;
}

void
cubase_edit_tool_select (Editor& editor, CubaseEditTool tool)
{
	selected = tool;
	editor.set_mouse_mode (mode_for (tool), true);
	/* The toolbar buttons follow the tool; the actions change it without a button click. */
	cubase_tool_changed ().emit ();
}

CubaseEditTool
cubase_edit_tool_active (Editor const& editor)
{
	if (selected == CubaseEditNone) {
		return CubaseEditNone;
	}
	return editor.current_mouse_mode () == mode_for (selected) ? selected : CubaseEditNone;
}

/* The cursor of each Cubase tool: the Ardour cursor that fits the tool best. The Cubase cursors
 * themselves are not in the specs, so these are stand-ins. */
Gdk::Cursor*
cubase_tool_cursor (Editor const& editor, MouseCursors& cursors)
{
	switch (cubase_edit_tool_active (editor)) {
	case CubaseEditGlue:     return cursors.grabber;
	case CubaseEditErase:    return cursors.midi_erase;
	case CubaseEditZoom:     return cursors.zoom_in;
	case CubaseEditMute:     return cursors.cross_hair;
	case CubaseEditTimeWarp: return cursors.time_fx;
	case CubaseEditLine:     return cursors.midi_pencil;
	case CubaseEditScrub:    return cursors.timebar;
	case CubaseEditColorize: return cursors.grabber_note;
	default:                 return nullptr;
	}
}

/* The regions a tool acts on, as Cubase does: a press on a region that is already selected acts on
 * the whole selection; a press on an unselected region selects that region alone and acts on it. */
static RegionSelection
regions_for_press (Editor& editor, RegionView* rv)
{
	if (!editor.get_selection ().regions.contains (rv)) {
		editor.get_selection ().set (rv);
	}
	return editor.get_selection ().regions;
}

/* Mute: toggle the mute of the pressed region, applied to every region the press acts on. Each change
 * is recorded as an undoable step: clear the change set first, so the command holds only this change. */
static void
toggle_mute (Editor& editor, RegionView* rv)
{
	RegionSelection rs = regions_for_press (editor, rv);
	bool const yn = !rv->region ()->muted ();

	editor.begin_reversible_command (_("Mute region"));
	for (RegionSelection::iterator i = rs.begin (); i != rs.end (); ++i) {
		std::shared_ptr<Region> r = (*i)->region ();
		r->clear_changes ();
		r->set_muted (yn);
		editor.session ()->add_command (new StatefulDiffCommand (r));
	}
	editor.commit_reversible_command ();
}

/* Erase: remove the regions the press acts on (the Region/remove path of the editor). */
static void
erase_region (Editor& editor, RegionView* rv)
{
	regions_for_press (editor, rv);
	editor.cubase_remove_selected_regions ();
}

/* Colorize: give the pressed region (or every region of the selection it belongs to) the current
 * colour preset. The whole press is one undo step. */
static void
colorize_region (Editor& editor, RegionView* rv)
{
	RegionSelection rs = regions_for_press (editor, rv);
	uint32_t const c = cubase_color_preset (cubase_current_color_index ());

	editor.begin_reversible_command (_("Colorize regions"));
	for (RegionSelection::iterator i = rs.begin (); i != rs.end (); ++i) {
		cubase_set_region_color (*editor.session (), (*i)->region (), c);
	}
	editor.commit_reversible_command ();
}

/* Glue: join the region with the region that starts where it ends, on the same track. */
static void
glue_region (Editor& editor, RegionView* rv)
{
	std::shared_ptr<Region> r = rv->region ();
	std::shared_ptr<Playlist> pl = r->playlist ();
	if (!pl) {
		return;
	}
	/* The glue partner starts exactly where this region ends. find_next_region () only returns
	 * regions that start after the point, so look for the start directly. */
	timepos_t const end = r->position () + r->length ();
	std::shared_ptr<Region> next;
	std::shared_ptr<RegionList> all = pl->region_list ();
	for (auto const& o : *all) {
		if (o != r && o->position () == end) {
			next = o;
			break;
		}
	}
	if (!next) {
		return;
	}
	/* The playlist combine is what Editor::combine_regions does per track; calling it here
	 * avoids depending on the region selection that the combine action reads. */
	std::shared_ptr<Track> track;
	for (auto const& rt : *editor.session ()->get_routes ()) {
		std::shared_ptr<Track> t = std::dynamic_pointer_cast<Track> (rt);
		if (t && t->playlist () == pl) {
			track = t;
			break;
		}
	}
	if (!track) {
		return;
	}
	RegionList rl;
	rl.push_back (r);
	rl.push_back (next);
	editor.begin_reversible_command (_("Glue regions"));
	pl->clear_changes ();
	pl->combine (rl, track);
	editor.session ()->add_command (new StatefulDiffCommand (pl));
	editor.commit_reversible_command ();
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

	if (t == CubaseEditScrub) {
		if (event->button.button != 1) {
			return false;
		}
		editor.session ()->request_locate (editor.canvas_event_time (event).samples ());
		return true;
	}

	if (t == CubaseEditTimeWarp || t == CubaseEditLine) {
		return false; /* Ardour's Grid or Draw mode does the work */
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
	case CubaseEditColorize:
		colorize_region (editor, rv);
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

/* ---- Arbase actions (task 1.7): the same operations, run without a click ----
 * The action acts on the selected region, or on the region under the playhead when nothing is
 * selected. It calls the same functions as the tool clicks above. Registered in the "Arbase" group,
 * in the Classic Arranger style only. The harness reaches them through key bindings. */

/* The first region on any track under the playhead, or 0. */
static std::shared_ptr<Region>
region_at_playhead (Editor& editor)
{
	if (!editor.session ()) {
		return std::shared_ptr<Region> ();
	}
	samplepos_t const pos = editor.session ()->audible_sample ();
	for (auto const& r : *editor.session ()->get_routes ()) {
		std::shared_ptr<Track> t = std::dynamic_pointer_cast<Track> (r);
		if (!t || !t->playlist ()) {
			continue;
		}
		std::shared_ptr<Region> reg = t->playlist ()->top_region_at (Temporal::timepos_t (pos));
		if (reg) {
			return reg;
		}
	}
	return std::shared_ptr<Region> ();
}

/* The region view the action works on: the selected one, else the one under the playhead (selected). */
static RegionView*
view_for_action (Editor& editor)
{
	if (!editor.get_selection ().regions.empty ()) {
		return editor.get_selection ().regions.front ();
	}
	std::shared_ptr<Region> r = region_at_playhead (editor);
	if (!r) {
		return 0;
	}
	editor.set_selected_regionview_from_region_list (r, ARDOUR::SelectionSet);
	return editor.get_selection ().regions.empty () ? 0 : editor.get_selection ().regions.front ();
}

static void action_mute (Editor* e) { if (RegionView* rv = view_for_action (*e)) toggle_mute (*e, rv); }
static void action_erase (Editor* e) { if (RegionView* rv = view_for_action (*e)) erase_region (*e, rv); }
static void action_glue (Editor* e) { if (RegionView* rv = view_for_action (*e)) glue_region (*e, rv); }
static void action_colorize (Editor* e) { if (RegionView* rv = view_for_action (*e)) colorize_region (*e, rv); }

/* Arbase 5.6: the Line tool and its shapes (the Line button's sub-menu uses the same actions). */
static void action_line_tool (Editor* e) { cubase_edit_tool_select (*e, CubaseEditLine); }
static void set_line_shape (Editor* e, CubaseLineShape s) { cubase_set_current_line_shape (s); cubase_edit_tool_select (*e, CubaseEditLine); }
static void action_line_straight (Editor* e) { set_line_shape (e, CubaseLineStraight); }
static void action_line_parabola (Editor* e) { set_line_shape (e, CubaseLineParabola); }
static void action_line_sine (Editor* e) { set_line_shape (e, CubaseLineSine); }
static void action_line_triangle (Editor* e) { set_line_shape (e, CubaseLineTriangle); }
static void action_line_square (Editor* e) { set_line_shape (e, CubaseLineSquare); }

void
cubase_register_actions (Editor& editor, void* bindings)
{

	/* Arbase 6.1: the Cubase key set has no visual states on F-keys. In the Classic style F2 shows and
	 * hides the Transport Panel (the Window menu's Transport Controls toggle) instead of goto-visual-state-2.
	 * The stock style keeps its own bindings. */
	cubase_postroll_start_watch (); /* Arbase 6.2: the GUI-only post-roll watcher (Classic only) */
	Bindings* editor_keys = Bindings::get_bindings (X_("Editor"));
	Bindings* global_keys = Bindings::get_bindings (X_("Global"));
	KeyboardKey f2;
	if (editor_keys && global_keys && KeyboardKey::make_key (X_("F2"), f2)) {
		editor_keys->remove (Bindings::Press, X_("Editor/goto-visual-state-2"));
		global_keys->replace (f2, Bindings::Press, X_("Window/toggle-big-transport"));
	}
	Glib::RefPtr<Gtk::ActionGroup> group = ActionManager::create_action_group (bindings, X_("Arbase"));
	ActionManager::register_action (group, "arbase-mute", _("Arbase: Mute region"), sigc::bind (sigc::ptr_fun (action_mute), &editor));
	ActionManager::register_action (group, "arbase-erase", _("Arbase: Erase region"), sigc::bind (sigc::ptr_fun (action_erase), &editor));
	ActionManager::register_action (group, "arbase-glue", _("Arbase: Glue region"), sigc::bind (sigc::ptr_fun (action_glue), &editor));
	ActionManager::register_action (group, "arbase-line-tool", _("Arbase: Line tool"), sigc::bind (sigc::ptr_fun (action_line_tool), &editor));
	ActionManager::register_action (group, "arbase-line-straight", _("Arbase: Line shape Line"), sigc::bind (sigc::ptr_fun (action_line_straight), &editor));
	ActionManager::register_action (group, "arbase-line-parabola", _("Arbase: Line shape Parabola"), sigc::bind (sigc::ptr_fun (action_line_parabola), &editor));
	ActionManager::register_action (group, "arbase-line-sine", _("Arbase: Line shape Sine"), sigc::bind (sigc::ptr_fun (action_line_sine), &editor));
	ActionManager::register_action (group, "arbase-line-triangle", _("Arbase: Line shape Triangle"), sigc::bind (sigc::ptr_fun (action_line_triangle), &editor));
	ActionManager::register_action (group, "arbase-line-square", _("Arbase: Line shape Square"), sigc::bind (sigc::ptr_fun (action_line_square), &editor));
	ActionManager::register_action (group, "arbase-colorize", _("Arbase: Colorize region"), sigc::bind (sigc::ptr_fun (action_colorize), &editor));
}

