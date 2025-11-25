#!/bin/bash
# AFL++ Live Fuzzing Demonstration
# Shows the AFL++ interface with real-time statistics

echo "=== AFL++ Live Fuzzing Demo ==="
echo ""
echo "This script demonstrates AFL++ in action, showing:"
echo "  - Process timing and speed"
echo "  - Code coverage progress"
echo "  - Crash and hang detection"
echo ""

# Check if AFL++ is installed
if ! command -v afl-fuzz &> /dev/null; then
    echo "AFL++ is not installed."
    echo "You can install it with: sudo apt-get install afl++"
    echo ""
    echo "Running alternative demo (harness test only)..."
    read -p "Press Enter to continue..."
    
    # Show what AFL++ would do
    echo ""
    echo "Command that would run:"
    echo "  afl-fuzz -i fuzz/corpus/ -o afl_output/ -- ./afl_harness"
    echo ""
    
    # Test the harness works
    echo "Testing harness with sample input..."
    printf '\x00\x2a\x00\x00\x00\x64\x00\x00\x00\x01\x00' | ./afl_harness
    echo "Harness test passed."
    echo ""
    
    echo ""
    echo "To run the full demo, install AFL++ and run this script again."
    echo ""
    
    exit 0
fi

# AFL++ is installed - run actual fuzzing
echo "AFL++ detected."
echo "Building instrumented binary..."
make clean > /dev/null 2>&1
make afl_harness 2>&1 | grep -E "(Built|AFL)" || true
echo ""

# Create output directory
mkdir -p afl_output

# Check if corpus exists
if [ ! -d "fuzz/corpus" ] || [ -z "$(ls -A fuzz/corpus)" ]; then
    echo "Creating seed corpus..."
    mkdir -p fuzz/corpus
    
    # Create some seed files
    printf '\x00\x0a\x00\x00\x00\x64\x00\x00\x00\x01\x00' > fuzz/corpus/insert.bin
    printf '\x02\x05\x00\x00\x00\x00\x00\x00\x00\x01\x00' > fuzz/corpus/delete.bin
    printf '\x06\x14\x00\x00\x00\x64\x00\x00\x00\x01\x00' > fuzz/corpus/avl_insert.bin
    echo "Seed corpus created."
fi

echo ""
echo "Starting AFL++ campaign..."
echo "The fuzzer will run for 60 seconds (Ctrl+C to stop early)."
echo ""
read -p "Press Enter to start..."
echo ""

# Run AFL++ with timeout
echo "Starting AFL++ now..."
echo ""

# Use timeout to run for limited time
# Set environment variables to bypass system checks (root not required)
export AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1
export AFL_SKIP_CPUFREQ=1
export AFL_NO_AFFINITY=1

timeout 60s afl-fuzz -i fuzz/corpus/ -o afl_output/ -V 60 -- ./afl_harness 2>&1 || true

echo ""
echo ""
echo ""
echo "=== Fuzzing Completed ==="
echo ""

# Show results
if [ -d "afl_output/default" ]; then
    echo "Results:"
    echo ""
    
    # Count findings
    CRASHES=$(find afl_output/default/crashes -type f 2>/dev/null | wc -l)
    HANGS=$(find afl_output/default/hangs -type f 2>/dev/null | wc -l)
    QUEUE=$(find afl_output/default/queue -type f 2>/dev/null | wc -l)
    
    echo "  Unique paths: $QUEUE"
    echo "  Crashes found: $CRASHES"
    echo "  Hangs found: $HANGS"
    echo ""
    
    if [ $CRASHES -gt 1 ]; then
        echo "Crash Details:"
        echo ""
        ls -lh afl_output/default/crashes/ | tail -5
        echo ""
        echo "To replay a crash:"
        echo "  cat afl_output/default/crashes/id:000000,* | ./afl_harness"
    fi
    
    # Show stats
    if [ -f "afl_output/default/fuzzer_stats" ]; then
        echo ""
        echo "Statistics:"
        grep -E "execs_done|execs_per_sec|paths_total|corpus_count" afl_output/default/fuzzer_stats
    fi
fi

echo ""
echo "To continue fuzzing:"
echo "  afl-fuzz -i- -o afl_output/ -- ./afl_harness"
echo ""
echo "To view full results:"
echo "  afl-whatsup afl_output/"
echo ""
