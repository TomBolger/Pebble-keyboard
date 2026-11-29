#!/bin/bash
# dev-install.sh QEMU_PORT: build the package and the example, and install it on an emulator
set -e
. /tmp/claude-0/-home-user-PebbleOS-NS/95084ed6-bcf8-51a0-91ee-85824d09af65/scratchpad/pill/env.sh
cd "$(dirname "$0")/.."
pebble build >/tmp/kb-lib-build.log 2>&1 || { tail -30 /tmp/kb-lib-build.log; exit 1; }
cd example
rm -rf build node_modules && npm install >/dev/null 2>&1
pebble build >/tmp/kb-ex-build.log 2>&1 || { tail -30 /tmp/kb-ex-build.log; exit 1; }
grep -iE "warning" /tmp/kb-lib-build.log /tmp/kb-ex-build.log || true
for i in 1 2 3; do timeout 90 pebble install --qemu localhost:$1 build/example.pbw >/dev/null 2>&1 && break; sleep 5; done
