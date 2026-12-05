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
    return re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-")

stubs = []   # (action name, label, is_menu)
errors = []

def check_action(a, where):
    if a is None:
        return
    if a not in STOCK and not a.startswith("cubase-"):
        errors.append("unknown action %r at %s" % (a, where))

def emit(node, path, out, depth):
    ind = "  " * depth
    kind = node[0]
    if kind == "sep":
        out.append(ind + "<separator/>")
    elif kind == "item":
        _, label, action = node
        where = path + "/" + label
        if action is None:
            name = "cubase-new-" + slug(where)
            stubs.append((name, label, False))
            action = name
        check_action(action, where)
        out.append(ind + "<menuitem action='%s'/>" % action)
    elif kind == "sub":
        _, label, children, action = node
        where = path + "/" + label
        if action is None:
            action = "cubase-menu-" + slug(where)
            stubs.append((action, label, True))
        check_action(action, where)
        out.append(ind + "<menu name='%s' action='%s'>" % (slug(label), action))
        for c in children:
            emit(c, where, out, depth + 1)
        out.append(ind + "</menu>")

def main():
    out = ["<ui>", "  <menubar name='Main' action='MainMenu'>"]
    for name, label, action, children in MENUS:
        if action is None:
            action = "cubase-menu-" + slug(label)
            stubs.append((action, label, True))
        check_action(action, label)
        out.append("    <menu name='%s' action='%s'>" % (name, action))
        for c in children:
            emit(c, label, out, 3)
        out.append("    </menu>")
    out += ["  </menubar>", "</ui>", ""]
    if errors:
        sys.stderr.write("\n".join(errors) + "\n")
        sys.exit(1)
    with open(os.path.join(REPO, "gtk2_ardour/cubase.menus.in"), "w", encoding="utf-8") as f:
        f.write("\n".join(out))
    # stubs: one entry per NEW item or menu action, registered before the menus are loaded (cubase_register_menu_stubs)
    seen = set()
    lines = ["/* Generated by tools/arbase-gen-cubase-menus.py (Arbase 7.1). Do not edit by hand. */"]
    for name, label, is_menu in stubs:
        if name in seen:
            continue
        seen.add(name)
        lines.append("{ \"%s\", \"%s\", %s }," % (name, label.replace("\"", "\\\""), "true" if is_menu else "false"))
    with open(os.path.join(REPO, "gtk2_ardour/cubase_menu_stubs.inc"), "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    new_count = sum(1 for s in stubs if not s[2] and s[0] in seen)
    print("stubs: %d (NEW items: %d)" % (len(seen), new_count))

main()
