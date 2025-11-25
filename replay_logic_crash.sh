#!/bin/bash

echo "=== Replay Logic Crash ==="
echo ""
echo "This script replays a crash found by AFL++ to show the logic error."
echo ""

# Find the first crash file (ignoring README.txt)
CRASH_FILE=$(find logic_output/default/crashes -type f -name "id:*" | head -n 1)

if [ -z "$CRASH_FILE" ]; then
    echo "❌ No crashes found yet! Run ./demo_afl_logic.sh first."
    exit 1
fi

echo "Found crash file: $CRASH_FILE"
echo "Replaying input..."
echo ""

# Run the harness with the crash input
./logic_harness_afl < "$CRASH_FILE"

echo ""
echo ""
echo "The 'crash' was actually a logic bug caught by integrity checks."
