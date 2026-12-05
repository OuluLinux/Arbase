#!/bin/bash
# Waits until a session save has finished: the .ardour file exists, its size is the same on two polls one
# second apart, and no .pending file is left next to it. (Ardour keeps a .bak of the previous version on every
# save: that file is permanent and is not waited for.) Usage: arbase-wait-save.sh FILE [max_seconds]
# Exit 0 when settled, 1 on timeout.
f=$1; max=${2:-40}
dir=$(dirname "$f"); base=$(basename "$f")
last=-1; i=0
while [ "$i" -lt "$max" ]; do
	size=$(stat -c %s "$f" 2>/dev/null || echo -1)
	pend=$(ls "$dir" 2>/dev/null | grep -c "\.pending$")
	if [ "$size" -gt 0 ] && [ "$size" = "$last" ] && [ "$pend" = 0 ]; then
		exit 0
	fi
	last=$size
	sleep 1
	i=$((i + 1))
done
exit 1
