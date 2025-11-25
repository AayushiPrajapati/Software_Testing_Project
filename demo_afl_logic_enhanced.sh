#!/bin/bash

# Enhanced Logic Bug Demo - More realistic bug patterns

echo "=== AFL++ Enhanced Logic Bug Demo ==="
echo ""
echo "This demo injects 4 different types of logic bugs:"
echo "  1. Key == 42 corrupts root height"
echo "  2. Deleting key divisible by 7 corrupts left child"
echo "  3. Boundary values cause overflow"
echo "  4. Sequential inserts trigger rotation bug"
echo ""
echo "AFL++ will find inputs that trigger these bugs."
echo ""

# Clean up previous runs
rm -rf enhanced_logic_output
mkdir -p enhanced_logic_input

# Check if AFL is installed
if ! command -v afl-fuzz &> /dev/null; then
    echo "❌ AFL++ is not installed!"
    echo "Please install it with: sudo apt-get install afl++"
    exit 1
fi

echo "Compiling enhanced logic harness..."
afl-clang-fast -I./include -g src/utils.c src/hashmap.c src/avl_tree.c src/integrity_check.c fuzz/logic_harness_enhanced.c -o logic_harness_enhanced_afl

if [ ! -f logic_harness_enhanced_afl ]; then
    echo "❌ Compilation failed!"
    exit 1
fi
echo "Compilation successful."

echo ""
echo "Creating targeted seed corpus..."

# Seed 1: Target Bug #1 (key == 42)
printf '\x00\x2A\x00\x00\x00' > enhanced_logic_input/seed_bug1.bin

# Seed 2: Target Bug #2 (key % 7 == 0)
printf '\x01\x07\x00\x00\x00' > enhanced_logic_input/seed_bug2.bin
printf '\x01\x0E\x00\x00\x00' > enhanced_logic_input/seed_bug2b.bin

# Seed 3: Target Bug #3 (INT_MAX)
printf '\x00\xFF\xFF\xFF\x7F' > enhanced_logic_input/seed_bug3_max.bin
printf '\x00\x00\x00\x00\x80' > enhanced_logic_input/seed_bug3_min.bin

# Seed 4: Target Bug #4 (sequential pattern)
printf '\x00\x01\x00\x00\x00\x00\x02\x00\x00\x00\x00\x03\x00\x00\x00\x00\x04\x00\x00\x00\x00\x05\x00\x00\x00' > enhanced_logic_input/seed_bug4_seq.bin

# Generic seeds
printf '\x00\x00\x00\x00\x00' > enhanced_logic_input/seed_normal.bin
printf '\x02\x10\x00\x00\x00' > enhanced_logic_input/seed_search.bin

echo "Created 8 targeted seed files."

echo ""
echo ""
echo "Starting AFL++..."
echo "AFL++ should find crashes for all 4 bug types."
echo "Press Ctrl+C to stop when you see crashes."
echo ""
sleep 2

# Set environment variables
export AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1
export AFL_SKIP_CPUFREQ=1
export AFL_NO_AFFINITY=1

# Run AFL++ with timeout (3 minutes to find multiple bugs)
timeout 180s afl-fuzz -i enhanced_logic_input -o enhanced_logic_output -- ./logic_harness_enhanced_afl 2>&1 || true

echo ""
echo "Results:"
CRASHES=$(find enhanced_logic_output/default/crashes -type f -name "id:*" 2>/dev/null | wc -l)

echo "  Total crashes found: $CRASHES"
echo ""

if [ $CRASHES -gt 0 ]; then
    echo "AFL++ found logic bugs!"
    echo ""
    echo "Crash files location:"
    echo "  enhanced_logic_output/default/crashes/"
    echo ""
    
    echo "Analyzing crashes..."
    echo ""
    
    # Try to identify which bugs were triggered
    CRASH_COUNT=0
    for crash_file in enhanced_logic_output/default/crashes/id:*; do
        if [ -f "$crash_file" ]; then
            CRASH_COUNT=$((CRASH_COUNT + 1))
            if [ $CRASH_COUNT -le 4 ]; then
                echo "--- Crash #$CRASH_COUNT ---"
                ./logic_harness_enhanced_afl < "$crash_file" 2>&1 | grep "LOGIC BUG" || echo "  (Crash detected)"
            fi
        fi
    done
    
    echo ""
    echo ""
    echo "Analysis:"
    echo "• Found $CRASHES crash-triggering inputs"
    echo "• Each crash represents a logic bug"
    echo ""
else
    echo "⚠ No crashes found yet - may need more fuzzing time"
    echo "  Try running again or increasing timeout in the script"
fi

# Cleanup
rm -f logic_harness_enhanced_afl

echo ""
echo "Demo complete!"
echo "To analyze specific crashes, run:"
echo "  ./logic_harness_enhanced_afl < enhanced_logic_output/default/crashes/id:XXXXXX"
