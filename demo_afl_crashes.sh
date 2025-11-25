#!/bin/bash
# Create a buggy version to demonstrate AFL++ finding crashes

echo "=== AFL++ Crash Detection Demo ==="
echo ""
echo "This script creates a buggy harness to demonstrate how AFL++ finds crashes."
echo ""

# Create buggy harness
cat > /tmp/buggy_afl_harness.c << 'EOF'
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

/* BUGGY harness that will crash on specific inputs */

int main() {
    uint8_t buffer[1024];
    ssize_t bytes_read = read(STDIN_FILENO, buffer, sizeof(buffer));
    
    if (bytes_read <= 0) {
        return 0;
    }
    
    /* BUG 1: Buffer overflow if first byte is 0xFF */
    if (buffer[0] == 0xFF) {
        char small[5];
        memcpy(small, buffer, 20);  /* OVERFLOW! */
        return 0;
    }
    
    /* BUG 2: Division by zero */
    if (bytes_read >= 2 && buffer[1] == 0x42) {
        int divisor = buffer[0] - 0x42;
        int result = 100 / divisor;  /* Division by zero if buffer[0] == 0x42 */
        printf("Result: %d\n", result);
    }
    
    /* BUG 3: NULL pointer dereference */
    if (bytes_read >= 3 && buffer[2] == 0xDE && buffer[3] == 0xAD) {
        int *ptr = NULL;
        *ptr = 42;  /* NULL deref! */
    }
    
    return 0;
}
EOF

echo "Compiling buggy harness..."
clang -fsanitize=address,undefined -g /tmp/buggy_afl_harness.c -o /tmp/buggy_harness 2>&1 | grep -v "warning" || true

if [ ! -f /tmp/buggy_harness ]; then
    echo "Compilation failed."
    exit 1
fi

echo "Compilation successful."
echo ""

# Test manual triggers
echo "Demonstrating bugs manually:"
echo ""

echo "1. Testing buffer overflow trigger (0xFF)..."
printf '\xFF' > /tmp/trigger_overflow
timeout 2s /tmp/buggy_harness < /tmp/trigger_overflow > /tmp/crash_output 2>&1 || true
head -10 /tmp/crash_output || echo "  [CRASH DETECTED]"

echo ""
echo "2. Testing division by zero trigger (0x42 0x42)..."
printf '\x42\x42' > /tmp/trigger_divzero
timeout 2s /tmp/buggy_harness < /tmp/trigger_divzero > /tmp/crash_output 2>&1 || true
head -10 /tmp/crash_output || echo "  [CRASH DETECTED]"

echo ""
echo "3. Testing NULL dereference trigger (0x?? 0x?? 0xDE 0xAD)..."
printf '\x00\x00\xDE\xAD' > /tmp/trigger_null
timeout 2s /tmp/buggy_harness < /tmp/trigger_null > /tmp/crash_output 2>&1 || true
head -10 /tmp/crash_output || echo "  [CRASH DETECTED]"

echo ""
echo ""
echo "AFL++ can find these automatically."
echo ""

# If AFL++ installed, offer to fuzz
if command -v afl-fuzz &> /dev/null; then
    echo "AFL++ is installed. Would you like to run a quick fuzzing session?"
    echo ""
    read -p "Run AFL++ on buggy harness? (y/n): " choice
    
    if [ "$choice" = "y" ] || [ "$choice" = "Y" ]; then
        mkdir -p /tmp/afl_buggy_input
        mkdir -p /tmp/afl_buggy_output
        
        # Recompile with AFL++ instrumentation
        echo "Recompiling with AFL++ instrumentation..."
        afl-clang-fast -g /tmp/buggy_afl_harness.c -o /tmp/buggy_harness_afl
        
        # Create seed corpus close to bug triggers
        echo "Creating seed corpus..."
        printf '\xFF\x00' > /tmp/afl_buggy_input/seed_overflow.bin
        printf '\x42\x42' > /tmp/afl_buggy_input/seed_divzero.bin
        printf '\x00\x00\xDE\xAD' > /tmp/afl_buggy_input/seed_null.bin
        printf '\x00\x00' > /tmp/afl_buggy_input/seed_normal.bin
        
        echo ""
        echo ""
        echo "Starting AFL++ (running for 3 minutes)..."
        echo "Check the 'findings' section for crashes."
        echo ""
        sleep 2
        
        # Set environment variables to bypass system checks
        export AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1
        export AFL_SKIP_CPUFREQ=1
        export AFL_NO_AFFINITY=1
        
        timeout 180s afl-fuzz -i /tmp/afl_buggy_input -o /tmp/afl_buggy_output -- /tmp/buggy_harness_afl 2>&1 || true
        
        echo ""
        echo "Results:"
        CRASHES=$(find /tmp/afl_buggy_output/default/crashes -type f 2>/dev/null | wc -l)
        echo "  Crashes found: $CRASHES"
        
        if [ $CRASHES -gt 0 ]; then
            echo ""
            echo ""
            echo "AFL++ found crashes!"
            echo ""
            echo "Crash files:"
            ls -lh /tmp/afl_buggy_output/default/crashes/ 2>/dev/null | tail -5
            
            echo ""
            echo ""
            echo "--- Automatic Crash Analysis ---"
            echo "Analyzing first crash..."
            echo ""
            
            # Find first crash file
            CRASH_FILE=$(find /tmp/afl_buggy_output/default/crashes -type f -name "id:*" | head -n 1)
            
            if [ ! -z "$CRASH_FILE" ]; then
                echo "Replaying crash input: $CRASH_FILE"
                echo "----------------------------------------------------------------"
                # Run the crash through the binary to show the error
                timeout 2s /tmp/buggy_harness_afl < "$CRASH_FILE" 2>&1 | head -n 20
                echo "----------------------------------------------------------------"
                echo "----------------------------------------------------------------"
                echo "AFL++ found the input that triggers this bug."
            fi
        fi
    fi
fi

echo ""
echo ""
echo "Summary:"
echo "  • AFL++ generates inputs automatically"
echo "  • Tracks coverage to find new paths"
echo "  • Detects crashes and saves triggering inputs"
echo ""

# Cleanup
rm -f /tmp/buggy_afl_harness.c /tmp/buggy_harness
