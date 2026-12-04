#!/bin/bash
# arbase-mcp.sh PORT METHOD_OR_TOOL [JSON-ARGS]
#   Calls the upstream MCP HTTP surface (libs/surfaces/mcp_http) with JSON-RPC over curl.
#   METHOD_OR_TOOL is a tool name such as track/get_regions (sent as tools/call), or "initialize".
#   Prints the JSON-RPC result line. Task 1.7: this is the "state out" channel of the harness.
PORT="$1"; NAME="$2"; ARGS="${3:-{\}}"
URL="http://127.0.0.1:$PORT/mcp"
HDR=(-H 'Content-Type: application/json' -H 'Accept: application/json, text/event-stream')

post() { curl -s --max-time 20 "${HDR[@]}" "$@" "$URL"; }

INIT='{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-03-26","capabilities":{},"clientInfo":{"name":"arbase-harness","version":"1"}}}'
post -D /tmp/.arbase-mcp-hdr.$$ -d "$INIT" >/dev/null
SESSION=$(sed -n 's/^[Mm]cp-[Ss]ession-[Ii]d: *//p' /tmp/.arbase-mcp-hdr.$$ | tr -d '\r')
rm -f /tmp/.arbase-mcp-hdr.$$
SH=()
[ -n "$SESSION" ] && SH=(-H "Mcp-Session-Id: $SESSION")
post "${SH[@]}" -d '{"jsonrpc":"2.0","method":"notifications/initialized"}' >/dev/null

if [ "$NAME" = "initialize" ]; then
	post "${SH[@]}" -d "$INIT"
else
	BODY=$(printf '{"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"%s","arguments":%s}}' "$NAME" "$ARGS")
	# The GUI can be slow right after an action: retry an empty answer a few times.
	OUT=""
	for try in 1 2 3; do
		OUT=$(post "${SH[@]}" -d "$BODY")
		[ -n "$OUT" ] && break
		sleep 2
	done
	printf '%s' "$OUT"
fi
echo
