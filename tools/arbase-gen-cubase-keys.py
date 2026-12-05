#!/usr/bin/env python3
# Arbase 7.2: writes gtk2_ardour/cubase.keys.in, the Classic key set, from ardour.keys.in.
# Only the lines in EDITS change; everything else is the stock Ardour binding. Every Cubase default here is
# "to verify" (spec/key-commands.md). The file is built by the same fmt-bindings rule as ardour.keys (wscript).
# Each edit must match exactly one template line, or the script fails.
import os, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(REPO, "gtk2_ardour/ardour.keys.in")
DST = os.path.join(REPO, "gtk2_ardour/cubase.keys.in")

# (text that must be in exactly one template line, replacement lines; [] removes the line)
EDITS = [
    # F2 shows and hides the Transport Panel (Classic), not the stock visual state (6.1)
    ("@vws|Editor/goto-visual-state-2|F2|", [
        "@wvis|Window/toggle-big-transport|F2|show or hide the Transport Panel (Classic, Arbase 6.1)"]),
    # F3 is the mixer (Cubase, general knowledge: to verify); the stock F3 is a visual state
    ("@vws|Editor/goto-visual-state-3|F3|", [
        "@wvis|Common/show-mixer|F3|show the mixer (Cubase F3, to verify)"]),
    # Num / is cycle (Cubase, to verify); stock Num / focuses the clock, so that line goes
    ("Transport/focus-on-clock", []),
]

# added after the Global transport line (same section), not at the end of the template
ANCHOR = "@trans|Transport/ToggleRoll|"
ADDED = [
    "@trans|Transport/Loop|KP_Divide|cycle (Cubase Num /, to verify)",   # Num / is cycle (stock: focus clock)
    "@trans|Transport/Record|KP_Multiply|record enable (Cubase Num *, to verify)",  # Num * is record (not bound in stock)
    # Arbase 7.2: the Cubase tools on keys 1-0 (to verify). Scrub and Colorize have no key.
    "@edit|Arbase/arbase-select-tool-object|1|Cubase tool Object (to verify)",
    "@edit|Arbase/arbase-select-tool-range|2|Cubase tool Range (to verify)",
    "@edit|Arbase/arbase-select-tool-split|3|Cubase tool Split (to verify)",
    "@edit|Arbase/arbase-select-tool-glue|4|Cubase tool Glue (to verify)",
    "@edit|Arbase/arbase-select-tool-erase|5|Cubase tool Erase (to verify)",
    "@edit|Arbase/arbase-select-tool-zoom|6|Cubase tool Zoom (to verify)",
    "@edit|Arbase/arbase-select-tool-mute|7|Cubase tool Mute (to verify)",
    "@edit|Arbase/arbase-select-tool-timewarp|8|Cubase tool Time Warp (to verify)",
    "@edit|Arbase/arbase-select-tool-draw|9|Cubase tool Draw (to verify)",
    "@edit|Arbase/arbase-line-tool|0|Cubase tool Line (to verify)",
]
# The stock digit bindings (edit mode, edit point, mouse mode, grid, punch, tempo) give way to the tools in Classic.
# Only the plain digit keys of the Global and Editor sections; Primary-digit and the mixer keys stay.
DIGITS = set("0123456789")

def main():
    lines = open(SRC, encoding="utf-8").read().split("\n")
    out = []
    used = [0] * len(EDITS)
    add_after = {}
    for i, (match, repl) in enumerate(EDITS):
        if repl is None:
            continue  # added below, after the removal of the KP_Divide line
    changed = 0
    anchors = 0
    removed_digits = 0
    for line in lines:
        parts = line.split("|")
        if len(parts) >= 4 and parts[0].startswith("@") and parts[2].strip() in DIGITS:
            removed_digits += 1
            continue
        hit = None
        for i, (match, repl) in enumerate(EDITS):
            if match in line:
                hit = i
                break
        if hit is not None:
            used[hit] += 1
            changed += 1
            out.extend(EDITS[hit][1])
            continue
        out.append(line)
        if line.startswith(ANCHOR):
            anchors += 1
            out.extend(ADDED)
            changed += len(ADDED)
    for i, (match, repl) in enumerate(EDITS):
        if used[i] != 1:
            sys.exit("edit %r matched %d lines, expected 1" % (match, used[i]))
    if anchors != 1:
        sys.exit("anchor %r matched %d lines, expected 1" % (ANCHOR, anchors))
    open(DST, "w", encoding="utf-8").write("\n".join(out))
    print("wrote %s (%d lines changed or added; %d stock digit lines removed)" % (DST, changed, removed_digits))

main()
