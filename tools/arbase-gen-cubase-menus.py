#!/usr/bin/env python3
# Arbase 7.1: generates gtk2_ardour/cubase.menus.in (the Classic menu file) and gtk2_ardour/cubase_menu_stubs.inc
# (the NEW items as disabled stub actions) from the MENUBAR.md table below.
#
# Source of the spec: ~/Dev/MasterLab/MENUBAR.md (link only, outside the repo). Mapping rules:
#   item(label, action)  -> an existing Ardour action (must be in the upstream menu list, checked here)
#   item(label, None)    -> NEW: a disabled stub action, tooltip "not yet implemented"
#   sub(label, children) -> a sub-menu; its own menu action is a stub (cubase-menu-*)
#   sep()                -> separator
# Labels are the Cubase names; the menu shows the Cubase name only for NEW items and top-level menus (the
# mapped items show the Ardour action label). See 7-menus-and-key-commands/1-menubar.md.
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(HERE)
STOCK = set(re.findall(r"action=['\"]([^'\"]+)['\"]", open(os.path.join(REPO, "gtk2_ardour/ardour.menus.in"), encoding="utf-8").read()))


# 7.1b: NEW items that have an existing Ardour action (approximate where noted in 1-menubar.md / 1b-menubar-coverage.md).
MAPS = {
    "Split Loop": "separate-from-loop",
    "Cut Time": "remove-time",
    "Insert Silence": "insert-time",
    "Dissolve Part": "uncombine-regions",
    "Events to Part": "combine-regions",
    "Fade In to Cursor": "set-fade-in-length",
    "Fade Out to Cursor": "set-fade-out-length",
    "Close Gaps": "close-region-gaps",
    "Delete Overlaps": "remove-overlap",
    "Import Medium...": "addExistingAudioFiles",
    "Track Archive...": "ImportStrips",
    "Video File...": "OpenVideo",
    "Plug-in Information": "toggle-plugin-manager",
    "Video Window": "toggle-vmon-frame",
    "Instrument": "AddTrackBus",
    "MIDI": "AddTrackBus",
    "Zoom In Vertically": "track-height-larger",
    "Zoom Out Vertically": "track-height-small",
    "Show All Used Automation": "toggle-all-existing-automation",
    "Locate Next Event": "tab-to-transient-forwards",
    "Locate Previous Event": "tab-to-transient-backwards",
    "Precount On": "cubase-precount",   # Arbase action, registered in cubase_menus.cc
    "Folder": "arbase-folder-from-selected",   # Arbase 7.2 action, cubase_edit_tools.cc
    "Quantize Setup...": "arbase-quantize-setup",   # opens the 5.7b placeholder
}

# Phase (or "won't do") for each NEW item, by label. Items not listed take the default of their top-level menu.
TAGS = {
    "New Library": "10", "Open Library": "10", "Back up Project": "12", "Revert": "12", "Save Library...": "10",
    "Tempo Track...": "6.5", "MusicXML...": "9.5", "OMF...": "12", "Audio from Video File...": "video",
    "MIDI File...": "9", "MIDI Loop...": "9", "Scores...": "9.5", "Replace Audio in Video File...": "video",
    "Cleanup...": "10", "Key Commands...": "7.2",
    "History...": "12", "Paste at Origin": "5.6", "Global Copy": "5.6", "Delete Time": "5.6", "Paste Time": "5.6",
    "Paste Time at Origin": "5.6", "Split": "5.6", "Equal Pitch - all Octaves": "9", "Equal Pitch - same Octave": "9",
    "Select Controllers in Note Range": "9", "Select Event": "5.6", "Left Selection Side to Cursor": "5.6",
    "Right Selection Side to Cursor": "5.6", "Fill Loop": "5.6", "Cursor": "5.6", "Origin": "5.6",
    "Convert to Real Copy": "10", "Unlock": "5.6", "Unmute": "5.6", "Project Logical Editor...": "9",
    "(x) Automation follow Events": "5.6", "Auto Select Events under Cursor": "5.6", "Enlarge Selected Track": "5.5",
    "Zoom to Event": "5.5", "Undo Zoom": "5.5", "Redo Zoom": "5.5",
    "Arranger": "5.5", "Folder": "5.10", "Group Channel": "8", "Marker": "5.5", "Ruler": "5.5", "Signature": "5.5",
    "Tempo": "6.5", "Transpose": "9", "Video": "video", "Browse Sounds...": "10", "Remove Empty Tracks": "5.4",
    "Toggle Selected Track": "5.10", "Fold Tracks": "5.10", "Unfold Tracks Flip Fold States": "5.10",
    "Hide All Automation": "5.10", "Pool": "10", "Tempo Track": "6.5", "Browser": "10", "Automation panel": "8",
    "Beat Calculator...": "6.5", "Set Timecode at Cursor": "6.3", "Notepad": "won't do: no spec for it",
    "Auto Fades Settings...": "5.6",
    "Envelope": "10", "Fade In": "10", "Fade Out": "10", "Plug-ins": "11", "Statistics": "10",
    "Snap Point to Cursor": "5.7", "Find Selected in Pool": "10", "Update Origin": "10", "Crossfade": "5.6",
    "Remove Fades": "5.6", "Open Fade Editor(s)": "5.6", "Adjust Fades to Range": "5.6", "Remove Volume Curve": "5.6",
    "Offline Process History...": "10", "Freeze Edits...": "10",
    "Open Score Editor": "9.5", "Open Drum Editor": "9", "Open List Editor": "9", "Open In-Place Editor": "9",
    "Iterative Quantize": "9", "Quantize Setup...": "5.7b", "Merge MIDI in Loop...": "9", "Freeze MIDI Modifiers": "9",
    "O-Note Conversion": "9", "Repeat Loop": "9", "Logical Editor...": "9", "Drum Map Setup...": "9",
    "Insert Velocities...": "9", "VST Expression Setup...": "9", "CC Automation Setup...": "9", "Reset": "9",
    "Control Room Mixer": "8", "Control Room Overview": "8", "MMC Master": "11", "Mixer 2": "8", "Mixer 3": "8",
    "Remaining Record Time Display": "6.3", "Time Display": "6.3", "VST Instruments": "11", "VST Performance": "11",
    "FL Studio ReWire": "11", "Melodyne ReWire": "11", "Waves ReWire": "11", "Show Panel": "11",
    "Minimize": "13", "Maximize": "13", "Close All": "13", "Minimize All": "13", "Restore All": "13", "Windows...": "13",
    "Lock Active Workspace": "won't do: no workspaces in the spec", "New Workspace": "won't do: no workspaces in the spec",
    "Organize": "won't do: no workspaces in the spec", "(project file window)": "10", "(library file)": "10",
    "Visit MasterLab github page": "13", "Registration": "13", "Credits and Copyrights": "13",
    "Locate Selection End": "6.5", "Post-roll from Selection Start": "6.5", "Post-roll from Selection End": "6.5",
    "Pre-roll to Selection Start": "6.5", "Pre-roll to Selection End": "6.5", "Play from Selection Start": "6.5",
    "Play from Selection End": "6.5", "Play until Selection Start": "6.5", "Play until Selection End": "6.5",
    "Play until Next Marker": "6.5", "Use Pre-roll": "6.5", "Use Post-roll": "6.5", "Start Record at Left Locator": "6.5",
    "Metronome Setup...": "6.5", "Project Synchronization Setup...": "6.5",
    "Retrospective Record": "won't do: Ardour has no capture buffer",
}

# default phase of a NEW item by its top-level menu (used when TAGS has no entry)
MENU_TAG = {"Session": "12", "Edit": "5.6", "Project": "5.5", "Audio": "10", "MIDI": "9", "Scores": "9.5",
            "Media": "10", "Transport": "6.5", "Devices": "11", "Window": "13", "Help": "13"}

def item(label, action=None): return ("item", label, action)
def sub(label, children, action=None): return ("sub", label, children, action)
def sep(): return ("sep",)
def new(label): return ("item", label, None)

FILE = [
    item("New Project", "New"), new("New Library"), item("Open...", "Open"), new("Open Library"),
    item("Close", "Close"), sep(),
    item("Save", "Save"), item("Save As", "SaveAs"), new("Back up Project"), item("Save as Template", "SaveTemplate"),
    new("Save Library..."), new("Revert"), sep(),
    sub("Import", [item("Audio File...", "addExistingAudioFiles"), new("Video File..."), new("Audio from Video File..."),
                   new("MIDI File..."), new("Track Archive..."), new("Tempo Track..."), new("MusicXML..."), new("OMF...")]),
    sub("Export", [new("MIDI File..."), new("MIDI Loop..."), item("Audio Mixdown...", "ExportAudio"),
                   item("Selected Tracks...", "ExportStrips"), new("Tempo Track..."), new("Scores..."),
                   new("MusicXML..."), new("OMF...")]),
    new("Replace Audio in Video File..."), new("Cleanup..."), sep(),
    item("Preferences...", "show-preferences"), new("Key Commands..."), sep(),
    sub("Recent Projects", [], action="Recent"), sep(),
    item("Quit", "Quit"),
]

EDIT = [
    item("Undo", "EditorEditing/undo"), item("Redo", "EditorEditing/redo"), new("History..."), sep(),
    item("Cut", "EditorEditing/editor-cut"), item("Copy", "EditorEditing/editor-copy"), item("Paste", "EditorEditing/editor-paste"),
    new("Paste at Origin"), item("Delete", "EditorEditing/editor-delete"), new("Split at Cursor"), new("Split Loop"),
    sub("Range", [new("Global Copy"), new("Cut Time"), new("Delete Time"), new("Paste Time"), new("Paste Time at Origin"),
                  new("Split"), item("Crop", "editor-crop"), new("Insert Silence")]),
    sep(),
    sub("Select", [item("All", "select-all-objects"), item("None", "deselect-all"), item("Invert", "invert-selection"),
                   item("In Loop", "select-all-in-loop-range"), item("From Start to Cursor", "select-all-before-edit-cursor"),
                   item("From Cursor to End", "select-all-after-edit-cursor"), new("Equal Pitch - all Octaves"),
                   new("Equal Pitch - same Octave"), new("Select Controllers in Note Range"), new("All on Selected Tracks"),
                   new("Select Event"), new("Left Selection Side to Cursor"), new("Right Selection Side to Cursor")]),
    sep(),
    item("Duplicate", "duplicate-region"), item("Repeat...", "multi-duplicate-region"), new("Fill Loop"),
    sub("Move to", [new("Cursor"), new("Origin"), item("Front", "raise-region-to-top"), item("Back", "lower-region-to-bottom")]),
    new("Convert to Real Copy"), item("Group", "group-selected-regions"), item("Ungroup", "ungroup-selected-regions"),
    item("Lock...", "toggle-region-lock"), new("Unlock"), item("Mute", "toggle-region-mute"), new("Unmute"),
    new("Project Logical Editor..."),
    sub("Process Project Logical Editor", [
        sub("Examples", [new(x) for x in ["Colorize small MIDI parts", "Delete Volume Automation", "English to Finnish conversion",
                                           "Move selected events by 1000 bars", "Randomize Start Position for MIDI Parts by 10 Ticks",
                                           "Select MIDI Parts named Drum", "Toggle Folder open state if name contains MIDI"]]),
        sub("Naming", [new("Add a Date to selected MIDI + Audio Tracks"), new("Rename and Renumber Audiotracks")]),
        sub("Parts + Events", [new(x) for x in ["Delete Events beyond Song cursor", "Delete Timesignatures",
                                                 "Delete all Automation beyond cursor", "Delete empty parts", "Delete muted MIDI parts",
                                                 "Delete muted elements", "Delete small Part and Events", "Quantize 16th if selected",
                                                 "Quantize 8th if selected", "Quantize Start by 480 ticks if unquantized",
                                                 "Select if exactly matching cycle", "Select if not on the beat",
                                                 "Set length to one bar if less than one bar", "Shift events by 2 frames",
                                                 "Shift selected events by 2 frames", "Trim selected Automation by 10%"]]),
        sub("Tracks", [new(x) for x in ["Delete MIDI Tracks", "Delete all Automation Tracks", "Delete empty tracks",
                                         "Delete muted tracks", "Toggle Folder open state", "Toggle Inserts Bypass for MIDI",
                                         "Toggle Mute MIDI Tracks", "Toggle Mute, if name contains voc",
                                         "Toggle lanes activities", "Unmute all muted MIDI tracks"]]),
        new("Init"),
    ]),
    sep(),
    new("(x) Automation follow Events"), new("Auto Select Events under Cursor"), new("Enlarge Selected Track"), sep(),
    sub("Zoom", [item("Zoom In", "temporal-zoom-in"), item("Zoom Out", "temporal-zoom-out"), item("Zoom Full", "zoom-to-session"),
                 item("Zoom to Selection", "zoom-to-selection"), item("Zoom to Selection (Horiz.)", "zoom-to-selection-horiz"),
                 new("Zoom to Event"), sep(), new("Zoom In Vertically"), new("Zoom Out Vertically"),
                 item("Zoom In Tracks", "expand-tracks"), item("Zoom Out Tracks", "shrink-tracks"),
                 item("Zoom Selected Tracks", "fit_selected_tracks"), sep(), new("Undo Zoom"), new("Redo Zoom")]),
]

PROJECT = [
    sub("Add Track", [item("Audio", "AddTrackBus"), new("Instrument"), new("MIDI"), sep(),
                      new("Arranger"), item("FX Channel", "newaux"), new("Folder"), new("Group Channel"), new("Marker"),
                      new("Ruler"), new("Signature"), new("Tempo"), new("Transpose"), new("Video"), sep(),
                      new("Browse Sounds...")]),
    sep(),
    item("Duplicate Tracks", "duplicate-routes"), item("Remove Selected Tracks", "remove-track"), new("Remove Empty Tracks"), sep(),
    sub("Track Folding", [new("Toggle Selected Track"), new("Fold Tracks"), new("Unfold Tracks Flip Fold States"), sep(),
                          new("Show All Used Automation"), new("Hide All Automation")]),
    sep(),
    new("Pool"), item("Markers", "toggle-locations"), new("Tempo Track"), new("Browser"), new("Automation panel"),
    new("Beat Calculator..."), new("Set Timecode at Cursor"), new("Notepad"), sep(),
    item("Project Setup...", "toggle-session-options-editor"), new("Auto Fades Settings..."),
]

AUDIO = [
    sub("Process", [new("Envelope"), new("Fade In"), new("Fade Out"), item("Gain", "boost-region-gain"),
                    new("Merge Clipboard"), new("Noise Gate"), item("Normalize", "normalize-region"),
                    new("Phase Reverse"), item("Pitch Shift", "pitch-shift-region"), new("Remove DC Offset"),
                    new("Resample"), item("Reverse", "reverse-region"), new("Silence"), new("Stereo Flip"), new("Time Stretch")]),
    new("Plug-ins"), item("Spectrum Analyzer", "spectral-analyze-region"), new("Statistics"),
    sub("Hitpoints", [new("Calculate Hitpoints"), new("Create Audio Slices from Hitpoints"),
                      new("Create Groove Quantize from Hitpoints"), new("Create Markers from Hitpoints"),
                      new("Divide Audio Events at Hitpoints"), new("Remove Hitpoints")]),
    sub("Realtime Processing", [new("Create Warp Tabs from Hitpoints"), new("Quantize Audio"), new("Flatten"), new("Unstretch Audio")]),
    sub("Advanced", [new("Detect Silence"), new("Event or Range as Region"), new("Events from Regions"),
                     new("Set Tempo From Event"), new("Close Gaps"), new("Stretch to Project Tempo"), new("Delete Overlaps")]),
    new("Events to Part"), new("Dissolve Part"), new("Snap Point to Cursor"),
    item("Bounce Selection", "bounce-regions-processed"), new("Find Selected in Pool"), new("Update Origin"), sep(),
    new("Crossfade"), new("Remove Fades"), new("Open Fade Editor(s)"), new("Adjust Fades to Range"),
    new("Fade In to Cursor"), new("Fade Out to Cursor"), new("Remove Volume Curve"), sep(),
    new("Offline Process History..."), new("Freeze Edits..."),
]

MIDI = [
    item("Open Key Editor", "toggle-key-editor"), new("Open Score Editor"), new("Open Drum Editor"), new("Open List Editor"),
    new("Open In-Place Editor"), sep(),
    item("Over Quantize", "quantize-region"), new("Iterative Quantize"), new("Quantize Setup..."),
    sub("Advanced Quantize", [new("Quantize Lengths"), new("Quantize Ends"), new("Undo Quantize"), new("Freeze Quantize"),
                              new("Part to Groove")]),
    sep(),
    item("Transpose...", "transpose-region"), new("Merge MIDI in Loop..."), new("Freeze MIDI Modifiers"), new("Dissolve Part"),
    item("Bounce Selection", "bounce-regions-processed"), new("O-Note Conversion"), new("Repeat Loop"),
    sub("Functions", [new(x) for x in ["Legato", "Fixed Lengths", "Delete Doubles", "Delete Controllers",
                                       "Delete Continuous Controllers", "Delete Notes...", "Restrict Polyphony",
                                       "Pedals to Note Length", "Delete Overlaps (mono)", "Delete Overlaps (poly)",
                                       "Velocity...", "Fixed Velocity", "Thin Out Data", "Extract MIDI Automation",
                                       "Reverse", "Merge Tempo from Tapping"]]),
    sep(),
    new("Logical Editor..."),
    sub("Logical Presets", [
        sub("Added for Version 3", [new(x) for x in ["Add Note [+12], if Mod/Wheel is above 64", "Delete SMF Events",
                                                      "Delete all Controllers in Cycle Range", "Delete each 5th note",
                                                      "Kill Notes on C-Major", "Scale down Velocity in Sustain Range",
                                                      "Select all Events beyond Cursor", "Select all Events in Cycle Range",
                                                      "Shift Key C1 Transpose by 24", "Shift Notes by 12 Ticks beyond Cursor",
                                                      "Transform Notes after D#3 or C#3", "Transpose Events in Sustain Range"]]),
        sub("experimental", [new(x) for x in ["add volume 0 to end of note", "delete black keys",
                                               "downbeat accent (4, -4)", "extract volume and pan", "filter off beats",
                                               "insert mid volume for velocity"]]),
        sub("standard set 1", [new(x) for x in ["delete muted", "delete short notes", "double tempo", "fixed velocity 100",
                                                 "half tempo", "push back -4", "push forward +4", "random notes (c3 to c5)",
                                                 "random velocity (60 to 100)"]]),
        sub("standard set 2", [new(x) for x in ["del patch changes", "del velocity below 30", "del velocity below 35",
                                                 "del velocity below 40", "del velocity below 45", "del aftertouch",
                                                 "extract note (c3 60)", "high notes to channel 1", "low notes to channel 2",
                                                 "set notes to fixed pitch (c3)", "transpose +12", "transpose -12"]]),
    ]),
    new("Drum Map Setup..."), new("Insert Velocities..."), new("VST Expression Setup..."), new("CC Automation Setup..."),
    sep(), new("Reset"),
]

SCORES = [
    new("Open Selection"), new("Open Layout"), sep(), new("Page Mode"), sep(), new("Settings..."), sep(),
    new("Group/Ungroup Notes"), new("Convert to Grace Note"), new("Build N-Tuplet..."), new("Insert Slur"),
    new("Hide/Show"), new("Flip"), sep(),
    sub("Align Elements", [new(x) for x in ["Left", "Right", "Top", "Bottom", "Center Vertically", "Center Horizontally", "Dynamics"]]),
    sep(), new("Make Chord Symbols"), new("Make Guitar Symbols"), sep(),
    sub("Functions", [new("Merge All Staves"), new("Extract Voices"), new("Explode"), sep(), new("Scores Notes to MIDI"),
                      new("Lyrics From Clipboard"), new("Text From Clipboard"), sep(), new("Find and Replace..."),
                      new("Force Update")]),
    sep(), new("Auto Layout..."), new("Reset Layout..."),
    sub("Advanced Layout", [new("Number of Bars"), sep(), new("Display Markers"), new("Marker Track to Form")]),
]

MEDIA = [
    new("Open Pool Window"), sep(), new("Open MediaBay"), new("Open Loop Browser"), new("Open Sound Browser"), sep(),
    new("Import Medium..."), new("Import Audio CD..."), new("Import Pool..."), new("Export Pool..."), sep(),
    new("Find Missing Files..."), new("Remove Missing Files"), new("Reconstruct"), new("Convert Files..."),
    new("Conform Files..."), new("Extract Audio from Video File"), new("Generate Thumbnail Cache"), sep(),
    new("Create Folder"), item("Empty Trash", "FlushWastebasket"), item("Remove Unused Media", "CleanupUnusedSources"),
    item("Prepare Archive...", "Archive"), new("Set Pool Record Folder"), sep(),
    new("Minimize File"), new("New Version"),
    sub("Insert into Project", [new("At Cursor"), new("At Left Locator"), new("At Origin")]),
    new("Select in Project"), new("Search Media..."),
]

TRANSPORT = [
    item("Transport Panel", "toggle-big-transport"), sep(),
    item("Locators to Selection", "set-loop-from-edit-range"), item("Locate Selection", "playhead-to-edit"),
    new("Locate Selection End"), item("Locate Next Marker", "jump-forward-to-mark"),
    item("Locate Previous Marker", "jump-backward-to-mark"), new("Locate Next Event"), new("Locate Previous Event"), sep(),
    new("Post-roll from Selection Start"), new("Post-roll from Selection End"), new("Pre-roll to Selection Start"),
    new("Pre-roll to Selection End"), new("Play from Selection Start"), new("Play from Selection End"),
    new("Play until Selection Start"), new("Play until Selection End"), new("Play until Next Marker"),
    item("Play Selection Range", "PlaySelection"), item("Loop Selection", "Loop"), sep(),
    new("Use Pre-roll"), new("Use Post-roll"), new("Start Record at Left Locator"), sep(),
    new("Metronome Setup..."), item("Metronome On", "ToggleClick"), new("Precount On"), sep(),
    new("Project Synchronization Setup..."), item("Use External Sync", "ToggleExternalSync"), sep(),
    new("Retrospective Record"),
]

DEVICES = [
    new("Control Room Mixer"), new("Control Room Overview"), item("MIDI Device Manager", "toggle-midi-connection-manager"),
    new("MMC Master"), item("Mixer", "show-mixer"), new("Mixer 2"), new("Mixer 3"), new("Plug-in Information"),
    new("Remaining Record Time Display"), new("Time Display"), item("VST Connections", "toggle-audio-connection-manager"),
    new("VST Instruments"), new("VST Performance"), new("Video Window"), item("Virtual Keyboard", "toggle-virtual-keyboard"),
    sep(), new("FL Studio ReWire"), new("Melodyne ReWire"), new("Waves ReWire"), sep(),
    new("Show Panel"), sep(), item("Device Setup...", "toggle-audio-midi-setup"),
]

WINDOW = [
    new("Minimize"), new("Maximize"), sep(), new("Close All"), new("Minimize All"), new("Restore All"), sep(),
    sub("Workspaces", [new("Lock Active Workspace"), new("New Workspace"), new("Organize"), sep()]),
    new("Windows..."), sep(), item("Transport", "toggle-big-transport"), new("(project file window)"), new("(library file)"),
]

HELP = [
    sub("MasterLab on the Web", [item("Visit MasterLab website", "website"), new("Visit MasterLab github page")]),
    sep(), new("Registration"), sep(), new("Credits and Copyrights"), item("About MasterLab", "toggle-about"),
]

# name (XML path element), Cubase label, stock top-level action or None (= a stub menu action), children
MENUS = [
    ("Session", "File", None, FILE),
    ("Edit", "Edit", "Edit", EDIT),
    ("Project", "Project", None, PROJECT),
    ("Audio", "Audio", None, AUDIO),
    ("MIDI", "MIDI", None, MIDI),
    ("Scores", "Scores", None, SCORES),
    ("Media", "Media", None, MEDIA),
    ("Transport", "Transport", "Transport", TRANSPORT),
    ("Devices", "Devices", None, DEVICES),
    ("Window", "Window", None, WINDOW),
    ("Help", "Help", None, HELP),
]

def slug(s):
    # signs and dots stay distinct ("transpose +12" and "transpose -12" must not share a stub)
    s = s.replace("+", " plus ").replace("-", " minus ").replace(".", " dot ")
    return re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-")

stubs = []   # (action name, label, is_menu, tag)
used = set() # every action the menu file references (checked at start-up)
errors = []

def check_action(a, where):
    if a is None:
        return
    if a not in STOCK and not a.startswith(("cubase-", "arbase-")):
        errors.append("unknown action %r at %s" % (a, where))

def tag_of(label, inherited):
    return TAGS.get(label, inherited)

def emit(node, path, out, depth, inherited):
    ind = "  " * depth
    kind = node[0]
    if kind == "sep":
        out.append(ind + "<separator/>")
    elif kind == "item":
        _, label, action = node
        where = path + "/" + label
        if action is None and label in MAPS:
            action = MAPS[label]
        if action is None:
            name = "cubase-new-" + slug(where)
            stubs.append((name, label, False, tag_of(label, inherited)))
            action = name
        check_action(action, where)
        used.add(action)
        out.append(ind + "<menuitem action='%s'/>" % action)
    elif kind == "sub":
        _, label, children, action = node
        where = path + "/" + label
        if action is None:
            action = "cubase-menu-" + slug(where)
            stubs.append((action, label, True, inherited))
        check_action(action, where)
        used.add(action)
        out.append(ind + "<menu name='%s' action='%s'>" % (slug(label), action))
        for c in children:
            emit(c, where, out, depth + 1, inherited)
        out.append(ind + "</menu>")

def main():
    out = ["<ui>", "  <menubar name='Main' action='MainMenu'>"]
    for name, label, action, children in MENUS:
        if action is None:
            action = "cubase-menu-" + slug(label)
            stubs.append((action, label, True, ""))
        check_action(action, label)
        used.add(action)
        out.append("    <menu name='%s' action='%s'>" % (name, action))
        for c in children:
            emit(c, label, out, 3, MENU_TAG[name])
        out.append("    </menu>")
    out += ["  </menubar>"]
    # Arbase 7.3b: every <popup> block of ardour.menus.in, verbatim (one source, stays in sync with upstream)
    popups = re.findall(r"<popup\b.*?</popup>", open(os.path.join(REPO, "gtk2_ardour/ardour.menus.in"), encoding="utf-8").read(), re.S)
    def strip_pp(text):
        """ardour.menus.in is preprocessed by the build; the copied popups are not. MIXBUS is undefined (non-Mixbus build)."""
        keep = []
        stack = []  # True while the enclosing branch is kept
        for line in text.split("\n"):
            t = line.strip()
            m = re.match(r"#(ifndef|ifdef)\s+(\w+)", t)
            if m:
                defined = m.group(2) != "MIXBUS"
                stack.append((m.group(1) == "ifdef") == defined)
                continue
            if t.startswith("#endif"):
                stack.pop()
                continue
            if all(stack):
                keep.append(line)
        return "\n".join(keep)
    out += ["  " + strip_pp(p).strip() for p in popups]
    out += ["</ui>", ""]
    popup_names = []
    for p in popups:
        m = re.search(r"<popup[^>]*\bname=['\"]([^'\"]+)['\"]", p) or re.search(r"<popup[^>]*\baction=['\"]([^'\"]+)['\"]", p)
        popup_names.append(m.group(1))
    with open(os.path.join(REPO, "gtk2_ardour/cubase_popup_names.inc"), "w", encoding="utf-8") as f:
        f.write("\n".join(["/* Generated by tools/arbase-gen-cubase-menus.py (Arbase 7.3b). Do not edit by hand. */"] + ["\"%s\"," % n for n in popup_names]) + "\n")
    if errors:
        sys.stderr.write("\n".join(errors) + "\n")
        sys.exit(1)
    with open(os.path.join(REPO, "gtk2_ardour/cubase.menus.in"), "w", encoding="utf-8") as f:
        f.write("\n".join(out))
    # stubs: one entry per NEW item or menu action, registered before the menus are loaded (cubase_register_menu_stubs)
    seen = set()
    lines = ["/* Generated by tools/arbase-gen-cubase-menus.py (Arbase 7.1b). Do not edit by hand. */"]
    for name, label, is_menu, tag in stubs:
        if name in seen:
            continue
        seen.add(name)
        tip = ("not yet implemented: " + tag) if tag and not tag.startswith("won't") else (tag or "not yet implemented")
        if is_menu:
            tip = ""
        esc = lambda s: s.replace("\\", "\\\\").replace("\"", "\\\"")
        lines.append("{ \"%s\", \"%s\", \"%s\", %s }," % (name, esc(label), esc(tip), "true" if is_menu else "false"))
    with open(os.path.join(REPO, "gtk2_ardour/cubase_menu_stubs.inc"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    # every action name the menu file uses, resolved at start-up (cubase_register_menu_stubs)
    mapped = sorted(a for a in used if a.startswith("cubase-") is False or a == "cubase-precount")
    mlines = ["/* Generated by tools/arbase-gen-cubase-menus.py (Arbase 7.1b). Do not edit by hand. */"]
    mlines += ["\"%s\"," % a for a in sorted(used)]
    with open(os.path.join(REPO, "gtk2_ardour/cubase_menu_actions.inc"), "w", encoding="utf-8") as f:
        f.write("\n".join(mlines) + "\n")
    new_items = [s for s in stubs if not s[2]]
    names_new = set(s[0] for s in new_items)
    dup = [n for n in set(a for a in used) if sum(1 for x in re.findall(r"<menuitem action='([^']+)'", "\n".join(out)) if x == n) > 1 and n.startswith("cubase-new-")]
    if dup:
        errors.append("duplicate NEW names: %s" % dup)
    total = len(re.findall(r"<menuitem ", "\n".join(out)))
    nnew = len(re.findall(r"<menuitem action='cubase-new-", "\n".join(out)))
    print("menu items: %d; mapped to existing actions: %d; NEW (stubs): %d; popups copied: %d" % (total, total - nnew, nnew, len(popups)))

main()
