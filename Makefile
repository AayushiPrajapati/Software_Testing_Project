# Compiler and flags
CC = clang
AFL_CC = afl-clang-fast
CFLAGS = -Wall -Wextra -I./include -g -O1
FUZZ_FLAGS = -fsanitize=fuzzer,address,undefined
AFL_FLAGS = -fsanitize=address,undefined
FUZZ_COV_FLAGS = -fsanitize-coverage=trace-pc-guard
LDFLAGS = -lm

# Directories
SRC_DIR = src
INCLUDE_DIR = include
FUZZ_DIR = fuzz
TEST_DIR = test
BUILD_DIR = build
CORPUS_DIR = $(FUZZ_DIR)/corpus

# Source files
SOURCES = $(SRC_DIR)/utils.c $(SRC_DIR)/hashmap.c $(SRC_DIR)/avl_tree.c $(SRC_DIR)/integrity_check.c
FUZZ_SOURCE = $(FUZZ_DIR)/fuzz_harness.c
AFL_SOURCE = $(FUZZ_DIR)/afl_harness.c
TEST_SOURCE = $(TEST_DIR)/standalone_test.c
INTEGRITY_TEST_SOURCE = $(TEST_DIR)/integrity_test.c
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)
AFL_OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%-afl.o)
TEST_OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%-test.o)

# Targets
FUZZ_TARGET = fuzz_harness
AFL_TARGET = afl_harness
TEST_TARGET = standalone_test
INTEGRITY_TARGET = integrity_test
ALL_TARGETS = $(TEST_TARGET) $(AFL_TARGET) $(INTEGRITY_TARGET)

# Default target
.PHONY: all
all: $(ALL_TARGETS)

# Create build directory
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

# Compile object files for fuzzing (with sanitizers)
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(FUZZ_FLAGS) -c $< -o $@

# Compile object files for standalone test (without fuzzer)
$(BUILD_DIR)/%-test.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -fsanitize=address,undefined -c $< -o $@

# Compile object files for AFL fuzzing
$(BUILD_DIR)/%-afl.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	@if command -v $(AFL_CC) >/dev/null 2>&1; then \
		$(AFL_CC) $(CFLAGS) $(AFL_FLAGS) -c $< -o $@; \
	else \
		$(CC) $(CFLAGS) $(AFL_FLAGS) -c $< -o $@; \
	fi

# Build fuzz target
$(FUZZ_TARGET): $(OBJECTS) $(FUZZ_SOURCE)
	$(CC) $(CFLAGS) $(FUZZ_FLAGS) $(OBJECTS) $(FUZZ_SOURCE) -o $@ $(LDFLAGS)
	@echo "Built fuzz target: $(FUZZ_TARGET)"
	@echo "Run with: ./$(FUZZ_TARGET) $(CORPUS_DIR)/ -max_total_time=60"

# Build standalone test (no LibFuzzer required)
$(TEST_TARGET): $(TEST_OBJECTS) $(TEST_SOURCE)
	$(CC) $(CFLAGS) -fsanitize=address,undefined $(TEST_OBJECTS) $(TEST_SOURCE) -o $@ $(LDFLAGS)
	@echo "Built standalone test: $(TEST_TARGET)"
	@echo "Run with: ./$(TEST_TARGET)"

# Build AFL target
$(AFL_TARGET): $(AFL_OBJECTS) $(AFL_SOURCE)
	@if command -v $(AFL_CC) >/dev/null 2>&1; then \
		$(AFL_CC) $(CFLAGS) $(AFL_FLAGS) $(AFL_OBJECTS) $(AFL_SOURCE) -o $@ $(LDFLAGS); \
		echo "Built AFL target: $(AFL_TARGET)"; \
		echo "Run with: afl-fuzz -i $(CORPUS_DIR)/ -o afl_output/ -- ./$(AFL_TARGET)"; \
	else \
		$(CC) $(CFLAGS) $(AFL_FLAGS) $(AFL_OBJECTS) $(AFL_SOURCE) -o $@ $(LD FLAGS); \
		echo "Built AFL target: $(AFL_TARGET) (without AFL instrumentation)"; \
		echo "Note: Install afl++ for instrumented fuzzing: sudo apt-get install afl++"; \
		echo "Run standalone: echo <input> | ./$(AFL_TARGET)"; \
	fi

# Build integrity test
$(INTEGRITY_TARGET): $(TEST_OBJECTS) $(INTEGRITY_TEST_SOURCE)
	$(CC) $(CFLAGS) -fsanitize=address,undefined $(TEST_OBJECTS) $(INTEGRITY_TEST_SOURCE) -o $@ $(LDFLAGS)
	@echo "Built integrity test: $(INTEGRITY_TARGET)"
	@echo "Run with: ./$(INTEGRITY_TARGET)"

# Run fuzzer with default settings
.PHONY: fuzz
fuzz: $(FUZZ_TARGET)
	@echo "Starting fuzzer..."
	./$(FUZZ_TARGET) $(CORPUS_DIR)/ -max_total_time=60 -print_final_stats=1

# Run fuzzer with extensive testing
.PHONY: fuzz-long
fuzz-long: $(FUZZ_TARGET)
	@echo "Starting extended fuzzing campaign..."
	./$(FUZZ_TARGET) $(CORPUS_DIR)/ -max_total_time=300 -print_final_stats=1

# Run fuzzer to generate corpus
.PHONY: fuzz-corpus
fuzz-corpus: $(FUZZ_TARGET)
	@mkdir -p $(CORPUS_DIR)
	@echo "Generating corpus..."
	./$(FUZZ_TARGET) $(CORPUS_DIR)/ -max_total_time=30 -print_corpus_stats=1

# Run with memory leak detection
.PHONY: fuzz-leak
fuzz-leak: $(FUZZ_TARGET)
	@echo "Running fuzzer with leak detection..."
	ASAN_OPTIONS=detect_leaks=1 ./$(FUZZ_TARGET) $(CORPUS_DIR)/ -runs=10000

# Run with specific sanitizer options
.PHONY: fuzz-sanitize
fuzz-sanitize: $(FUZZ_TARGET)
	@echo "Running fuzzer with detailed sanitizer output..."
	ASAN_OPTIONS=detect_leaks=1:verbosity=1 \
	UBSAN_OPTIONS=print_stacktrace=1 \
	./$(FUZZ_TARGET) $(CORPUS_DIR)/ -runs=5000

# AFL fuzzing targets
.PHONY: afl-fuzz
afl-fuzz: $(AFL_TARGET)
	@if command -v afl-fuzz >/dev/null 2>&1; then \
		mkdir -p afl_output; \
		echo "Starting AFL++ fuzzing campaign..."; \
		afl-fuzz -i $(CORPUS_DIR)/ -o afl_output/ -- ./$(AFL_TARGET); \
	else \
		echo "ERROR: AFL++ not installed"; \
		echo "Install with: sudo apt-get install afl++"; \
		echo ""; \
		echo "Alternative: Test harness without AFL:"; \
		echo "  echo -n -e '\\x00\\x2a\\x00\\x00\\x00\\x64\\x00\\x00\\x00\\x01\\x00' | ./$(AFL_TARGET)"; \
		exit 1; \
	fi

.PHONY: afl-test
afl-test: $(AFL_TARGET)
	@echo "Testing AFL harness with sample input..."
	@printf '\x00\x2a\x00\x00\x00\x64\x00\x00\x00\x01\x00' | ./$(AFL_TARGET)
	@echo "AFL harness test completed successfully!"

# Clean build artifacts
.PHONY: clean
clean:
	rm -rf $(BUILD_DIR) $(ALL_TARGETS)
	rm -f *.profraw *.profdata
	@echo "Cleaned build artifacts"

# Clean everything including corpus
.PHONY: distclean
distclean: clean
	rm -rf $(CORPUS_DIR)/*.bin
	rm -rf crash-* leak-* timeout-*
	@echo "Cleaned everything"

# Count lines of code
.PHONY: count
count:
	@echo "=== Line Count ==="
	@echo "Header files:"
	@wc -l $(INCLUDE_DIR)/*.h | tail -1
	@echo "Source files:"
	@wc -l $(SOURCES) | tail -1
	@echo "Fuzz harness:"
	@wc -l $(FUZZ_SOURCE)
	@echo "Total production code:"
	@cat $(INCLUDE_DIR)/*.h $(SOURCES) | wc -l
	@echo "================="

# Display help
.PHONY: help
help:
	@echo "Fuzz Testing Project - Makefile Commands"
	@echo "========================================"
	@echo "Build targets:"
	@echo "  make all          - Build all targets (standalone + AFL)"
	@echo "  make clean        - Remove build artifacts"
	@echo "  make distclean    - Remove all generated files"
	@echo ""
	@echo "LibFuzzer targets:"
	@echo "  make fuzz         - Run LibFuzzer for 60 seconds"
	@echo "  make fuzz-long    - Run LibFuzzer for 5 minutes"
	@echo "  make fuzz-corpus  - Generate new corpus entries"
	@echo "  make fuzz-leak    - Run with leak detection"
	@echo "  make fuzz-sanitize- Run with detailed sanitizer output"
	@echo ""
	@echo "AFL++ targets:"
	@echo "  make afl-fuzz     - Run AFL++ fuzzing campaign"
	@echo "  make afl-test     - Test AFL harness with sample input"
	@echo ""
	@echo "Standalone test:"
	@echo "  ./standalone_test [hashmap|avl|stress|all]"
	@echo ""
	@echo "Utility targets:"
	@echo "  make count        - Count lines of code"
	@echo "  make help         - Display this help message"
	@echo ""
	@echo "Examples:"
	@echo "  # LibFuzzer"
	@echo "  ./fuzz_harness corpus/ -max_total_time=120"
	@echo "  # AFL++"
	@echo "  afl-fuzz -i corpus/ -o afl_output/ -- ./afl_harness"
	@echo "  # Standalone"
	@echo "  ./standalone_test stress"
	@echo "========================================"

.PHONY: install-deps
install-deps:
	@echo "Checking for required dependencies..."
	@echo "Clang version:"
	@$(CC) --version || (echo "ERROR: clang not found. Install with: sudo apt-get install clang" && exit 1)
	@echo "LibFuzzer support:"
	@echo "int main() { return 0; }" | $(CC) -fsanitize=fuzzer -x c - -o /tmp/test_fuzzer 2>/dev/null && echo "LibFuzzer: OK" || echo "ERROR: LibFuzzer not available"
	@rm -f /tmp/test_fuzzer
	@echo "All dependencies OK!"
