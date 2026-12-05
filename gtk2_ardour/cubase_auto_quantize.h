/*
 * Arbase 6.5: Auto Quantize (MIDI) for the Classic Transport Panel. See cubase_auto_quantize.cc.
 */
#ifndef __gtk2_ardour_cubase_auto_quantize_h__
#define __gtk2_ardour_cubase_auto_quantize_h__

#include <memory>
#include <set>

#include "ardour/region.h"
#include "ardour/session_handle.h"

class CubaseAutoQuantize : public ARDOUR::SessionHandlePtr
{
public:
	CubaseAutoQuantize ();
	~CubaseAutoQuantize ();

	void set_session (ARDOUR::Session*);

	bool enabled () const { return _enabled; }
	void set_enabled (bool);

private:
	bool _enabled;
	bool _recording;
	std::set<std::shared_ptr<ARDOUR::Region> > _before;

	void record_state_changed ();
	void capture_done ();
	std::set<std::shared_ptr<ARDOUR::Region> > midi_regions () const;
	void quantize_region (std::shared_ptr<ARDOUR::Region> r);
};

#endif /* __gtk2_ardour_cubase_auto_quantize_h__ */
