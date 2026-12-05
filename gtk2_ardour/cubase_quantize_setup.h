/*
 * Arbase 5.7b: the Quantize Setup dialog (opened from the Quantize value's Setup item and the Arbase action).
 * Base (Bar, Beat, Use Quantize) and Value, both bound to cubase_quantize.h; the Bar base follows the meter.
 */
#ifndef __gtk2_ardour_cubase_quantize_setup_h__
#define __gtk2_ardour_cubase_quantize_setup_h__

namespace ARDOUR { class Session; }

/* Opens the dialog (modal) for the session; does nothing without a session. */
void cubase_quantize_setup_run (ARDOUR::Session* s);

#endif /* __gtk2_ardour_cubase_quantize_setup_h__ */
