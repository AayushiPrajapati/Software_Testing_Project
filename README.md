1. GITHUB LINK - https://github.com/AayushiPrajapati/Software_Testing_Project.git

2. OVERVIEW -

This project demonstrates comprehensive fuzz testing on a custom-built C library implementing memory-critical data structures (Hash Map, AVL Tree, Stack and Queue). Using AFL as the primary fuzzing tool along with AddressSanitizer and UndefinedBehaviorSanitizer, we developed a command-based fuzzing harness that translates random bytes into structured operations, enabling deep code coverage and detection of both memory corruption bugs and logic errors.

3. TEST CASE STRATEGY -

This project employs a hybrid testing strategy combining "Grey-box Fuzzing" and "Oracle-based Integrity Checking" to ensure the robustness and correctness of the implemented data structures (Hash Map and AVL Tree).

a. Grey-box Fuzzing (AFL++)
---------------------------
We use American Fuzzy Lop plus plus (AFL++), a coverage-guided fuzzer, to automatically generate test inputs.
- **Goal:** To explore edge cases and find memory corruption bugs (crashes) that manual testing might miss.
- **Method:**
    - We created "harnesses" (fuzz/fuzz_harness.c, fuzz/logic_harness.c) that read raw byte input from the fuzzer and translate it into data structure operations (Insert, Delete, Search).
    - AFL++ instruments the code to track which branches are taken. It mutates inputs to maximize code coverage.
    - **Sanitizers:** We compile with AddressSanitizer (ASan) and UndefinedBehaviorSanitizer (UBSan) to detect memory safety issues (buffer overflows, use-after-free) immediately.

b. Integrity Checking
----------------------
To detect "Logic Bugs" (where the program doesn't crash but produces wrong results), we implemented a runtime verification system.
- **Goal:** To ensure data structure invariants are maintained after every operation.
- **Method:**
    - **AVL Tree Invariants:** We verify the BST property (sorted keys), Balance Factor (-1, 0, 1), and Height consistency.
    - **Hash Map Invariants:** We verify size consistency (count matches tracked size) and Load Factor limits.
    - If any invariant is violated during fuzzing, the harness forces a crash (abort), allowing AFL++ to report it as a bug.

c. Manual & Stress Testing
--------------------------
- **Standalone Tests:** `test/standalone_test.c` performs deterministic functional testing of all operations.
- **Stress Testing:** We simulate high-load scenarios (1000+ random operations) to verify stability under pressure.


4. OPEN SOURCE TESTING TOOLS USED -

The following open-source tools were used in the development and testing of this project:

a. AFL++ (American Fuzzy Lop plus plus)

b. Clang / LLVM

c. GNU Make

5. AI TOOLS USED -

a. CHATGPT

b. CLAUDE

6. TEST RESULTS SUMMARY
====================

Project: Data Structure Library with Fuzzing Tests
Environment: Linux (Ubuntu/Debian compatible)

 CODE STATISTICS
------------------
- Total Lines of Code: ~1361 lines
- Source Files: 1092 lines
- Header Files: 269 lines
- Fuzz Harness: 402 lines

 FUNCTIONAL TESTING (Stress Test)
-----------------------------------
A stress test simulating 1000 random operations was executed successfully.

- *Total Operations:* 1000
- *Result:* PASSED (No crashes, no errors)

*Hash Map Performance:*
- Final Size: 44 entries
- Load Factor: 68.75% (Healthy)
- Collisions Handled: 27
- Max Chain Length: 2 (Excellent distribution)

*AVL Tree Performance:*
- Final Size: 59 nodes
- Tree Height: 7 (Optimal for ~60 nodes)
- Rotations Performed: 54
  - LL: 18
  - RR: 20
  - LR: 10
  - RL: 6
- Balance Verified: YES

 BUG DETECTION VERIFICATION
-----------------------------
The testing infrastructure was verified to correctly detect both memory and logic errors.

*Memory Bug Detection (Sanitizers):*
- Test: Buffer Overflow Injection
- Tool: AddressSanitizer (ASan)
- Result: DETECTED (Crash caught successfully)

*Logic Bug Detection (Integrity Oracles):*
- Test: Tree Height Corruption
- Tool: Integrity Check Harness
- Result: DETECTED (Logic error caught and reported)

 CONCLUSION
-------------
The data structure library (Hash Map, AVL Tree, Queue, Stack) has been verified for:
[x] Correctness under normal usage
[x] Stability under stress (1000+ ops)
[x] Integrity of internal states
[x] Fuzzing readiness (Harnesses are functional)




