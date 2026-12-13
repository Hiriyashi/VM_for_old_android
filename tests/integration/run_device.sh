#!/usr/bin/env bash
set -euo pipefail

HOST_BIN="${1:-./build/vm_exec}"
REMOTE_DIR="/data/local/tmp/customvm"

if ! command -v adb >/dev/null 2>&1; then
    echo "deferred: no adb device (adb not found)"
    exit 0
fi

DEVICE_COUNT=$(adb devices | awk 'NR>1 && $2=="device" {print $1}' | wc -l)
if [ "$DEVICE_COUNT" -eq 0 ]; then
    echo "deferred: no adb device"
    exit 0
fi

for prog in examples/loop.vm examples/functions.vm tests/programs/*.vm; do
    host_out=$("$HOST_BIN" "$prog")
    dev_out=$(adb shell "$REMOTE_DIR/vm_exec $REMOTE_DIR/$prog" | tr -d '\r')
    if [ "$host_out" != "$dev_out" ]; then
        echo "MISMATCH on $prog"
        echo "Host:   $host_out"
        echo "Device: $dev_out"
        exit 1
    fi
    echo "OK: $prog"
done

for bad in tests/programs/bad/*.vm; do
    if adb shell "$REMOTE_DIR/vm_exec --verify $REMOTE_DIR/$bad" >/dev/null 2>&1; then
        echo "UNEXPECTED PASS on bad program: $bad"
        exit 1
    fi
    echo "OK (rejected): $bad"
done
