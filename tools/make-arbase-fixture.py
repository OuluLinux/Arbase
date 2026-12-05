#!/usr/bin/env python3
"""Make the Arbase test session fixture (task 1.6).

Writes a session with one MIDI track ("MIDI 1", one MIDI region) and one audio track
("Audio 1", one audio region). Both regions come from the upstream 1region profiling session,
so the session format stays upstream's. The audio region uses a generated 4 s, 440 Hz WAV.

Usage: tools/make-arbase-fixture.py OUTDIR
Writes OUTDIR/fixture.ardour and OUTDIR/interchange/fixture/audiofiles/tone-440.wav.
Never writes under the source tree; the harness copies the result into its own work dir.
"""
import os
import re
import shutil
import struct
import sys
import wave

HERE = os.path.dirname(os.path.abspath(__file__))
SRC_DIR = os.path.join(HERE, "..", "libs", "ardour", "test", "profiling", "sessions", "1region")
SESSION_NAME = "fixture"
ID_OFFSET = 400          # ids of the cloned audio route: old id + 400
AUDIO_SOURCE_ID = 700
AUDIO_REGION_ID = 701
AUDIO_PLAYLIST_ID = 716
RATE = 48000
SECONDS = 4
SUPERCLOCK_PER_SEC = 282240000  # Ardour 9 superclock
SESSION_VERSION = 7004           # CURRENT_SESSION_FILE_VERSION of this build


TEMPO_MAP = """  <TempoMap superclocks-per-second="282240000">
    <Tempos>
      <Tempo npm="120" enpm="120" note-type="4" type="Constant" locked-to-meter="0" continuing="0" active="1" sclock="0" quarters="0:0" bbt="1|1|0" omega="0"/>
    </Tempos>
    <Meters>
      <Meter note-value="4" divisions-per-bar="4" sclock="0" quarters="0:0" bbt="1|1|0"/>
    </Meters>
    <MusicTimes/>
  </TempoMap>
"""

def write_tone(path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        frames = bytearray()
        for n in range(RATE * SECONDS):
            v = int(0.3 * 32767 * __import__("math").sin(2 * 3.141592653589793 * 440 * n / RATE))
            frames += struct.pack("<h", v)
        w.writeframes(bytes(frames))


def add_presentation_info(text):
    """Add a PresentationInfo node after each Route tag, as the current format has it.
    The audio route is added after this, so it gets its node in clone_midi_route()."""
    info = {
        "21": ('MasterOut,OrderSet', 0),
        "88": ('MidiTrack,OrderSet', 1),
    }

    def add(m):
        rid = m.group(1)
        flags, order = info[rid]
        return m.group(0) + ('      <PresentationInfo order="%d" flags="%s" color="%d"/>\n'
                             % (order, flags, 2855877119 if rid == "21" else 4288585374))

    return re.sub(r'    <Route id="(\d+)"[^\n]*>\n', add, text, count=2)


def clone_midi_route(text):
    """Return the audio route block: a copy of the MIDI route, with ids shifted and renamed."""
    m = re.search(r'    <Route id="88".*?</Route>\n', text, re.S)
    block = m.group(0)
    block = re.sub(r'id="(\d+)"', lambda k: 'id="%d"' % (int(k.group(1)) + ID_OFFSET), block)
    block = block.replace('name="MIDI 1"', 'name="Audio 1"')
    block = block.replace('default-type="midi"', 'default-type="audio"')
    block = block.replace('output="MIDI 1"', 'output="Audio 1"')
    block = block.replace('playlist="MIDI 1.1"', 'playlist="Audio 1.1"')
    block = block.replace(' midi-playlist="116"', '', 1)  # the clone copies the MIDI route's attribute
    block = block.replace('<Route id="488" ', '<Route id="488" audio-playlist="%d" ' % AUDIO_PLAYLIST_ID, 1)
    block = block.replace('own-input="yes" own-output="no"', 'own-input="yes" own-output="yes"')
    block = re.sub(r'(    <Route [^\n]*>\n)', lambda m: m.group(1) + '      <PresentationInfo order="2" flags="AudioTrack,OrderSet" color="4283782485"/>\n', block, count=1)
    return block


def audio_region(position_superclock, region_id=AUDIO_REGION_ID, name="tone-440"):
    length = SECONDS * SUPERCLOCK_PER_SEC
    # Ardour 9 reads a bare number as samples; "a" is superclock (the format it writes itself).
    # A timecnt needs its position after the "@" (timecnt_t::string_to); a bare length throws.
    return ('      <Region locked="0" name="%s" position="a%d" length="a%d@a%d" stretch="1" muted="0" '
            'opaque="1" automatic="0" whole-file="0" import="0" external="0" sync-marked="0" '
            'left-of-split="0" right-of-split="0" hidden="0" position-locked="0" valid-transients="0" '
            'start="a0" sync-position="0" ancestral-start="0" ancestral-length="0" shift="1" '
            'positional-lock-style="AudioTime" layering-index="0" first-edit="nothing" '
            'id="%d" type="audio" source-0="%d" master-source-0="%d"/>\n'
            % (name, position_superclock, length, position_superclock, region_id, AUDIO_SOURCE_ID, AUDIO_SOURCE_ID))


def midi_region_beats():
    """The MIDI region is MusicTime-locked: its position and length are beat ticks (1920 per beat at
    120 BPM, the tempo of the upstream session), converted from the sample values the upstream file uses."""
    beats_per_sample = 2.0 / 48000.0           # 120 BPM = 2 beats per second
    pos = round(529680 * beats_per_sample * 1920)
    length = round(559470 * beats_per_sample * 1920)
    return pos, length


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    out = os.path.abspath(sys.argv[1])
    if os.path.exists(out):
        shutil.rmtree(out)
    os.makedirs(out)
    shutil.copytree(os.path.join(SRC_DIR, "interchange"), os.path.join(out, "interchange"))
    os.rename(os.path.join(out, "interchange", "1region"), os.path.join(out, "interchange", SESSION_NAME))
    write_tone(os.path.join(out, "interchange", SESSION_NAME, "audiofiles", "tone-440.wav"))

    with open(os.path.join(SRC_DIR, "1region.ardour"), encoding="utf-8") as f:
        text = f.read()
    text = text.replace('name="1region"', 'name="%s"' % SESSION_NAME, 1)
    text = text.replace('id-counter="140"', 'id-counter="800"', 1)
    # the upstream profile is session version 3001; this build writes 7004 (libardour-config.h).
    # An older version makes Ardour stop at its "session from an older version" dialog.
    text = text.replace('<Session version="3001"', '<Session version="7004"', 1)

    # The upstream profile has an old-format tempo map. Ardour 9 crashes on a MIDI source
    # read against it (SMFSource -> TempoMap::metric_at), so use the current format.
    text = re.sub(r'  <TempoMap>.*?</TempoMap>', TEMPO_MAP.rstrip('\n'), text, count=1, flags=re.S)

    # The upstream routes have no PresentationInfo node. Its absence crashes the MIDI track view
    # (MidiViewBackground::connect_property_changes), so add one per route.
    text = add_presentation_info(text)
    # Since version 6000 a track takes its playlist from a route attribute, not from the old
    # Diskstream node (Track::set_state). Without it the MIDI route is not a MidiTrack.
    text = text.replace('<Route id="88" ', '<Route id="88" midi-playlist="116" ', 1)

    # 1. audio route after the MIDI route
    midi_route_end = re.search(r'    <Route id="88".*?</Route>\n', text, re.S)
    text = text[:midi_route_end.end()] + clone_midi_route(text) + text[midi_route_end.end():]

    # 2. audio source, next to the MIDI source
    text = text.replace('  </Sources>',
                        '    <Source name="tone-440.wav" type="audio" flags="Writable,CanRename" id="%d" channel="0" origin=""/>\n'
                        '  </Sources>' % AUDIO_SOURCE_ID, 1)

    # 2b. the MIDI region is MusicTime: beat ticks instead of the upstream sample values
    mpos, mlen = midi_region_beats()
    text = text.replace('name="MIDI 1-1" position="529680" length="559470"',
                        'name="MIDI 1-1" position="b%d" length="b%d@b%d"' % (mpos, mlen, mpos), 1)
    assert 'position="b%d"' % mpos in text

    # 2c. the session range starts at 0 (the upstream range starts at 11 s), so both regions are inside it
    text = text.replace('name="session" start="529680"', 'name="session" start="0"', 1)

    # 3. audio playlist with one audio region, at the session start (11 s), inside the session range
    playlist = ('    <Playlist id="%d" name="Audio 1.1" type="audio" orig-track-id="%d" frozen="no" combine-ops="0">\n'
                '%s    </Playlist>\n' % (AUDIO_PLAYLIST_ID, 88 + ID_OFFSET, audio_region(SUPERCLOCK_PER_SEC)))  # 1 s
    text = text.replace('  </Playlists>', playlist + '  </Playlists>', 1)

    # 4. the gain lane of the audio route is shown (Arbase 5.6 Line-tool check). The lane's GUI state id
    #    is "automation <gain control id>" (AutomationTimeAxisView::state_id, the control branch). The
    #    gain control of the audio route has id 509 when the session loads (traced: the three gain lanes
    #    were 42, 109 and 509). The lane is then at a known height, so a check can drag across it.
    assert text.count('      <GUIObjectState>\n') == 1
    text = text.replace('      <GUIObjectState>\n',
                        '      <GUIObjectState>\n'
                        '        <Object id="automation 509" height="60" visible="1"/>\n', 1)

    with open(os.path.join(out, "%s.ardour" % SESSION_NAME), "w", encoding="utf-8") as f:
        f.write(text)
    print(os.path.join(out, "%s.ardour" % SESSION_NAME))


if __name__ == "__main__":
    main()
