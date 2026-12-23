#!/usr/bin/env bash
# Runs pluginval on Linux under a virtual display. If pluginval crashes, prints the backtrace from
# its core dump so the cause is visible in the CI log. Exit code is pluginval's own.
set -u
PLUG="$1"
sudo sysctl -q -w kernel.core_pattern="$PWD/core.%p" || true
ulimit -c unlimited
Xvfb :99 -screen 0 1920x1080x24 >/dev/null 2>&1 &
XPID=$!
export DISPLAY=:99
sleep 2
./pluginval --strictness-level 10 --validate-in-process --validate "$PLUG"
RC=$?
kill "$XPID" 2>/dev/null || true
for c in core.*; do
  [ -f "$c" ] || continue
  echo "=== pluginval crashed (exit $RC): backtrace from $c ==="
  gdb -q -batch -ex "thread apply all bt 25" ./pluginval "$c" 2>&1 | grep -v "^\[New LWP" | head -150
done
exit $RC
