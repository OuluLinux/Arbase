/*
 * Arbase 5.10b: the folder as its own row in the editor's track list. See cubase_folder_row.h.
 */
#include <algorithm>

#include "ardour/route.h"
#include "ardour/route_group.h"
#include "ardour/session.h"

#include "canvas/canvas.h"

#include "pbd/i18n.h"
#include "pbd/controllable.h"

#include "gtkmm2ext/widget_state.h"

#include "cubase_folder.h"
#include "cubase_folder_row.h"
#include "editor.h"

using namespace ARDOUR;
using std::shared_ptr;
using std::string;

CubaseFolderRow::CubaseFolderRow (Session* s, PublicEditor& ed, ArdourCanvas::Canvas& canvas, shared_ptr<RouteGroup> g)
	: TimeAxisView (s, ed, 0, canvas)
	, _group (g)
	, _folder_session (s)
{
	_fold_button.set_name ("route button");
	_fold_button.set_can_focus (false);
	_fold_button.set_tweaks (ArdourWidgets::ArdourButton::TrackHeader);
	_fold_button.signal_button_release_event ().connect (sigc::mem_fun (*this, &CubaseFolderRow::fold_release), false);
	_mute_button.set_name ("mute button");
	_mute_button.set_text (S_("Mute|M"));
	_mute_button.set_can_focus (false);
	_mute_button.set_tweaks (ArdourWidgets::ArdourButton::TrackHeader);
	_mute_button.signal_button_release_event ().connect (sigc::mem_fun (*this, &CubaseFolderRow::mute_release), false);
	_solo_button.set_name ("solo button");
	_solo_button.set_text (S_("Solo|S"));
	_solo_button.set_can_focus (false);
	_solo_button.set_tweaks (ArdourWidgets::ArdourButton::TrackHeader);
	_solo_button.signal_button_release_event ().connect (sigc::mem_fun (*this, &CubaseFolderRow::solo_release), false);

	/* the same layout as a track: the name is in the top row, the buttons under it */
	controls_table.attach (_fold_button, 0, 1, 0, 1, Gtk::SHRINK, Gtk::SHRINK, 0, 0);
	controls_table.attach (_mute_button, 1, 2, 1, 2, Gtk::SHRINK, Gtk::SHRINK, 0, 0);
	controls_table.attach (_solo_button, 2, 3, 1, 2, Gtk::SHRINK, Gtk::SHRINK, 0, 0);
	_fold_button.show ();
	_mute_button.show ();
	_solo_button.show ();

	name_label.set_text (name ());
	update_buttons ();
	set_height (preset_height (HeightNormal));
}

string
CubaseFolderRow::name () const
{
	return _group ? _group->name () : string ();
}

Gdk::Color
CubaseFolderRow::color () const
{
	return Gdk::Color ("#6a6a6a");
}

string
CubaseFolderRow::state_id () const
{
	return string ("folder ") + name ();
}

shared_ptr<Stripable>
CubaseFolderRow::sort_key () const
{
	if (!_group) {
		return shared_ptr<Stripable> ();
	}
	shared_ptr<RouteList> rl = _group->route_list ();
	return rl->empty () ? shared_ptr<Stripable> () : shared_ptr<Stripable> (rl->front ());
}

void
CubaseFolderRow::update_buttons ()
{
	if (!_group) {
		return;
	}
	bool collapsed = _folder_session && cubase_folder_collapsed (*_folder_session, *_group);
	_fold_button.set_text (collapsed ? string (">") : string ("v"));
	bool all_muted = true;
	bool all_soloed = true;
	shared_ptr<RouteList> rl = _group->route_list ();
	for (RouteList::const_iterator i = rl->begin (); i != rl->end (); ++i) {
		all_muted = all_muted && (*i)->muted_by_self ();
		all_soloed = all_soloed && (*i)->self_soloed ();
	}
	bool any = !rl->empty ();
	_mute_button.set_active_state (any && all_muted ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
	_solo_button.set_active_state (any && all_soloed ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
}

bool
CubaseFolderRow::fold_release (GdkEventButton* ev)
{
	if (ev->button != 1 || !_folder_session || !_group) {
		return false;
	}
	cubase_folder_set_collapsed (*_folder_session, *_group, !cubase_folder_collapsed (*_folder_session, *_group));
	_editor.queue_redisplay_track_views (); /* the members are hidden or shown by their presentation flags */
	update_buttons ();
	return true;
}

bool
CubaseFolderRow::mute_release (GdkEventButton* ev)
{
	if (ev->button != 1 || !_group) {
		return false;
	}
	/* all members muted: unmute them all; otherwise mute them all */
	shared_ptr<RouteList> rl = _group->route_list ();
	bool all_muted = !rl->empty ();
	for (RouteList::const_iterator i = rl->begin (); i != rl->end (); ++i) {
		all_muted = all_muted && (*i)->muted_by_self ();
	}
	for (RouteList::const_iterator i = rl->begin (); i != rl->end (); ++i) {
		(*i)->mute_control ()->set_value (all_muted ? 0.0 : 1.0, PBD::Controllable::NoGroup);
	}
	update_buttons ();
	return true;
}

bool
CubaseFolderRow::solo_release (GdkEventButton* ev)
{
	if (ev->button != 1 || !_group) {
		return false;
	}
	shared_ptr<RouteList> rl = _group->route_list ();
	bool all_soloed = !rl->empty ();
	for (RouteList::const_iterator i = rl->begin (); i != rl->end (); ++i) {
		all_soloed = all_soloed && (*i)->self_soloed ();
	}
	for (RouteList::const_iterator i = rl->begin (); i != rl->end (); ++i) {
		(*i)->solo_control ()->set_value (all_soloed ? 0.0 : 1.0, PBD::Controllable::NoGroup);
	}
	update_buttons ();
	return true;
}

bool
cubase_folder_row_sort_key (TimeAxisView const* tav, shared_ptr<Stripable>& key)
{
	CubaseFolderRow const* row = dynamic_cast<CubaseFolderRow const*> (tav);
	if (!row) {
		return false;
	}
	key = row->sort_key ();
	return true;
}

void
cubase_folder_rows_sync (Editor& ed)
{
	if (!ed.session ()) {
		return;
	}
	bool added = false;
	for (RouteGroupList::const_iterator gi = ed.session ()->route_groups ().begin (); gi != ed.session ()->route_groups ().end (); ++gi) {
		shared_ptr<RouteGroup> g = *gi;
		if (!cubase_folder_is_folder (*ed.session (), *g)) {
			continue;
		}
		bool have = false;
		for (TrackViewList::const_iterator v = ed.track_views.begin (); v != ed.track_views.end () && !have; ++v) {
			CubaseFolderRow* row = dynamic_cast<CubaseFolderRow*> (*v);
			have = row && row->group () == g;
		}
		if (have) {
			continue;
		}
		CubaseFolderRow* row = new CubaseFolderRow (ed.session (), ed, *ed._track_canvas, g);
		ed.track_views.push_back (row);
		added = true;
	}
	(void) added;
	ed.queue_redisplay_track_views (); /* also after a collapse: the members follow their presentation flags */
}
