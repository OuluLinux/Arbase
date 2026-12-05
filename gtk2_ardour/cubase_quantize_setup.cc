/*
 * Arbase 5.7b: the Quantize Setup dialog.
 *
 * The spec (cubase5_main_window.md, Quantize) lists the base and the value only; it does not list more
 * fields, so the dialog has the two drop-downs and a line that shows the meter the Bar base follows.
 */
#include "cubase_quantize_setup.h"

#include <ytkmm/box.h>
#include <ytkmm/label.h>
#include <ytkmm/comboboxtext.h>

#include "ardour/session.h"

#include "ardour_dialog.h"
#include "cubase_quantize.h"

#include "pbd/i18n.h"

using namespace Gtk;

namespace {

class CubaseQuantizeSetup : public ArdourDialog
{
public:
	CubaseQuantizeSetup (ARDOUR::Session* s)
		: ArdourDialog (_("Quantize Setup"))
		, _meter (Glib::ustring (_("Bar follows the meter at the playhead: ")) + cubase_quantize_meter_label ())
	{
		cubase_quantize_follow_meter (s);
		_meter.set_text (Glib::ustring (_("Bar follows the meter at the playhead: ")) + cubase_quantize_meter_label ());

		for (int b = CubaseQuantizeBar; b <= CubaseQuantizeUseValue; ++b) {
			_base.append (cubase_quantize_base_label ((CubaseQuantizeBase) b));
		}
		_base.set_active (cubase_current_quantize_base ());
		_base.signal_changed ().connect (sigc::mem_fun (*this, &CubaseQuantizeSetup::base_changed));

		for (int i = 0; i < cubase_quantize_count (); ++i) {
			_value.append (cubase_quantize_label (i));
		}
		_value.set_active (cubase_current_quantize ());
		_value.signal_changed ().connect (sigc::mem_fun (*this, &CubaseQuantizeSetup::value_changed));

		Box* box = get_vbox ();
		HBox* row1 = manage (new HBox);
		row1->pack_start (*manage (new Label (_("Quantize Base"))), false, false, 6);
		row1->pack_start (_base, true, true, 6);
		HBox* row2 = manage (new HBox);
		row2->pack_start (*manage (new Label (_("Quantize Value"))), false, false, 6);
		row2->pack_start (_value, true, true, 6);
		box->pack_start (*row1, false, false, 6);
		box->pack_start (*row2, false, false, 6);
		box->pack_start (_meter, false, false, 6);
		add_button (_("Close"), RESPONSE_CLOSE);
		show_all_children ();
	}

private:
	void base_changed ()
	{
		cubase_set_quantize_base ((CubaseQuantizeBase) _base.get_active_row_number ());
	}

	void value_changed ()
	{
		cubase_set_current_quantize (_value.get_active_row_number ());
	}

	ComboBoxText _base;
	ComboBoxText _value;
	Label        _meter;
};

} // namespace

void
cubase_quantize_setup_run (ARDOUR::Session* s)
{
	if (!s) {
		return;
	}
	CubaseQuantizeSetup dialog (s);
	dialog.run ();
}
