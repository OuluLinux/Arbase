/*
 * Arbase: the Classic Arranger Inspector. See cubase_inspector.h.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#include <memory>
#include <set>

#include <ytkmm/box.h>
#include <ytkmm/eventbox.h>
#include <ytkmm/label.h>
#include <ytkmm/scale.h>
#include <ytkmm/comboboxtext.h>
#include <ytkmm/textview.h>
#include <ytkmm/textbuffer.h>
#include <ytkmm/scrolledwindow.h>
#include <ytkmm/scrolledwindow.h>
#include <ytkmm/adjustment.h>

#include "pbd/i18n.h"
#include "pbd/controllable.h"
#include "pbd/signals.h"
#include "pbd/controllable.h"

#include "ardour/audio_track.h"
#include "ardour/event_type_map.h"
#include "ardour/gain_control.h"
#include "ardour/midi_track.h"
#include "ardour/route.h"
#include "ardour/session.h"
#include "ardour/track.h"

#include "gtkmm2ext/gui_thread.h"
#include "gtkmm2ext/keyboard.h"
#include "gtkmm2ext/widget_state.h"

#include "ardour_ui.h"
#include "mixer_strip.h"
#include "mixer_ui.h"
#include "widgets/ardour_button.h"
#include "widgets/tooltips.h"

#include "cubase_inspector.h"
#include "editor.h"
#include "public_editor.h"
#include "route_time_axis.h"
#include "selection.h"
#include "cubase_folder.h" /* Arbase 5.10 */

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
		l->set_line_wrap (true);
		l->set_alignment (0.0, 0.5);
		l->set_size_request (170, -1); /* wrap inside the 200 px panel */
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
		, _gain_adj (0.0, 0.0, 1.0, 0.001, 0.01)
		, _pan_adj (0.5, 0.0, 1.0, 0.001, 0.01)
		, _mute (ArdourButton::default_elements, true)
		, _solo (ArdourButton::default_elements, true)
		, _content (false, 4)
	{
		set_border_width (4);
		modify_bg (Gtk::STATE_NORMAL, Gdk::Color ("#000000"));
		_gain_adj.signal_value_changed ().connect (sigc::mem_fun (*this, &CubaseInspector::gain_moved));
		_pan_adj.signal_value_changed ().connect (sigc::mem_fun (*this, &CubaseInspector::pan_moved));
		set_size_request (200, -1); /* fixed width: the panel content must not move the track area */

		_mute.set_text (_("Mute"));
		_solo.set_text (_("Solo"));
		_mute.signal_clicked.connect (sigc::mem_fun (*this, &CubaseInspector::mute_clicked));
		_solo.signal_clicked.connect (sigc::mem_fun (*this, &CubaseInspector::solo_clicked));
		_freeze.set_text (_("Freeze")); /* Arbase 8.4b: the route freeze, as the track menu's */
		_freeze.signal_clicked.connect (sigc::mem_fun (*this, &CubaseInspector::freeze_clicked));

		Gtk::HBox* buttons = manage (new Gtk::HBox (false, 4));
		buttons->pack_start (_mute, false, false);
		buttons->pack_start (_solo, false, false);
		buttons->pack_start (_freeze, false, false);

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
	MixerStrip*             _strip = 0;
	Gtk::Adjustment         _gain_adj;
	Gtk::Adjustment         _pan_adj;
	ArdourButton            _mute;
	ArdourButton            _solo;
	ArdourButton            _freeze; /* Arbase 8.4b */
	Gtk::VBox               _content;
	std::shared_ptr<Route>  _route;
	std::shared_ptr<RouteGroup> _folder; /* Arbase 5.10: the folder the selected track is in, or 0 */
	std::vector<Gtk::VBox*> _qc_slot_holder; /* 5.3f: the slider holder of each Quick Controls slot (this panel) */
	std::vector<std::shared_ptr<PBD::ScopedConnection> > _qc_conn; /* one per Quick Controls slot */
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
		_route->gain_control ()->Changed.connect (_route_connections, invalidator (*this), std::bind (&CubaseInspector::sync_levels, this), gui_context ());
		if (std::shared_ptr<AutomationControl> pan = _route->pan_azimuth_control ()) {
			pan->Changed.connect (_route_connections, invalidator (*this), std::bind (&CubaseInspector::sync_levels, this), gui_context ());
		}
		sync_levels ();

		if (strip ()) {
			strip ()->set_route (_route);
		}
		_folder = _editor.session () ? cubase_folder_of (*_editor.session (), _route) : std::shared_ptr<RouteGroup> ();
		if (_folder) {
			build_folder_panel (); /* Arbase 5.10 */
		} else {
			build_panel (panel_for (_route));
		}
		_content.show_all ();
	}

	/* The hidden strip that owns the processor box (5.3d). Created lazily, kept alive like this
	 * Inspector, never shown. Its processor box is taken out of the strip's own packing. */
	MixerStrip* strip () {
		if (!_strip) {
			if (!_editor.session () || !ARDOUR_UI::instance ()->the_mixer ()) {
				return 0;
			}
			_strip = new MixerStrip (*ARDOUR_UI::instance ()->the_mixer (), _editor.session (), false);
			_strip->reference ();
			Gtk::Container* c = _strip->arbase_processor_box ().get_parent ();
			if (c) {
				c->remove (_strip->arbase_processor_box ());
			}
		}
		return _strip;
	}

	/* The processor box must leave its section before the sections are destroyed. */
	void release_processor_box () {
		if (!_strip) {
			return;
		}
		Gtk::Container* c = _strip->arbase_processor_box ().get_parent ();
		if (c) {
			c->remove (_strip->arbase_processor_box ());
		}
	}

	void clear_content () {
		release_processor_box ();
		_content.foreach (sigc::mem_fun (_content, &Gtk::Container::remove));
		_qc_slot_holder.clear ();
		_qc_conn.clear (); /* disconnects the sliders from the old controls */
	}

	/* Which panel a route gets: Audio track, MIDI track, or Bus/FX/Group (5.3a, 5.3b). */
	enum PanelKind { AudioPanel, MidiPanel, BusPanel };

	static PanelKind panel_for (std::shared_ptr<Route> r) {
		if (std::dynamic_pointer_cast<AudioTrack> (r)) {
			return AudioPanel;
		}
		if (std::dynamic_pointer_cast<MidiTrack> (r)) {
			return MidiPanel;
		}
		return BusPanel;
	}

	/* Sections of each panel, in the order of the Inspector spec. A section is a title and the
	 * widgets it holds: "NEW" items are not wired yet. */
	struct Section {
		const char* title;
		std::vector<std::string> items;
		bool levels = false;    /* the Volume and Pan sliders, instead of NEW items */
		bool processor = false; /* the strip's processor box (Inserts; Sends are in it too) */
		bool notepad = false;   /* 5.3f: a multi-line text, kept in the route's extra XML */
		bool quick = false;     /* 5.3f: 8 Quick Controls slots, kept in the route's extra XML */
	};

	std::vector<Section> sections_for (PanelKind k) const {
		switch (k) {
		case AudioPanel:
			return {
				{ _("Audio In/Out"), { _("Input and output routing") } },
				{ _("Volume and Pan"), {}, true },
				{ _("Inserts"), {}, false, true },
				{ _("EQ"), { _("Equaliser (4 bands)") } },
				{ _("Sends"), { _("Sends are in the Inserts box above") } },
				{ _("Channel"), { _("Channel settings") } },
				{ _("Notepad"), {}, false, false, true },
				{ _("Quick Controls"), {}, false, false, false, true },
			};
		case MidiPanel:
			return {
				{ _("MIDI Input"), { _("MIDI input (default: All MIDI Inputs)") } },
				{ _("Instrument"), { _("Instrument selector"), _("VST Expression") } },
				{ _("Drum Map and Presets"), { _("Drum map"), _("Track presets") } },
				{ _("MIDI Inserts"), {}, false, true },
				{ _("MIDI Fader"), {}, true },
				{ _("Sends"), { _("Sends are in the Inserts box above") } },
				{ _("Channel"), { _("Channel settings") } },
				{ _("Notepad"), {}, false, false, true },
				{ _("Quick Controls"), {}, false, false, false, true },
			};
		case BusPanel:
			return {
				{ _("Volume and Pan"), {}, true },
				{ _("Output"), { _("Output routing") } },
				{ _("Audio Inserts"), {}, false, true },
				{ _("EQ"), { _("Equaliser (4 bands)") } },
				{ _("Sends"), { _("Sends are in the Inserts box above") } },
				{ _("Channel"), { _("Channel settings") } },
				{ _("Notepad"), {}, false, false, true },
			};
		}
		return {};
	}

	/* Volume and pan sliders. The adjustments persist; the sliders are rebuilt with the panel. */
	void add_levels (CubaseInspectorSection& box) {
		Gtk::Label* vl = white_label (_("Volume"));
		Gtk::HScale* vs = manage (new Gtk::HScale (_gain_adj));
		vs->set_draw_value (false);
		vs->set_size_request (170, -1);
		box.body ().pack_start (*vl, false, false);
		box.body ().pack_start (*vs, false, false);

		Gtk::Label* pl = white_label (_("Pan"));
		Gtk::HScale* ps = manage (new Gtk::HScale (_pan_adj));
		ps->set_draw_value (false);
		ps->set_size_request (170, -1);
		box.body ().pack_start (*pl, false, false);
		box.body ().pack_start (*ps, false, false);

		/* no panner (for example a bus without one) or no route: nothing to move */
		vs->set_sensitive (_route != 0);
		ps->set_sensitive (_route && _route->pan_azimuth_control ());
	}

	/* The sliders show the route's gain and pan. */
	void sync_levels () {
		if (!_route) {
			return;
		}
		_updating = true;
		std::shared_ptr<GainControl> g = _route->gain_control ();
		_gain_adj.set_value (g->internal_to_interface (g->get_value ()));
		if (std::shared_ptr<AutomationControl> pan = _route->pan_azimuth_control ()) {
			_pan_adj.set_value (pan->get_value ());
		}
		_updating = false;
	}

	void gain_moved () {
		if (_updating || !_route) {
			return;
		}
		std::shared_ptr<GainControl> g = _route->gain_control ();
		g->set_value (g->interface_to_internal (_gain_adj.get_value ()), Controllable::NoGroup);
	}

	void pan_moved () {
		if (_updating || !_route) {
			return;
		}
		if (std::shared_ptr<AutomationControl> pan = _route->pan_azimuth_control ()) {
			pan->set_value (_pan_adj.get_value (), Controllable::NoGroup);
		}
	}

	/* 5.3f: the controls a Quick Controls slot can take: the fader, trim and pan (kept on the route's processors,
	 * so not in all_automatable_params) and the route's own automatable controls. One entry per symbol. */
	static std::vector<std::shared_ptr<AutomationControl> > quick_candidates (Route& r) {
		std::vector<std::shared_ptr<AutomationControl> > out;
		std::vector<std::shared_ptr<AutomationControl> > first;
		first.push_back (r.gain_control ());
		first.push_back (r.trim_control ());
		first.push_back (r.pan_azimuth_control ());
		for (Evoral::Parameter const& p : r.all_automatable_params ()) {
			first.push_back (r.automation_control (p));
		}
		std::set<std::string> seen;
		for (std::shared_ptr<AutomationControl> ac : first) {
			if (!ac) {
				continue;
			}
			std::string sym = ARDOUR::EventTypeMap::instance ().to_symbol (ac->parameter ());
			if (seen.insert (sym).second) {
				out.push_back (ac);
			}
		}
		return out;
	}

	/* 5.3f Notepad: a multi-line text in the selected route's extra XML, property "notepad". Saved with the session. */
	void add_notepad (CubaseInspectorSection& box) {
		if (!_route) {
			return;
		}
		std::shared_ptr<Route> r = _route;
		Gtk::TextView* tv = manage (new Gtk::TextView);
		tv->set_wrap_mode (Gtk::WRAP_WORD);
		XMLNode* node = r->extra_xml ("Arbase");
		XMLProperty const* prop = node ? node->property ("notepad") : 0;
		if (prop) {
			tv->get_buffer ()->set_text (prop->value ());
		}
		/* Typed keys go to the text, not to the editor shortcuts (space would start the transport). */
		tv->signal_focus_in_event ().connect ([] (GdkEventFocus*) { Gtkmm2ext::Keyboard::magic_widget_grab_focus (); return false; });
		tv->signal_focus_out_event ().connect ([] (GdkEventFocus*) { Gtkmm2ext::Keyboard::magic_widget_drop_focus (); return false; });
		tv->get_buffer ()->signal_changed ().connect ([r, tv] () {
			r->extra_xml ("Arbase", true)->set_property ("notepad", std::string (tv->get_buffer ()->get_text ()));
		});
		Gtk::ScrolledWindow* sw = manage (new Gtk::ScrolledWindow);
		sw->set_policy (Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
		sw->set_size_request (170, 90);
		sw->add (*tv);
		box.body ().pack_start (*sw, false, false);
	}

	/* 5.3f Quick Controls: 8 slots, each a combo of the route's automatable parameters and a slider bound to the
	 * chosen one. The choice is <QuickControl slot="N" param="SYMBOL"/> in the route's extra XML "Arbase". */
	void add_quick_controls (CubaseInspectorSection& box) {
		if (!_route) {
			return;
		}
		for (int slot = 0; slot < 8; ++slot) {
			Gtk::HBox* row = manage (new Gtk::HBox (false, 2));
			Gtk::ComboBoxText* combo = manage (new Gtk::ComboBoxText);
			Gtk::VBox* holder = manage (new Gtk::VBox (false, 0));
			combo->append_text (_("None"));
			std::string cur = quick_control_param (*_route, slot);
			std::vector<std::string> syms;
			int active = 0;
			for (std::shared_ptr<AutomationControl> ac : quick_candidates (*_route)) {
				std::string sym = ARDOUR::EventTypeMap::instance ().to_symbol (ac->parameter ());
				syms.push_back (sym);
				combo->append_text (ac->name ());
				if (sym == cur) {
					active = (int) syms.size ();
				}
			}
			combo->set_active (active);
			row->pack_start (*combo, true, true);
			row->pack_start (*holder, false, false);
			box.body ().pack_start (*row, false, false);
			_qc_slot_holder.push_back (holder);
			bind_quick_control (slot, active > 0 ? syms[active - 1] : std::string ());
			combo->signal_changed ().connect ([this, slot, syms, combo] () {
				int i = combo->get_active_row_number ();
				std::string sym = (i > 0 && i <= (int) syms.size ()) ? syms[i - 1] : std::string ();
				set_quick_control_param (slot, sym);
				bind_quick_control (slot, sym);
			});
		}
	}

	/* The slider for a slot: bound to the control of the symbol (empty: no slider). Replaces the old slider. */
	void bind_quick_control (int slot, std::string const& sym) {
		if (slot >= (int) _qc_slot_holder.size ()) {
			return;
		}
		if ((int) _qc_conn.size () <= slot) {
			_qc_conn.resize (slot + 1);
		}
		_qc_conn[slot].reset (new PBD::ScopedConnection); /* the old connection to the old control ends here */
		Gtk::VBox* holder = _qc_slot_holder[slot];
		holder->foreach (sigc::mem_fun (*holder, &Gtk::Container::remove));
		if (sym.empty () || !_route) {
			return;
		}
		std::shared_ptr<AutomationControl> ac;
		for (std::shared_ptr<AutomationControl> c : quick_candidates (*_route)) {
			if (ARDOUR::EventTypeMap::instance ().to_symbol (c->parameter ()) == sym) {
				ac = c;
				break;
			}
		}
		if (!ac) {
			return;
		}
		Gtk::HScale* sc = manage (new Gtk::HScale (0.0, 1.0, 0.01));
		sc->set_draw_value (false);
		sc->set_size_request (110, -1);
		sc->set_value (ac->get_interface ());
		sc->signal_value_changed ().connect ([ac, sc] () {
			if (std::fabs (sc->get_value () - ac->get_interface ()) > 1e-4) {
				ac->set_interface (sc->get_value ());
			}
		});
		/* the control may change elsewhere (fader, automation): the slider follows it */
		ac->Changed.connect_same_thread (*_qc_conn[slot], [ac, sc] (bool, PBD::Controllable::GroupControlDisposition) {
			float v = ac->get_interface ();
			if (std::fabs (sc->get_value () - v) > 1e-4) {
				sc->set_value (v);
			}
		});
		holder->pack_start (*sc, false, false);
		holder->show_all ();
	}

	static std::string quick_control_param (Route& r, int slot) {
		XMLNode* node = r.extra_xml ("Arbase");
		if (!node) {
			return std::string ();
		}
		for (XMLNodeList::const_iterator i = node->children ().begin (); i != node->children ().end (); ++i) {
			int s = -1;
			std::string param;
			if ((*i)->name () == "QuickControl" && (*i)->get_property ("slot", s) && s == slot && (*i)->get_property ("param", param)) {
				return param;
			}
		}
		return std::string ();
	}

	/* Rewrites all 8 slots: the nodes of the old list go, the new list has the chosen params. */
	void set_quick_control_param (int slot, std::string const& sym) {
		std::vector<std::string> params (8);
		for (int s = 0; s < 8; ++s) {
			params[s] = s == slot ? sym : quick_control_param (*_route, s);
		}
		XMLNode* node = _route->extra_xml ("Arbase", true);
		node->remove_nodes ("QuickControl");
		for (int s = 0; s < 8; ++s) {
			if (!params[s].empty ()) {
				XMLNode* q = new XMLNode ("QuickControl");
				q->set_property ("slot", s);
				q->set_property ("param", params[s]);
				node->add_child_nocopy (*q);
			}
		}
	}

	/* The folder panel (5.10): the folder's Contents (its member tracks) and the Notepad (5.3f). */
	void build_folder_panel () {
		CubaseInspectorSection* contents = manage (new CubaseInspectorSection (_("Contents")));
		std::vector<std::string> names = cubase_folder_contents (*_folder);
		for (std::vector<std::string>::const_iterator n = names.begin (); n != names.end (); ++n) {
			contents->body ().pack_start (*white_label (*n), false, false);
		}
		_content.pack_start (*contents, false, false);
		CubaseInspectorSection* notes = manage (new CubaseInspectorSection (_("Notepad")));
		add_notepad (*notes); /* 5.3f: the folder's member, the selected route, keeps the text */
		_content.pack_start (*notes, false, false);
	}

	void build_panel (PanelKind k) {
		for (Section const& sec : sections_for (k)) {
			CubaseInspectorSection* box = manage (new CubaseInspectorSection (sec.title));
			if (sec.levels) {
				add_levels (*box);
			}
			if (sec.processor && strip ()) {
				ProcessorBox& pb = strip ()->arbase_processor_box ();
				pb.set_size_request (170, 220);
				box->body ().pack_start (pb, true, true);
			}
			if (sec.notepad) {
				add_notepad (*box);
			}
			if (sec.quick) {
				add_quick_controls (*box);
			}
			for (std::string const& item : sec.items) {
				box->add_new (item);
			}
			_content.pack_start (*box, false, false);
		}
	}

	void sync_buttons () {
		if (!_route) {
			return;
		}
		_updating = true;
		_mute.set_active_state (_route->muted_by_self () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		_solo.set_active_state (_route->self_soloed () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		std::shared_ptr<Track> trk = std::dynamic_pointer_cast<Track> (_route); /* 8.4b: Freeze for tracks only */
		_freeze.set_visible (trk != 0);
		_freeze.set_text (trk && trk->freeze_state () == Track::Frozen ? _("Unfreeze") : _("Freeze"));
		_updating = false;
	}

	void freeze_clicked () {
		if (_route) {
			_editor.cubase_toggle_freeze (_route);
		}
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
