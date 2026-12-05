/*
 * Arbase: the Classic Arranger Info Line. See cubase_info_line.h.
 *
 * This file is part of Arbase, which is licensed under the GNU GPL v2 or later,
 * the same as Ardour.
 */

#include <functional>

#include <ytkmm/box.h>
#include <ytkmm/entry.h>
#include <ytkmm/eventbox.h>
#include <ytkmm/label.h>

#include "pbd/i18n.h"
#include "pbd/signals.h"
#include "pbd/stateful_diff_command.h"

#include "ardour/audioregion.h"
#include "ardour/midi_region.h"
#include "ardour/region.h"
#include "ardour/session.h"

#include "gtkmm2ext/gtk_ui.h"
#include "widgets/ardour_button.h"
#include "widgets/tooltips.h"

#include "audio_clock.h"
#include "cubase_info_line.h"
#include "cubase_ui_style.h"
#include "editor.h"
#include "public_editor.h"
#include "region_view.h"
#include "selection.h"

using namespace ARDOUR;
using namespace PBD;
using namespace ArdourWidgets;

namespace {

Gdk::Color
white ()
{
	return Gdk::Color ("#ffffff");
}

Gdk::Color
black ()
{
	return Gdk::Color ("#000000");
}

Gtk::Label*
white_label (std::string const& text)
{
	Gtk::Label* l = manage (new Gtk::Label (text));
	l->modify_fg (Gtk::STATE_NORMAL, white ());
	l->modify_fg (Gtk::STATE_INSENSITIVE, Gdk::Color ("#777777"));
	return l;
}

} // namespace

class CubaseInfoLine : public Gtk::EventBox
{
public:
	explicit CubaseInfoLine (Editor& ed)
		: _editor (ed)
		, _kind (white_label (""))
		, _start (X_("cubase-info-start"), true, "", true, false)
		, _end (X_("cubase-info-end"), true, "", true, false)
		, _length (X_("cubase-info-length"), true, "", true, false, true)
		, _offset (X_("cubase-info-offset"), true, "", false, false)
		, _mute (ArdourButton::default_elements, true)
		, _new_box (false, 6)
		, _updating (false)
	{
		set_visible_window (true); /* paint the black background ourselves */
		modify_bg (Gtk::STATE_NORMAL, black ());

		Gtk::HBox* row = manage (new Gtk::HBox (false, 6));
		row->set_border_width (2);
		add (*row);

		row->pack_start (*_kind, false, false);

		_name.modify_base (Gtk::STATE_NORMAL, black ());
		_name.modify_text (Gtk::STATE_NORMAL, white ());
		_name.set_width_chars (18);
		/* Name is a label until it is clicked; it becomes an entry, and returns to the label on focus-out. */
		_name.signal_activate ().connect (sigc::mem_fun (*this, &CubaseInfoLine::name_leave));
		_name.signal_focus_out_event ().connect ([this] (GdkEventFocus*) { name_leave (); return false; });
		_name_label_box.set_visible_window (true);
		_name_label_box.modify_bg (Gtk::STATE_NORMAL, black ());
		_name_label_box.add_events (Gdk::BUTTON_PRESS_MASK);
		_name_label_box.add (_name_label);
		_name_label_box.signal_button_press_event ().connect ([this] (GdkEventButton*) { name_enter (); return true; });
		_name_label.modify_fg (Gtk::STATE_NORMAL, white ());
		_name_label.set_size_request (120, -1);
		_name_label.set_alignment (0.0, 0.5);
		_name.set_no_show_all (true);
		_name.hide (); /* the label shows until the name is clicked */
		_name_label_box.set_no_show_all (false);
		row->pack_start (*white_label (_("Name")), false, false);
		row->pack_start (_name_label_box, false, false);
		row->pack_start (_name, false, false);

		/* the clocks use the project's display format and edit on focus, as in the region editor */
		_start.set_session (_editor.session ());
		_end.set_session (_editor.session ());
		_length.set_session (_editor.session ());
		_start.ValueChanged.connect (sigc::mem_fun (*this, &CubaseInfoLine::start_changed));
		_end.ValueChanged.connect (sigc::mem_fun (*this, &CubaseInfoLine::end_changed));
		_length.ValueChanged.connect (sigc::mem_fun (*this, &CubaseInfoLine::length_changed));
		row->pack_start (*white_label (_("Start")), false, false);
		row->pack_start (_start, false, false);
		row->pack_start (*white_label (_("End")), false, false);
		row->pack_start (_end, false, false);
		row->pack_start (*white_label (_("Length")), false, false);
		row->pack_start (_length, false, false);
		row->pack_start (*white_label (_("Offset")), false, false);
		row->pack_start (_offset, false, false);

		_mute.set_text (_("Mute"));
		_mute.signal_clicked.connect (sigc::mem_fun (*this, &CubaseInfoLine::mute_clicked));
		row->pack_start (_mute, false, false);

		/* NEW fields: shown disabled until the engine property or the view exists */
		row->pack_start (_new_box, false, false);

		_editor.get_selection ().RegionsChanged.connect (sigc::mem_fun (*this, &CubaseInfoLine::refresh));
		refresh ();
	}

private:
	Editor&                 _editor;
	Gtk::Label*             _kind;
	Gtk::Entry              _name;
	Gtk::EventBox           _name_label_box;
	Gtk::Label              _name_label;
	AudioClock              _start;
	AudioClock              _end;
	AudioClock              _length;
	AudioClock              _offset;
	ArdourButton            _mute;
	Gtk::HBox               _new_box;
	std::shared_ptr<Region> _region;
	bool                    _updating;

	/* Add a disabled label for a field that is not wired yet. */
	void add_new (std::string const& text) {
		Gtk::Label* l = white_label (text);
		l->set_sensitive (false);
		l->set_tooltip_text (text + _(" (NEW, not wired yet)"));
		_new_box.pack_start (*l, false, false);
	}

	void show_new (bool audio) {
		_new_box.foreach (sigc::mem_fun (_new_box, &Gtk::Container::remove));
		if (audio) {
			add_new (_("File"));
			add_new (_("Snap"));
			add_new (_("Fade In"));
			add_new (_("Fade Out"));
			add_new (_("Volume"));
			add_new (_("Lock"));
			add_new (_("Transpose"));
			add_new (_("Fine Tune"));
			add_new (_("Key"));
		} else {
			add_new (_("Lock"));
			add_new (_("Transpose"));
			add_new (_("Velocity"));
			add_new (_("Key"));
		}
		_new_box.show_all ();
	}

	/* With no region selected, the fields stay visible but cannot be edited. */
	void set_fields_sensitive (bool on) {
		_name.set_sensitive (on);
		_start.set_sensitive (on);
		_end.set_sensitive (on);
		_length.set_sensitive (on);
		_mute.set_sensitive (on);
	}

	/* Show the properties of the selected region. */
	void refresh () {
		RegionSelection const& sel = _editor.get_selection ().regions;
		_region.reset ();
		for (RegionSelection::const_iterator i = sel.begin (); i != sel.end (); ++i) {
			_region = (*i)->region ();
			break;
		}
		_updating = true;
		/* The Info Line is built before a session exists, so the clocks get their session here. */
		_start.set_session (_editor.session ());
		_end.set_session (_editor.session ());
		_length.set_session (_editor.session ());
		_offset.set_session (_editor.session ());
		if (!_region) {
			/* 7.4b: nothing selected shows "No object selected" and empty fields, as in Cubase, not the last object */
			_kind->set_text ("");
			_name.set_text ("");
			_name_label.set_text (_("No object selected"));
			_start.set (timepos_t (), true);
			_end.set (timepos_t (), true);
			_length.set_duration (timecnt_t ());
			_offset.set (timepos_t (), true);
			_mute.set_active_state (Gtkmm2ext::Off);
			set_fields_sensitive (false);
			_updating = false;
			return;
		}
		set_fields_sensitive (true);
		bool audio = std::dynamic_pointer_cast<AudioRegion> (_region) != 0;
		_kind->set_text (audio ? _("Audio") : _("MIDI"));
		_name.set_text (_region->name ());
		_name_label.set_text (_region->name ());
		name_leave ();
		_start.set (_region->position (), true);
		_end.set (_region->nt_last (), true);
		_length.set_duration (_region->length ());
		_offset.set (_region->start (), true);
		_mute.set_active_state (_region->muted () ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
		show_new (audio);
		_updating = false;
	}

	/* Each change is one undoable command, as in the region editor. */
	void apply (std::string const& what, std::function<void ()> change) {
		if (_updating || !_region || !_region->playlist ()) {
			return;
		}
		PublicEditor::instance ().begin_reversible_command (what);
		_region->clear_changes ();
		change ();
		_editor.session ()->add_command (new StatefulDiffCommand (_region));
		PublicEditor::instance ().commit_reversible_command ();
	}

	/* Click on the name: the entry replaces the label. */
	void name_enter () {
		if (!_region) {
			return;
		}
		_name_label_box.hide ();
		_name.show ();
		_name.grab_focus ();
	}

	/* Enter or focus-out: apply the name, and go back to the label. */
	void name_leave () {
		if (!_name.is_visible ()) {
			return;
		}
		std::string n = _name.get_text ();
		if (_region && n != _region->name ()) {
			apply (_("change region name"), [this, n] () { _region->set_name (n); });
		}
		_name.hide ();
		_name_label_box.show ();
		if (_region) {
			_name_label.set_text (_region->name ());
		}
	}

	void start_changed () {
		apply (_("change region start position"), [this] () { _region->set_position (_start.last_when ()); });
	}

	void end_changed () {
		apply (_("change region end"), [this] () { _region->trim_end (_end.last_when ()); });
	}

	void length_changed () {
		apply (_("change region length"), [this] () { _region->trim_end (_region->position () + _length.current_duration ()); });
	}

	void mute_clicked () {
		if (_updating || !_region) {
			return;
		}
		bool on = !_region->muted ();
		apply (on ? _("mute region") : _("unmute region"), [this, on] () { _region->set_muted (on); });
		_mute.set_active_state (on ? Gtkmm2ext::ExplicitActive : Gtkmm2ext::Off);
	}
};

void
cubase_info_line_attach (Editor& editor, Gtk::Box& parent)
{
	if (!cubase_ui_style_active ()) {
		return;
	}
	CubaseInfoLine* line = manage (new CubaseInfoLine (editor));
	parent.pack_start (*line, false, false);
	line->show_all ();
}
