#!/bin/bash

# Clean up previous runs
rm -rf logic_output
mkdir -p logic_input

echo "=== AFL++ Logic Bug Demo ==="
echo ""
echo "This demo shows AFL++ finding a LOGIC bug (not a memory crash)."
echo "The harness checks data integrity after every operation."
echo "If integrity fails (e.g. wrong tree height), it aborts."
echo ""

# Check if AFL is installed
if ! command -v afl-fuzz &> /dev/null; then
    echo "❌ AFL++ is not installed!"
    echo "Please install it with: sudo apt-get install afl++"
    exit 1
fi

echo "Compiling logic harness..."
afl-clang-fast -I./include -g src/utils.c src/hashmap.c src/avl_tree.c src/integrity_check.c fuzz/logic_harness.c -o logic_harness_afl

if [ ! -f logic_harness_afl ]; then
    echo "❌ Compilation failed!"
    exit 1
fi
echo "Compilation successful."

# Create a seed that is close to the bug (to make demo fast)
# We need key=42 to trigger the bug.
# Opcode (2) + Key (42)
echo "Creating seed corpus..."
printf '\x02\x2A\x00\x00\x00' > logic_input/seed_trigger.bin
printf '\x02\x01\x00\x00\x00' > logic_input/seed_normal.bin

echo ""
echo ""
echo "Starting AFL++..."
echo "Watch for 'saved crashes' to appear."
echo "Press Ctrl+C to stop when you see a crash."
echo ""
sleep 2

# Set environment variables to bypass system checks
export AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1
export AFL_SKIP_CPUFREQ=1
export AFL_NO_AFFINITY=1

afl-fuzz -i logic_input -o logic_output -- ./logic_harness_afl
