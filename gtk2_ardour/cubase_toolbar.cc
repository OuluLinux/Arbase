/*
 * Arbase: the Classic Arranger Project Window toolbar. See cubase_toolbar.h.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#include <ytkmm/box.h>

#include "gtkmm2ext/actions.h"
#include "gtkmm2ext/widget_state.h"
#include "pbd/i18n.h"
#include "pbd/signals.h"
#include "widgets/ardour_button.h"
#include "widgets/ardour_icon.h"
#include "widgets/tooltips.h"

#include "cubase_toolbar.h"
#include "cubase_edit_tools.h" /* Arbase 5.6 */
#include "cubase_line_shape.h" /* Arbase 5.6 */
#include "cubase_snap.h" /* Arbase 5.7 */
#include "cubase_quantize.h" /* Arbase 5.7 */
#include "cubase_project_area.h" /* Arbase 5.5a */
#include "cubase_folder.h" /* Arbase 5.10 */
#include "cubase_folder_row.h" /* Arbase 5.10b */
#include <algorithm>
#include "ui_config.h"
#include "ardour/rc_configuration.h"
#include "ardour/types.h"
#include <functional>
#include <list>
#include <memory>
#include <ytkmm/menu.h>
#include <ytkmm/menuitem.h>
#include <ytkmm/separatormenuitem.h>
#include <cstdlib>
#include <iostream>

#include "cubase_ui_style.h"
#include "selection.h"
#include "route_time_axis.h"
#include "editing.h"
#include "editor.h"

using namespace ArdourWidgets;
using namespace ArdourWidgets::ArdourIcon;

namespace {

/* A toolbar button: icon, tooltip, and whether it is wired. */
class CubaseToolbarButton : public ArdourButton
{
public:
	CubaseToolbarButton (Icon icon, std::string const& tip, bool toggle = true)
		: ArdourButton (ArdourButton::default_elements, toggle)
	{
		set_icon (icon);
		set_size_request (22, 22);
		set_tooltip (*this, tip);
	}
};

/* Make a button for a NEW item: visible, disabled, and says so in the tooltip. */
ArdourButton*
new_item (Icon icon, std::string const& what)
{
	ArdourButton* b = Gtk::manage (new CubaseToolbarButton (icon, what + _(" (NEW, not wired yet)"), false));
	b->set_sensitive (false);
	return b;
}

} // namespace

namespace {

/* Keeps the edit-tool toggles in step: one active at a time. */
struct ToolGroup {
	Editor& editor;
	std::vector<ArdourButton*> buttons;
	std::vector<Editing::MouseMode> modes;

	/* A click sets the mouse mode; the button states follow through MouseModeChanged. */
	void select (ArdourButton* /*chosen*/, Editing::MouseMode mode) {
		cubase_edit_tool_select (editor, CubaseEditNone); /* a mode button leaves the Arbase tools (5.6) */
		editor.set_mouse_mode (mode, true);
	}
};

} // namespace

class CubaseToolbar : public Gtk::HBox
{
public:
	explicit CubaseToolbar (Editor& ed)
		: _editor (ed)
		, _tools (ToolGroup { ed, {}, {} })
		, _actions_connected (false)
	{
		set_spacing (3);
		set_border_width (2);

		/* 1. project state: NEW */
		pack_start (*new_item (CubaseToolbarPower, _("Activate Project")), false, false);
		pack_start (*new_item (CubaseToolbarDelayComp, _("Constrain Delay Compensation")), false, false);

		/* 2. visibility: the mixer is wired, the other four are NEW */
		pack_start (*new_item (CubaseToolbarInspector, _("Inspector")), false, false);
		pack_start (*new_item (CubaseToolbarInfoLine, _("Info Line")), false, false);
		pack_start (*new_item (CubaseToolbarOverview, _("Project Overview")), false, false);
		pack_start (*new_item (CubaseToolbarPool, _("Pool")), false, false);
		_mixer = Gtk::manage (new CubaseToolbarButton (CubaseToolbarMixer, _("Mixer")));
		_mixer->signal_clicked.connect (sigc::mem_fun (*this, &CubaseToolbar::toggle_mixer));
		pack_start (*_mixer, false, false);

		/* 3. automation panel: NEW */
		pack_start (*new_item (CubaseToolbarAutomation, _("Automation Panel")), false, false);

		/* 5. edit tools: Object, Range, Split (cut) and Draw are wired; the rest are NEW */
		add_tool (CubaseToolObject, _("Object"), Editing::MouseObject);
		add_tool (CubaseToolRange, _("Range"), Editing::MouseRange);
		add_tool (CubaseToolSplit, _("Split"), Editing::MouseCut);
		add_tool (CubaseToolDraw, _("Draw"), Editing::MouseDraw);
		add_cubase_tool (CubaseToolGlue, _("Glue"), CubaseEditGlue);
		add_cubase_tool (CubaseToolErase, _("Erase"), CubaseEditErase);
		add_cubase_tool (CubaseToolZoom, _("Zoom"), CubaseEditZoom);
		add_cubase_tool (CubaseToolMute, _("Mute"), CubaseEditMute);
		add_cubase_tool (CubaseToolTimeWarp, _("Time Warp"), CubaseEditTimeWarp);
		add_cubase_tool (CubaseToolLine, _("Line"), CubaseEditLine);
		attach_line_shape_menu (_cubase_tools.back ().first); /* Arbase 5.6: right click picks the shape */
		add_cubase_tool (CubaseToolScrub, _("Play / Scrub"), CubaseEditScrub);
		add_cubase_tool (CubaseToolColorize, _("Colorize"), CubaseEditColorize);
		ArdourButton* pitch = Gtk::manage (new ArdourButton (_("Pitch"), ArdourButton::default_elements, false));
		pitch->set_sensitive (false);
		set_tooltip (*pitch, _("Pitch Selector (NEW, not wired yet)"));
		pack_start (*pitch, false, false);

		/* 6. scroll: auto-scroll is wired (follow playhead); suspend and snap are NEW */
		_autoscroll = Gtk::manage (new CubaseToolbarButton (CubaseToolbarAutoScroll, _("Auto-Scroll")));
		_autoscroll->signal_clicked.connect (sigc::mem_fun (*this, &CubaseToolbar::toggle_autoscroll));
		pack_start (*_autoscroll, false, false);
		pack_start (*new_item (CubaseToolbarSuspendScroll, _("Auto-Scroll Suspend while editing")), false, false);
		/* Snap On/Off and Snap Type (Arbase 5.7): the editor's snap mode, and the Ardour snap targets per type */
		_snap_toggle = Gtk::manage (new ArdourButton (_("Snap"), ArdourButton::default_elements, true));
		set_tooltip (*_snap_toggle, _("Snap On/Off"));
		_snap_toggle->signal_clicked.connect (sigc::mem_fun (*this, &CubaseToolbar::toggle_snap));
		pack_start (*_snap_toggle, false, false);
		_snap_type = Gtk::manage (new ArdourButton (_(cubase_snap_type_label (cubase_current_snap_type ())), ArdourButton::default_elements, false));
		set_tooltip (*_snap_type, _("Snap Type"));
		_snap_type->signal_button_press_event ().connect (sigc::mem_fun (*this, &CubaseToolbar::snap_type_menu), false);
		pack_start (*_snap_type, false, false);
		/* Quantize Value (Arbase 5.7): 21 entries; a choice sets the nearest Ardour grid. Base and Setup are NEW. */
		_quantize = Gtk::manage (new ArdourButton (_(cubase_quantize_label (cubase_current_quantize ())), ArdourButton::default_elements, false));
		set_tooltip (*_quantize, _("Quantize Value"));
		_quantize->signal_button_press_event ().connect (sigc::mem_fun (*this, &CubaseToolbar::quantize_menu), false);
		pack_start (*_quantize, false, false);
		/* Edit Mode and Edit Point (Arbase 5.8): drop-downs that run Ardour's set-edit-* and edit-at-* actions */
		_edit_mode = Gtk::manage (new ArdourButton (_(edit_mode_label (ARDOUR::Config->get_edit_mode ())), ArdourButton::default_elements, false));
		set_tooltip (*_edit_mode, _("Edit Mode"));
		_edit_mode->signal_button_press_event ().connect (sigc::mem_fun (*this, &CubaseToolbar::edit_mode_menu), false);
		pack_start (*_edit_mode, false, false);
		_edit_point = Gtk::manage (new ArdourButton (_(edit_point_label_now ()), ArdourButton::default_elements, false));
		set_tooltip (*_edit_point, _("Edit Point"));
		_edit_point->signal_button_press_event ().connect (sigc::mem_fun (*this, &CubaseToolbar::edit_point_menu), false);
		pack_start (*_edit_point, false, false);
		/* the Edit Mode label follows the config, so a key (cycle-edit-mode) also updates it */
		ARDOUR::Config->ParameterChanged.connect_same_thread (_config_connection, std::bind (&CubaseToolbar::config_changed, this, std::placeholders::_1));
		/* Snap to Zero Crossing (5.7): NEW. Ardour has no such option; the finder is in cubase_snap.cc, not yet used by the drags. */
		_zero_x = Gtk::manage (new ArdourButton (_("Zero X"), ArdourButton::default_elements, true));
		set_tooltip (*_zero_x, _("Snap to Zero Crossing: region drags land the region's first zero crossing on the drop point"));
		_zero_x->signal_clicked.connect (sigc::mem_fun (*this, &CubaseToolbar::toggle_zero_x));
		pack_start (*_zero_x, false, false);
		/* Vertical rows (5.5a): 1 to 4 rows of track height, Zoom Tracks Full, Show n tracks, Lock Track Heights */
		ArdourButton* rows = Gtk::manage (new ArdourButton (_("Rows"), ArdourButton::default_elements, false));
		set_tooltip (*rows, _("Track rows: height of all tracks in 1 to 4 rows, Zoom Tracks Full, Show n tracks, Lock Track Heights"));
		rows->signal_button_press_event ().connect (sigc::mem_fun (*this, &CubaseToolbar::rows_menu), false);
		pack_start (*rows, false, false);
		/* Folder (5.10): a folder over the selected tracks, collapse and expand (cubase_folder.cc) */
		ArdourButton* folder = Gtk::manage (new ArdourButton (_("Folder"), ArdourButton::default_elements, false));
		set_tooltip (*folder, _("Folder tracks: make a folder of the selected tracks, collapse or expand the folder"));
		folder->signal_button_press_event ().connect (sigc::mem_fun (*this, &CubaseToolbar::folder_menu), false);
		pack_start (*folder, false, false);

		/* 8. colour picker: NEW */
		pack_start (*new_item (CubaseToolbarColorSwatch, _("Colour Picker")), false, false);

		/* The mixer and auto-scroll states follow their Ardour actions. The actions may get
		 * their start-up state after this widget is built, so sync again when it is mapped,
		 * and whenever an action toggles. */
		signal_map ().connect (sigc::mem_fun (*this, &CubaseToolbar::on_mapped));
		sync_states ();

		/* the edit-tool buttons follow the Editor's mouse mode, both ways:
		 * a click calls set_mouse_mode(), and every mode change (keys, menus) emits MouseModeChanged */
		_editor.MouseModeChanged.connect_same_thread (_mode_connection, sigc::mem_fun (*this, &CubaseToolbar::sync_tools));
		cubase_tool_changed ().connect (sigc::mem_fun (*this, &CubaseToolbar::sync_tools));
		sync_tools ();
	}

	/* Show the tool button of the Editor's current mouse mode as active. An Arbase tool (5.6)
	 * is active on its own button; the mode button of its mouse mode is then not. */
	void sync_tools () {
		Editing::MouseMode m = _editor.current_mouse_mode ();
		CubaseEditTool t = cubase_edit_tool_active (_editor);
		for (size_t i = 0; i < _tools.buttons.size (); ++i) {
			_tools.buttons[i]->set_active_state (t == CubaseEditNone && _tools.modes[i] == m ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		}
		for (size_t i = 0; i < _cubase_tools.size (); ++i) {
			_cubase_tools[i].first->set_active_state (_cubase_tools[i].second == t ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		}
	}

	/* A wired Arbase tool (5.6): its own toggle, not one of the upstream mouse modes. */
	std::vector<std::pair<CubaseToolbarButton*, CubaseEditTool> > _cubase_tools;

	void add_cubase_tool (Icon icon, std::string const& name, CubaseEditTool tool) {
		CubaseToolbarButton* b = Gtk::manage (new CubaseToolbarButton (icon, name));
		_cubase_tools.push_back (std::make_pair (b, tool));
		b->signal_clicked.connect (sigc::bind (sigc::mem_fun (*this, &CubaseToolbar::select_cubase_tool), tool));
		pack_start (*b, false, false);
	}

	/* Right click on the Line button opens the shape sub-menu (Line, Parabola, Sine, Triangle, Square).
	 * A shape choice selects the Line tool with that shape. The left click still selects the tool. */
	void attach_line_shape_menu (CubaseToolbarButton* b) {
		std::shared_ptr<Gtk::Menu> menu (new Gtk::Menu);
		struct Item { const char* label; CubaseLineShape shape; };
		const Item items[] = {
			{ _("Line"), CubaseLineStraight },
			{ _("Parabola"), CubaseLineParabola },
			{ _("Sine"), CubaseLineSine },
			{ _("Triangle"), CubaseLineTriangle },
			{ _("Square"), CubaseLineSquare },
		};
		for (Item const& it : items) {
			Gtk::MenuItem* mi = Gtk::manage (new Gtk::MenuItem (it.label));
			CubaseLineShape s = it.shape;
			mi->signal_activate ().connect ([this, s] () {
				cubase_set_current_line_shape (s);
				cubase_edit_tool_select (_editor, CubaseEditLine);
			});
			menu->append (*mi);
		}
		b->signal_button_press_event ().connect ([menu] (GdkEventButton* ev) {
			if (ev->button != 3) {
				return false;
			}
			menu->show_all ();
			menu->popup (ev->button, ev->time);
			return true;
		}, false);
	}

	void select_cubase_tool (CubaseEditTool tool) {
		cubase_edit_tool_select (_editor, tool);
		sync_tools ();
	}

	void on_mapped () {
		connect_actions ();
		sync_states ();
	}

	void connect_actions () {
		if (_actions_connected) {
			return;
		}
		Glib::RefPtr<Gtk::ToggleAction> m = ActionManager::get_toggle_action (X_("Editor"), X_("show-editor-mixer"), false);
		Glib::RefPtr<Gtk::ToggleAction> f = ActionManager::get_toggle_action (X_("EditorEditing"), X_("toggle-follow-playhead"), false);
		if (!m || !f) {
			return;
		}
		m->signal_toggled ().connect (sigc::mem_fun (*this, &CubaseToolbar::sync_states));
		f->signal_toggled ().connect (sigc::mem_fun (*this, &CubaseToolbar::sync_states));
		/* the Edit Point label follows the radio actions, so a key (cycle-edit-point) updates it too */
		static char const* ep_actions[] = { "edit-at-playhead", "edit-at-mouse", "edit-at-selected-marker" };
		for (char const* name : ep_actions) {
			Glib::RefPtr<Gtk::RadioAction> ract = Glib::RefPtr<Gtk::RadioAction>::cast_dynamic (ActionManager::get_action (X_("Editor"), name));
			if (ract) {
				ract->signal_changed ().connect ([this] (Glib::RefPtr<Gtk::RadioAction> const&) { sync_states (); });
			}
		}
		_actions_connected = true;
	}

	void sync_states () {
		Glib::RefPtr<Gtk::ToggleAction> m = ActionManager::get_toggle_action (X_("Editor"), X_("show-editor-mixer"), false);
		if (m) {
			_mixer->set_active_state (m->get_active() ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		}
		Glib::RefPtr<Gtk::ToggleAction> f = ActionManager::get_toggle_action (X_("EditorEditing"), X_("toggle-follow-playhead"), false);
		if (f) {
			_autoscroll->set_active_state (f->get_active() ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		}
		_snap_toggle->set_active_state (_editor.snap_mode () != Editing::SnapOff ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		_zero_x->set_active_state (cubase_zero_crossing_on () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		_edit_mode->set_text (edit_mode_label (ARDOUR::Config->get_edit_mode ()));
		_edit_point->set_text (edit_point_label_now ());
	}

	/* Snap On/Off: the editor's snap mode, Off or Normal. */
	void toggle_snap () {
		_editor.set_snap_mode (_editor.snap_mode () == Editing::SnapOff ? Editing::SnapNormal : Editing::SnapOff);
		sync_states ();
	}

	/* Snap Type: a menu of the eight spec entries; the chosen one sets the Ardour snap targets. */
	bool snap_type_menu (GdkEventButton* ev) {
		if (ev->button != 1 && ev->button != 3) {
			return false;
		}
		Gtk::Menu* menu = Gtk::manage (new Gtk::Menu);
		for (int i = 0; i < CubaseSnapTypeCount; ++i) {
			CubaseSnapType t = (CubaseSnapType) i;
			Gtk::MenuItem* mi = Gtk::manage (new Gtk::MenuItem (cubase_snap_type_label (t)));
			mi->signal_activate ().connect ([this, t] () { apply_snap_type (t); });
			menu->append (*mi);
		}
		menu->show_all ();
		menu->popup (ev->button, ev->time);
		return true;
	}

	static char const* edit_mode_label (ARDOUR::EditMode m) {
		switch (m) {
		case ARDOUR::Slide: return "Slide";
		case ARDOUR::Ripple: return "Ripple";
		case ARDOUR::Lock: return "Lock";
		}
		return "Slide";
	}

	/* The edit point in use: the checked radio action (also right after a key changed it). */
	char const* edit_point_label_now () {
		static char const* names[] = { "edit-at-playhead", "edit-at-mouse", "edit-at-selected-marker" };
		static char const* labels[] = { "Playhead", "Mouse", "Marker" };
		for (int i = 0; i < 3; ++i) {
			Glib::RefPtr<Gtk::Action> act = ActionManager::get_action (X_("Editor"), names[i]);
			Glib::RefPtr<Gtk::RadioAction> ract = Glib::RefPtr<Gtk::RadioAction>::cast_dynamic (act);
			if (ract && ract->get_active ()) {
				return labels[i];
			}
		}
		return "Playhead";
	}

	/* Runs the Ardour action of a drop-down entry (the same action the keys and menus use). */
	void run_editor_action (char const* name) {
		Glib::RefPtr<Gtk::Action> act = ActionManager::get_action (X_("Editor"), name);
		if (act) {
			act->activate ();
		}
	}

	/* Pops a menu of the entries, each running its action. Returns true when it handled the press. */
	bool popup_entries (GdkEventButton* ev, char const* const* labels, char const* const* actions, int n, ArdourButton* b) {
		if (ev->button != 1 && ev->button != 3) {
			return false;
		}
		Gtk::Menu* menu = Gtk::manage (new Gtk::Menu);
		for (int i = 0; i < n; ++i) {
			Gtk::MenuItem* mi = Gtk::manage (new Gtk::MenuItem (labels[i]));
			char const* act = actions[i];
			mi->signal_activate ().connect ([this, act] () { run_editor_action (act); sync_states (); });
			menu->append (*mi);
		}
		(void) b;
		menu->show_all ();
		menu->popup (ev->button, ev->time);
		return true;
	}

	bool edit_mode_menu (GdkEventButton* ev) {
		static char const* labels[] = { "Slide", "Ripple", "Lock" };
		static char const* actions[] = { "set-edit-slide", "set-edit-ripple", "set-edit-lock" };
		return popup_entries (ev, labels, actions, 3, _edit_mode);
	}

	bool edit_point_menu (GdkEventButton* ev) {
		static char const* labels[] = { "Playhead", "Mouse", "Marker" };
		static char const* actions[] = { "edit-at-playhead", "edit-at-mouse", "edit-at-selected-marker" };
		return popup_entries (ev, labels, actions, 3, _edit_point);
	}

	/* the routes of the selected tracks, in selection order */
	std::list<std::shared_ptr<ARDOUR::Route> > selected_routes () {
		std::list<std::shared_ptr<ARDOUR::Route> > rs;
		TrackSelection const& ts = _editor.get_selection ().tracks;
		for (TrackSelection::const_iterator i = ts.begin (); i != ts.end (); ++i) {
			RouteTimeAxisView* rtav = dynamic_cast<RouteTimeAxisView*> (*i);
			/* the master and monitor are not tracks: a folder holds tracks only */
			if (rtav && !rtav->route ()->is_master () && !rtav->route ()->is_monitor ()) {
				rs.push_back (rtav->route ());
			}
		}
		return rs;
	}

	bool folder_menu (GdkEventButton* ev) {
		if (ev->button != 1 && ev->button != 3) {
			return false;
		}
		Gtk::Menu* menu = Gtk::manage (new Gtk::Menu);
		Gtk::MenuItem* make = Gtk::manage (new Gtk::MenuItem (_("Folder from Selected Tracks")));
		make->signal_activate ().connect ([this] () {
			std::list<std::shared_ptr<ARDOUR::Route> > rs = selected_routes ();
			if (_editor.session () && !rs.empty ()) {
				std::shared_ptr<ARDOUR::RouteGroup> g = cubase_folder_create (*_editor.session (), rs);
				cubase_folder_rows_sync (_editor); /* the folder row (5.10b) */
				/* select the members, so the Collapse and Expand items act on this folder */
				TrackViewList tvl;
				for (TrackViewList::const_iterator v = _editor.get_track_views ().begin (); v != _editor.get_track_views ().end (); ++v) {
					RouteTimeAxisView* rtav = dynamic_cast<RouteTimeAxisView*> (*v);
					if (rtav && g && std::find (rs.begin (), rs.end (), rtav->route ()) != rs.end ()) {
						tvl.push_back (*v);
					}
				}
				_editor.get_selection ().set (tvl);
			}
		});
		menu->append (*make);
		/* one item per folder in the session: a folder is found by name, not by the selection (hidden tracks drop out of it) */
		if (_editor.session ()) {
			for (ARDOUR::RouteGroupList::const_iterator gi = _editor.session ()->route_groups ().begin (); gi != _editor.session ()->route_groups ().end (); ++gi) {
				std::shared_ptr<ARDOUR::RouteGroup> g = *gi;
				if (!cubase_folder_is_folder (*_editor.session (), *g)) {
					continue;
				}
				bool collapsed = cubase_folder_collapsed (*_editor.session (), *g);
				Gtk::MenuItem* mi = Gtk::manage (new Gtk::MenuItem ((collapsed ? _("Expand ") : _("Collapse ")) + g->name ()));
				mi->signal_activate ().connect ([this, g, collapsed] () {
					if (_editor.session ()) {
						cubase_folder_set_collapsed (*_editor.session (), *g, !collapsed);
					cubase_folder_rows_sync (_editor); /* 5.10b: redisplays, so the members are shown or hidden */
					}
				});
				menu->append (*mi);
			}
		}
		menu->show_all ();
		menu->popup (ev->button, ev->time);
		return true;
	}

	bool rows_menu (GdkEventButton* ev) {
		if (ev->button != 1 && ev->button != 3) {
			return false;
		}
		Gtk::Menu* menu = cubase_track_rows_menu (_editor);
		menu->popup (ev->button, ev->time);
		return true;
	}

	void toggle_zero_x () {
		cubase_set_zero_crossing (!cubase_zero_crossing_on ());
		sync_states ();
	}

	void config_changed (std::string const& name) {
		if (name == "edit-mode") {
			sync_states ();
		}
	}

	/* Quantize Value: the 21 entries and a Setup item that is not wired yet. */
	bool quantize_menu (GdkEventButton* ev) {
		if (ev->button != 1 && ev->button != 3) {
			return false;
		}
		Gtk::Menu* menu = Gtk::manage (new Gtk::Menu);
		for (int i = 0; i < cubase_quantize_count (); ++i) {
			Gtk::MenuItem* mi = Gtk::manage (new Gtk::MenuItem (cubase_quantize_label (i)));
			mi->signal_activate ().connect ([this, i] () { apply_quantize (i); });
			menu->append (*mi);
		}
		Gtk::SeparatorMenuItem* sep = Gtk::manage (new Gtk::SeparatorMenuItem);
		menu->append (*sep);
		/* the base: what the values are measured against (see cubase_quantize.h) */
		for (int b = 0; b < 3; ++b) {
			CubaseQuantizeBase base = (CubaseQuantizeBase) b;
			Gtk::MenuItem* bi = Gtk::manage (new Gtk::MenuItem (std::string (_("Base: ")) + cubase_quantize_base_label (base)));
			bi->signal_activate ().connect ([this, base] () {
				cubase_set_quantize_base (base);
				int const q = cubase_current_quantize ();
				_editor.set_grid_type (grid_type_for_ticks (cubase_quantize_grid_ticks (q)));
				_quantize->set_text (cubase_quantize_label (q));
			});
			menu->append (*bi);
		}
		menu->append (*Gtk::manage (new Gtk::SeparatorMenuItem));
		Gtk::MenuItem* setup = Gtk::manage (new Gtk::MenuItem (_("Setup... (follow-up 5.7b, not built)")));
		setup->set_sensitive (false);
		menu->append (*setup);
		menu->show_all ();
		menu->popup (ev->button, ev->time);
		return true;
	}

	/* The editor grid for a Cubase length, by its grid length in ticks (see cubase_quantize.cc). */
	static Editing::GridType grid_type_for_ticks (int64_t ticks) {
		switch (ticks) {
		case 7680: return Editing::GridTypeBar;
		case 1920: return Editing::GridTypeBeat;
		case 960:  return Editing::GridTypeBeatDiv2;
		case 480:  return Editing::GridTypeBeatDiv4;
		case 240:  return Editing::GridTypeBeatDiv8;
		case 120:  return Editing::GridTypeBeatDiv16;
		case 640:  return Editing::GridTypeBeatDiv3;
		case 320:  return Editing::GridTypeBeatDiv6;
		case 160:  return Editing::GridTypeBeatDiv12;
		case 80:   return Editing::GridTypeBeatDiv24;
		}
		return Editing::GridTypeBeat;
	}

	void apply_quantize (int i) {
		cubase_set_current_quantize (i);
		_editor.set_grid_type (grid_type_for_ticks (cubase_quantize_grid_ticks (i)));
		_quantize->set_text (cubase_quantize_label (i));
	}

	void apply_snap_type (CubaseSnapType t) {
		bool marks, playhead, regions;
		cubase_snap_targets_for (t, marks, playhead, regions);
		UIConfiguration& uic = UIConfiguration::instance ();
		uic.set_snap_to_marks (marks);
		uic.set_snap_to_playhead (playhead);
		uic.set_snap_to_region_start (regions);
		uic.set_snap_to_region_end (regions);
		uic.set_snap_to_region_sync (regions);
		cubase_remember_snap_type (t);
		_snap_type->set_text (cubase_snap_type_label (t));
	}

private:
	Editor& _editor;
	ToolGroup _tools;
	PBD::ScopedConnection _mode_connection;
	bool _actions_connected;
	CubaseToolbarButton* _mixer;
	CubaseToolbarButton* _autoscroll;
	ArdourButton* _snap_toggle;
	ArdourButton* _snap_type;
	ArdourButton* _quantize;
	ArdourButton* _edit_mode;
	ArdourButton* _edit_point;
	ArdourButton* _zero_x;
	PBD::ScopedConnection _config_connection;

	void add_tool (Icon icon, std::string const& name, Editing::MouseMode mode) {
		CubaseToolbarButton* b = Gtk::manage (new CubaseToolbarButton (icon, name));
		_tools.buttons.push_back (b);
		_tools.modes.push_back (mode);
		b->signal_clicked.connect (sigc::bind (sigc::mem_fun (_tools, &ToolGroup::select), b, mode));
		pack_start (*b, false, false);
	}

	void toggle_mixer () {
		Glib::RefPtr<Gtk::ToggleAction> m = ActionManager::get_toggle_action (X_("Editor"), X_("show-editor-mixer"), false);
		if (m) {
			m->set_active (!m->get_active ());
		}
		sync_states ();
	}

	void toggle_autoscroll () {
		Glib::RefPtr<Gtk::ToggleAction> f = ActionManager::get_toggle_action (X_("EditorEditing"), X_("toggle-follow-playhead"), false);
		if (f) {
			f->set_active (!f->get_active ());
		}
		sync_states ();
	}
};

/* Task 4.5 measurement (ARBASE_TRACE_WIDTH=1 in the environment): the requested width of each child of the
 * window's upper widgets (top bar and toolbar), printed to stderr after the window is up. Not used otherwise. */
static void
cubase_trace_widths (Gtk::Widget* w, int depth, const std::string& indent)
{
	Gtk::Container* c = dynamic_cast<Gtk::Container*> (w);
	if (!c || depth > 12) {
		return;
	}
	std::vector<Gtk::Widget*> kids = c->get_children ();
	for (std::vector<Gtk::Widget*>::const_iterator k = kids.begin (); k != kids.end (); ++k) {
		Gtk::Requisition r = (*k)->size_request ();
		if (r.width >= 120) std::cerr << "ARBTRACE " << indent << G_OBJECT_TYPE_NAME ((*k)->gobj ()) << " name=\"" << (*k)->get_name () << "\" w=" << r.width << " h=" << r.height << std::endl;
		cubase_trace_widths (*k, depth + 1, indent + "  ");
	}
}

void
cubase_toolbar_attach (Editor& editor, Gtk::Box& parent)
{
	if (!cubase_ui_style_active ()) {
		return;
	}
	CubaseToolbar* bar = Gtk::manage (new CubaseToolbar (editor));
	parent.pack_start (*bar, false, false);
	bar->show_all ();
	if (getenv ("ARBASE_TRACE_WIDTH")) {
		Gtk::Widget* bw = bar;
		Glib::signal_timeout ().connect ([bw] () {
			Gtk::Widget* top = bw->get_toplevel ();
			std::cerr << "ARBTRACE window scale-ok" << std::endl;
			cubase_trace_widths (top, 0, "");
			std::cerr << "ARBTRACE toolbar" << std::endl;
			cubase_trace_widths (bw, 0, "");
			return false;
		}, 4000);
	}
}
