/*
 * Arbase: the Classic Arranger Inspector. See cubase_inspector.h.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#include <memory>

#include <ytkmm/box.h>
#include <ytkmm/eventbox.h>
#include <ytkmm/label.h>
#include <ytkmm/scrolledwindow.h>

#include "pbd/i18n.h"
#include "pbd/controllable.h"
#include "pbd/signals.h"
#include "pbd/controllable.h"

#include "ardour/audio_track.h"
#include "ardour/route.h"
#include "ardour/session.h"
#include "ardour/track.h"

#include "gtkmm2ext/gui_thread.h"
#include "gtkmm2ext/widget_state.h"
#include "widgets/ardour_button.h"
#include "widgets/tooltips.h"

#include "cubase_inspector.h"
#include "editor.h"
#include "public_editor.h"
#include "route_time_axis.h"
#include "selection.h"

using namespace ARDOUR;
using namespace ArdourWidgets;
using namespace PBD;

namespace {

Gtk::Label*
white_label (std::string const& text)
{
	Gtk::Label* l = manage (new Gtk::Label (text));
	l->modify_fg (Gtk::STATE_NORMAL, Gdk::Color ("#ffffff"));
	return l;
}

/* A section with a title bar; clicking the title shows or hides the body. */
class CubaseInspectorSection : public Gtk::VBox
{
public:
	CubaseInspectorSection (std::string const& title)
		: Gtk::VBox (false, 2)
		, _title (white_label ("▾ " + title))
		, _body (false, 2)
		, _open (true)
	{
		_title_box.set_visible_window (true);
		_title_box.modify_bg (Gtk::STATE_NORMAL, Gdk::Color ("#202020"));
		_title_box.add_events (Gdk::BUTTON_PRESS_MASK);
		_title_box.add (*_title);
		_title_box.signal_button_press_event ().connect ([this] (GdkEventButton*) { toggle (); return true; });
		pack_start (_title_box, false, false);
		pack_start (_body, false, false);
		_body.set_border_width (4);
	}

	/* The NEW placeholder for a section: a disabled line that says what is missing. */
	void add_new (std::string const& what) {
		Gtk::Label* l = white_label (what + _(" (NEW, not wired yet)"));
		l->set_sensitive (false);
		_body.pack_start (*l, false, false);
	}

	Gtk::VBox& body () { return _body; }

private:
	Gtk::EventBox _title_box;
	Gtk::Label*   _title;
	Gtk::VBox     _body;
	bool          _open;

	void toggle () {
		_open = !_open;
		std::string t = _title->get_text ();
		_title->set_text ((_open ? "▾ " : "▸ ") + t.substr (t.find (' ') + 1));
		if (_open) {
			_body.show ();
		} else {
			_body.hide ();
		}
	}
};

} // namespace

class CubaseInspector : public Gtk::VBox
{
public:
	explicit CubaseInspector (Editor& ed)
		: Gtk::VBox (false, 4)
		, _editor (ed)
		, _track_name (white_label (""))
		, _mute (ArdourButton::default_elements, true)
		, _solo (ArdourButton::default_elements, true)
		, _content (false, 4)
	{
		set_border_width (4);
		modify_bg (Gtk::STATE_NORMAL, Gdk::Color ("#000000"));
		set_size_request (200, -1); /* fixed width: the panel content must not move the track area */

		_mute.set_text (_("Mute"));
		_solo.set_text (_("Solo"));
		_mute.signal_clicked.connect (sigc::mem_fun (*this, &CubaseInspector::mute_clicked));
		_solo.signal_clicked.connect (sigc::mem_fun (*this, &CubaseInspector::solo_clicked));

		Gtk::HBox* buttons = manage (new Gtk::HBox (false, 4));
		buttons->pack_start (_mute, false, false);
		buttons->pack_start (_solo, false, false);

		pack_start (*_track_name, false, false);
		pack_start (*buttons, false, false);

		Gtk::ScrolledWindow* scroll = manage (new Gtk::ScrolledWindow ());
		scroll->set_policy (Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
		scroll->add (_content);
		pack_start (*scroll, true, true);

		/* The track list is rebuilt after TracksChanged is sent: refresh on the next idle, when it is final. */
		_editor.get_selection ().TracksChanged.connect (sigc::mem_fun (*this, &CubaseInspector::refresh_later));
		refresh ();
	}

private:
	Editor&                 _editor;
	Gtk::Label*             _track_name;
	ArdourButton            _mute;
	ArdourButton            _solo;
	Gtk::VBox               _content;
	std::shared_ptr<Route>  _route;
	PBD::ScopedConnectionList _route_connections;
	bool                    _updating;

	void refresh_later () {
		Glib::signal_idle ().connect_once (sigc::mem_fun (*this, &CubaseInspector::refresh));
	}

	/* Show the first selected track's panel. */
	void refresh () {
		_route.reset ();
		TrackSelection const& ts = _editor.get_selection ().tracks;
		for (TrackSelection::const_iterator i = ts.begin (); i != ts.end (); ++i) {
			RouteTimeAxisView* rtav = dynamic_cast<RouteTimeAxisView*> (*i);
			if (rtav) {
				_route = rtav->route ();
				break;
			}
		}

		_route_connections.drop_connections ();
		clear_content ();

		if (!_route) {
			_track_name->set_text (_("No track selected"));
			_mute.set_sensitive (false);
			_solo.set_sensitive (false);
			return;
		}

		_track_name->set_text (_route->name ());
		_mute.set_sensitive (true);
		_solo.set_sensitive (true);
		_route->mute_control ()->Changed.connect (_route_connections, invalidator (*this), std::bind (&CubaseInspector::sync_buttons, this), gui_context ());
		_route->solo_control ()->Changed.connect (_route_connections, invalidator (*this), std::bind (&CubaseInspector::sync_buttons, this), gui_context ());
		sync_buttons ();

		if (std::dynamic_pointer_cast<AudioTrack> (_route)) {
			build_audio_panel ();
		} else {
			/* MIDI, bus, FX and folder panels are split out (see 5-project-window/3-inspector.md) */
			Gtk::Label* l = white_label (_("This track type has no Classic Arranger panel yet (NEW, see the task split)."));
			l->set_line_wrap (true);
			_content.pack_start (*l, false, false);
		}
		_content.show_all ();
	}

	void clear_content () {
		_content.foreach (sigc::mem_fun (_content, &Gtk::Container::remove));
	}

	/* The Audio track panel: the sections of the Inspector spec, in order. */
	void build_audio_panel () {
		CubaseInspectorSection* sec;

		sec = manage (new CubaseInspectorSection (_("Audio In/Out")));
		sec->add_new (_("Input and output routing"));
		_content.pack_start (*sec, false, false);

		sec = manage (new CubaseInspectorSection (_("Volume and Pan")));
		sec->add_new (_("Volume"));
		sec->add_new (_("Pan"));
		_content.pack_start (*sec, false, false);

		sec = manage (new CubaseInspectorSection (_("Inserts")));
		sec->add_new (_("Audio inserts (8)"));
		_content.pack_start (*sec, false, false);

		sec = manage (new CubaseInspectorSection (_("EQ")));
		sec->add_new (_("Equaliser (4 bands)"));
		_content.pack_start (*sec, false, false);

		sec = manage (new CubaseInspectorSection (_("Sends")));
		sec->add_new (_("Sends (8)"));
		_content.pack_start (*sec, false, false);

		sec = manage (new CubaseInspectorSection (_("Channel")));
		sec->add_new (_("Channel settings"));
		_content.pack_start (*sec, false, false);

		sec = manage (new CubaseInspectorSection (_("Notepad")));
		sec->add_new (_("Notepad text"));
		_content.pack_start (*sec, false, false);

		sec = manage (new CubaseInspectorSection (_("Quick Controls")));
		sec->add_new (_("Quick Controls (8 slots)"));
		_content.pack_start (*sec, false, false);
	}

	void sync_buttons () {
		if (!_route) {
			return;
		}
		_updating = true;
		_mute.set_active_state (_route->muted_by_self () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		_solo.set_active_state (_route->self_soloed () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		_updating = false;
	}

	void mute_clicked () {
		if (_updating || !_route) {
			return;
		}
		_route->mute_control ()->set_value (_route->muted_by_self () ? 0.0 : 1.0, Controllable::NoGroup);
		sync_buttons ();
	}

	void solo_clicked () {
		if (_updating || !_route) {
			return;
		}
		_route->solo_control ()->set_value (_route->self_soloed () ? 0.0 : 1.0, Controllable::NoGroup);
		sync_buttons ();
	}
};

Gtk::Widget*
cubase_inspector_widget (Editor& editor)
{
	/* Not Gtk::manage(): show_editor_mixer(false) removes the widget from its container, and a
	 * managed widget is then destroyed. Keep one reference instead, as upstream does for
	 * current_mixer_strip, so the widget survives being hidden and shown again. */
	static CubaseInspector* inspector = 0;
	if (!inspector) {
		inspector = new CubaseInspector (editor);
		inspector->reference ();
	}
	return inspector;
}
