#!/bin/bash
# Replay Memory Bug Crashes Found by AFL++
# This replays all crashes from demo_afl_crashes.sh

echo "=== Replay Memory Crashes ==="
echo ""
echo "This script replays crashes found by AFL++ to show the error details."
echo ""

# Check if crash directory exists
if [ ! -d "/tmp/afl_buggy_output/default/crashes" ]; then
    echo "❌ No crashes found!"
    echo ""
    echo "Please run ./demo_afl_crashes.sh first to generate crashes."
    exit 1
fi

# Count total crashes (excluding README.txt)
TOTAL_CRASHES=$(find /tmp/afl_buggy_output/default/crashes -type f -name "id:*" | wc -l)

if [ $TOTAL_CRASHES -eq 0 ]; then
    echo "❌ No crash files found (only README.txt exists)"
    echo ""
    echo "Run ./demo_afl_crashes.sh and let AFL++ fuzz for 2 minutes."
    exit 1
fi

echo "Found $TOTAL_CRASHES crash file(s)."
echo ""

# Replay each crash
CRASH_NUM=1
for CRASH_FILE in /tmp/afl_buggy_output/default/crashes/id:*; do
    echo "--- Crash #$CRASH_NUM of $TOTAL_CRASHES ---"
    
    # Extract signal type from filename
    SIGNAL=$(echo "$CRASH_FILE" | grep -oP 'sig:\K\d+' || echo "unknown")
    
    # Decode signal type
    case $SIGNAL in
        06) BUG_TYPE="SIGABRT - Buffer Overflow (detected by AddressSanitizer)" ;;
        08) BUG_TYPE="SIGFPE - Division by Zero" ;;
        11) BUG_TYPE="SIGSEGV - NULL Pointer Dereference" ;;
        *) BUG_TYPE="Unknown signal $SIGNAL" ;;
    esac
    
    echo "File: $(basename "$CRASH_FILE")"
    echo "Signal: $SIGNAL ($BUG_TYPE)"
    echo ""
    echo "Input bytes:"
    hexdump -C "$CRASH_FILE"
    echo ""
    echo "Running buggy program with this input..."
    echo ""
    
    # Run the crash (timeout after 2 seconds in case of hang)
    timeout 2s /tmp/buggy_harness < "$CRASH_FILE" 2>&1 | head -n 25 || true
    
    echo "This is bug #$CRASH_NUM: $BUG_TYPE"
    echo ""
    
    CRASH_NUM=$((CRASH_NUM + 1))
done

echo ""
echo "=== Summary ==="
echo "Total crashes replayed: $TOTAL_CRASHES"
echo ""
echo "These bugs were found automatically by AFL++!"
echo ""
echo "To debug a specific crash:"
echo "  gdb /tmp/buggy_harness"
echo "  (gdb) run < /tmp/afl_buggy_output/default/crashes/id:000000*"
echo ""
echo "To minimize a crash input:"
echo "  afl-tmin -i crash_file -o minimized.bin -- /tmp/buggy_harness"
echo ""
