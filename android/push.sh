#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="${1:-build-android}"
REMOTE_DIR="/data/local/tmp/customvm"

if ! command -v adb >/dev/null 2>&1; then
    echo "deferred: adb not found"
    exit 1
fi

DEVICE_COUNT=$(adb devices | awk 'NR>1 && $2=="device" {print $1}' | wc -l)
if [ "$DEVICE_COUNT" -eq 0 ]; then
    echo "deferred: no adb device"
    exit 1
fi

if [ ! -f "$BUILD_DIR/vm_exec" ]; then
    echo "error: $BUILD_DIR/vm_exec not found; build Android target first"
    exit 1
fi

adb shell "mkdir -p $REMOTE_DIR/examples $REMOTE_DIR/tests/programs/bad $REMOTE_DIR/tests/debug-scripts"
adb push "$BUILD_DIR/vm_exec" "$REMOTE_DIR/vm_exec"
if [ -f "$BUILD_DIR/tests/vm_tests" ]; then
    adb push "$BUILD_DIR/tests/vm_tests" "$REMOTE_DIR/vm_tests"
fi
adb push examples/. "$REMOTE_DIR/examples/"
adb push tests/programs/. "$REMOTE_DIR/tests/programs/"
adb push tests/debug-scripts/. "$REMOTE_DIR/tests/debug-scripts/"
adb shell "chmod +x $REMOTE_DIR/vm_exec"
echo "pushed to $REMOTE_DIR"
