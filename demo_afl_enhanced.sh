#!/bin/bash

# Enhanced AFL++ Demo - Tests real data structures with edge cases

echo "=== AFL++ Enhanced Fuzzing Demo ==="
echo ""
echo "This demo uses an enhanced harness that tests:"
echo "  • Boundary values (INT_MIN, INT_MAX, 0, -1, 1)"
echo "  • Sequential patterns (ascending/descending)"
echo "  • Hash collision scenarios"
echo "  • AVL rotation stress tests"
echo "  • Rapid insert/delete cycles"
echo ""

# Check if AFL is installed
if ! command -v afl-fuzz &> /dev/null; then
    echo "❌ AFL++ is not installed!"
    echo "Please install it with: sudo apt-get install afl++"
    exit 1
fi

echo "Compiling enhanced harness..."
afl-clang-fast -I./include -g src/utils.c src/hashmap.c src/avl_tree.c src/queue.c src/stack.c fuzz/fuzz_harness_enhanced.c -o fuzz_harness_enhanced_afl -lm

if [ ! -f fuzz_harness_enhanced_afl ]; then
    echo "❌ Compilation failed!"
    exit 1
fi
echo "Compilation successful."

# Create seed corpus with diverse inputs
echo ""
echo "Creating enhanced seed corpus..."
mkdir -p enhanced_fuzz_input
rm -rf enhanced_fuzz_output

# Seed 1: Boundary value test
printf '\x10\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00' > enhanced_fuzz_input/seed_boundary.bin

# Seed 2: Sequential ascending
printf '\x11\x00\x00\x00\x00\x00\x00\x00\x00\x0A\x00' > enhanced_fuzz_input/seed_seq_asc.bin

# Seed 3: Sequential descending  
printf '\x12\x64\x00\x00\x00\x00\x00\x00\x00\x0A\x00' > enhanced_fuzz_input/seed_seq_desc.bin

# Seed 4: Collision pattern
printf '\x15\x10\x00\x00\x00\x00\x00\x00\x00\x14\x00' > enhanced_fuzz_input/seed_collision.bin

# Seed 5: AVL rotation stress
printf '\x16\x32\x00\x00\x00\x00\x00\x00\x00\x00\x00' > enhanced_fuzz_input/seed_rotation.bin

# Seed 6: Rapid clear/refill
printf '\x17\x00\x00\x00\x00\x00\x00\x00\x00\x14\x00' > enhanced_fuzz_input/seed_rapid.bin

# Seed 7: Mixed operations
printf '\x00\x05\x00\x00\x00\x32\x00\x00\x00\x00\x00' > enhanced_fuzz_input/seed_mixed.bin

echo "Created 7 diverse seed files."

echo ""
echo ""
echo "Starting AFL++ (running for 3 minutes)..."
echo "Watch for:"
echo "  • Code paths explored"
echo "  • Unique crashes found"
echo "  • Execution speed"
echo ""
echo "Press Ctrl+C to stop early."
echo ""
sleep 2

# Set environment variables
export AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1
export AFL_SKIP_CPUFREQ=1
export AFL_NO_AFFINITY=1

# Run AFL++ with timeout
timeout 180s afl-fuzz -i enhanced_fuzz_input -o enhanced_fuzz_output -- ./fuzz_harness_enhanced_afl 2>&1 || true

echo ""
echo "Results:"
CRASHES=$(find enhanced_fuzz_output/default/crashes -type f -name "id:*" 2>/dev/null | wc -l)
HANGS=$(find enhanced_fuzz_output/default/hangs -type f -name "id:*" 2>/dev/null | wc -l)
QUEUE=$(find enhanced_fuzz_output/default/queue -type f -name "id:*" 2>/dev/null | wc -l)

echo "  Unique test cases: $QUEUE"
echo "  Crashes found: $CRASHES"
echo "  Hangs found: $HANGS"
echo ""

if [ $CRASHES -gt 0 ]; then
    echo "AFL++ found bugs!"
    echo ""
    echo "Crash files location:"
    echo "  enhanced_fuzz_output/default/crashes/"
    echo ""
    ls -lh enhanced_fuzz_output/default/crashes/ | grep "^-" | head -5
else
    echo "No crashes found - data structures appear robust."
fi

echo ""
echo "================================================================"
echo "  Key Insights"
echo "================================================================"
echo "• The enhanced harness tested edge cases that basic testing misses"
echo "• AFL++ explored $QUEUE unique execution paths"
echo "• This demonstrates thorough automated testing"
echo ""

# Cleanup
rm -f fuzz_harness_enhanced_afl

echo "Demo complete!"
echo "To re-run enhanced fuzzing, execute: ./demo_afl_enhanced.sh"
