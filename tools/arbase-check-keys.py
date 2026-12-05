#!/usr/bin/env python3
# Arbase 7.2: reports a key bound to two actions in the same binding group (<Bindings name=...><Press>).
# Usage: arbase-check-keys.py FILE.keys   (the built keys file, e.g. build/gtk2_ardour/cubase.keys)
# Exit 0 when the file has no clash inside a group, 1 otherwise. A key bound in two different groups is not a clash
# (Ardour uses the same key in the Editor and the Mixer, for example).
import re, sys, collections

text = open(sys.argv[1], encoding="utf-8").read()
clashes = 0
for block in re.finditer(r'<Bindings name="([^"]+)">(.*?)</Bindings>', text, re.S):
    group = block.group(1)
    press = re.search(r"<Press>(.*?)</Press>", block.group(2), re.S)
    if not press:
        continue
    seen = collections.defaultdict(list)
    for m in re.finditer(r'<Binding key="([^"]+)" action="([^"]+)"', press.group(1)):
        seen[m.group(1)].append(m.group(2))
    for key, actions in seen.items():
        if len(set(actions)) > 1:
            clashes += 1
            print("CLASH in %s: key %s -> %s" % (group, key, ", ".join(sorted(set(actions)))))
print("clashes: %d" % clashes)
sys.exit(1 if clashes else 0)
