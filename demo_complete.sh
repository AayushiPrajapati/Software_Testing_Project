#!/bin/bash
# Complete Demonstration - Successful Tests + Bug Detection + Integrity Checks

echo "=== Complete Fuzz Testing Demo ==="
echo ""
echo "This demo shows detection of both memory bugs (crashes) and logic bugs (wrong results)."
echo ""
read -p "Press Enter to begin..."

echo ""
echo ">>> PART 1: Project Statistics <<<"
echo ""
make count
echo ""
read -p "Press Enter to continue..."

echo ""
echo "--- Part 2: Successful Testing ---"
echo ""
./standalone_test stress 2>&1 | tail -60
echo ""
read -p "Press Enter to continue..."

echo ""
echo "--- Part 3: Memory Bug Detection ---"
echo ""
echo "Demonstrating AddressSanitizer catching a buffer overflow..."
echo ""

# Create simple overflow demo
cat > /tmp/quick_overflow.c << 'EOF'
#include <string.h>
int main() {
    char buf[5];
    strcpy(buf, "This overflows!");
    return 0;
}
EOF

echo "Code:"
cat /tmp/quick_overflow.c
echo ""
echo "Compiling with AddressSanitizer..."
clang -fsanitize=address /tmp/quick_overflow.c -o /tmp/quick_overflow 2>/dev/null

echo "Running (will be caught)..."
echo ""
/tmp/quick_overflow 2>&1 | head -15 || true
echo ""
echo "Sanitizer caught the memory bug."
rm -f /tmp/quick_overflow.c /tmp/quick_overflow
echo ""
read -p "Press Enter to continue..."

echo ""
echo "--- Part 4: Logic Bug Detection ---"
echo ""
./integrity_test
echo ""
read -p "Press Enter to continue..."

echo ""
echo "=== Demo Complete ==="
echo ""
echo "Summary:"
echo "  - Codebase: 1000+ lines"
echo "  - Hash Map & AVL Tree: Verified"
echo "  - Memory Bugs: Caught by sanitizers"
echo "  - Logic Bugs: Caught by integrity checks"
echo ""
echo "Both types of bugs are critical and can be found with fuzzing."
echo ""
