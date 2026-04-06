# CSCI926 SOFTWARE TESTING AND ANALYSIS 
## COMPREHENSIVE TEST PLAN: KIWIX DESKTOP 2.5.1

### 1. OVERALL STRATEGIC APPROACH
Drawing upon the ISTQB Foundation Level standards, our testing strategy employs a **Hybrid Testing Model**, combining black-box theoretical design with highly efficient grey-box automated execution systems.

┌─────────────────────────────────────────────────────────────┐
│  **SCENARIO DESIGN (BLACK-BOX THEORY)**                     │
│  - Equivalence Partitioning (EP)                            │
│  - Boundary Value Analysis (BVA)                            │
│  - Decision Table Testing                                   │
│  - State Transition Diagramming                             │
├─────────────────────────────────────────────────────────────┤
│  **PRACTICAL AUTOMATION SYSTEM (GREY-BOX EXECUTION)**       │
│  1. Core Backend: Google Test Framework (GTest Fuzzing)     │
│  2. User Interface: QtTest Native Automation Framework      │
│  3. Data Autogeneration: Python Script (1,000+ Boundaries)  │
└─────────────────────────────────────────────────────────────┘

### 2. TOOL SELECTION & TECHNICAL RATIONALE
Unlike traditional coordinate-dependent GUI automation tools (which are notoriously brittle and slow, taking hours to execute 1,000 instances), our approach leverages native C++ hooks to drastically reduce test flakiness and execute 1,000 test cases in milliseconds.

*   **Google Test (GTest) - Primary Strategy for 1000+ Constraint:** 
    We utilize GTest's Data-Driven Parameterized suite (`INSTANTIATE_TEST_SUITE_P`). This allows us to write a single verification block and inject 1,000 automatically generated edge-cases (e.g., extremely long strings, malicious payloads) directly into Kiwix’s backend functions (e.g., `SearchBar`, `UrlSchemeHandler`). 
*   **Traceability Factor:** When an input crashes the software, GTest isolates the exact C++ source file and line (e.g., `searchbar.cpp:115`) causing the memory leak or buffer overflow, fulfilling the assignment's traceability requirement.
*   **QtTest Framework (For UI Testing):** 
    For components that absolutely require visual interactions, we use QtTest. Instead of blindly clicking XY coordinates on the screen, QtTest programmatically calls buttons inside the application’s memory (e.g., `QTest::mouseClick(ui->searchButton);`), guaranteeing 100% execution accuracy regardless of screen resolution.

---

### 3. TEST CASE ALLOCATION (1,160 TEST CASES TOTAL)

| # | Module | ISTQB Testing Technique | Execution Engine | Test Cases | Priority |
|---|---|---|---|---|---|
| 1 | Application Lifecycle | State Transition | QtTest | 40 | P1 |
| 2 | **ZIM Library Management** | EP + BVA | **GTest (Backend)** | 150 | P1 |
| 3 | Download & OPDS | Decision Table | QtTest/GMock | 150 | P1 |
| 4 | **Search Feature** | EP + BVA + Edge Cases | **GTest (Fuzzing)** | 200 | P1 |
| 5 | Content Rendering (WebView) | Exploratory / Scenario | QtTest | 100 | P1 |
| 6 | Navigation & Tabs | State Transition | QtTest | 100 | P2 |
| 7 | Global Settings | EP + BVA | GTest | 80 | P2 |
| 8 | Reading List / Bookmarks | State Transition | GTest | 60 | P2 |
| 9 | Find in Page | EP + BVA | QtTest | 50 | P2 |
| 10 | Table of Contents | EP | QtTest | 30 | P3 |
| 11 | Fullscreen Mode | State Transition | QtTest | 30 | P3 |
| 12 | Local Kiwix Server | EP + BVA | GTest | 40 | P3 |
| 13 | Text-to-Speech | EP | QtTest | 30 | P3 |
| 14 | Keyboard Shortcuts | Decision Table | QtTest | 50 | P2 |
| 15 | **Hardware / Error Bounds** | Exploratory Fuzzing | **GTest (Fuzzing)** | 50 | P1 |
| | **TOTAL** | | | **1,160** | |

---

### 4. DETAILED MODULE BREAKDOWNS (EXECUTION FOCUS)

#### MODULE 2: ZIM File Management (150 TCs via GTest Parameterization)
*Objective: Assess the resilience of `library.cpp` against extreme file system interactions.*

**Equivalence Partitioning (Add ZIM File):**
| Partition | Test Characteristic | Expected Handling Behavior |
|---|---|---|
| Valid Format | Correctly formed `.zim` file (1MB - 2GB) | Successfully added to Library |
| Invalid Format | Random `.mp4` file renamed to `.zim` | Throws format exception / No Crash |
| Corrupt File | Truncated `.zim` file missing headers | Caught read exception / Warning Dialog |
| Boundary Path | Extreme string nesting (`D:\Folder1\...`) | Handled via OS limits securely |
| Encoding Boundary | Path heavily laced with Arabic/CJK chars | Unicode read successful |

**GTest Strategy:** Provide 150 dynamically varying paths and file sizes to the C++ parser sequentially without relying on UI file dialogs.

#### MODULE 4: Search Feature - CRITICAL BUG TARGET (200 TCs via GTest Fuzzer)
*Objective: Target backend search parsing logic (`searchbar.cpp`) for known vulnerabilities (Issue #1472) and Buffer Overflows.*

**Data Generation Strategy:** A script will auto-generate 200 high-risk parameters to feed into GTest:
1. **Normal Partitions:** Standard English ASCII words.
2. **CJK Boundary Issues:** `日本語`, `維基百科` (To directly test Issue #1472 memory crashes).
3. **Very Short Boundaries (BVA):** Empty string `""`, single white space `" "`.
4. **Extreme Long Boundaries (BVA):** 255 chars, 60,000 identical `A` chars.
5. **Malicious Injections:** `' OR '1'='1`, `<script>alert(1)</script>`, directory transversals `../../windows/system32/`.

#### MODULE 6 & 14: Navigation, Tabs & Shortcuts (150 TCs via QtTest)
*Objective: Ensure navigational UI accurately reflects state transitions.*
**State Transition Flow:**
- `[IDLE]` -> `Ctrl+T` -> `[NEW TAB, 2 OPEN]` -> `Ctrl+W` -> `[IDLE]`
**Implementation:** QtTest framework will programmatically blast sequential `QTest::keyClick` commands testing various combinations of rapid shortcut inputs to identify rendering lag or memory management bugs.

#### MODULE 15: Error Handling & Edge Cases (50 TCs via GTest)
*Objective: Force hardware layer boundaries to induce crashes for Bug Discoveries.*
- **TC-1101:** Simulate ZIM reading when Disk Space is 100% full.
- **TC-1103:** Fire Local Kiwix Server (`localkiwixserver.cpp`) on Port 80 while the port is artificially locked by the test suite.
- **TC-1108:** Rapid concurrent modification of `library.xml` during an active read state.

---

### 5. TRACEABILITY & BUG REPORTING PROTOCOL (Outcomes & Bonus Marks)

This methodology explicitly solves the assignment requirement regarding *"tracing failures to bugs and reporting outcome logistics"*.

1. **Sequential Execution & Isolation:**
   When the 1,160 automated tests execute, GTest logs failures chronologically. If Test #742 crashes the program due to a 60,000-character Search Object, GTest isolates the exact malformed standard string responsible.
2. **Crash Tracing (Source Identification):**
   Unlike blind GUI tools, our C++ execution framework allows immediate attachment of the GNU Debugger (GDB). A stack trace immediately identifies the exact variable assignment inside `searchbar.cpp` (or equivalent file) responsible for the Null Pointer Dereference or Out-Of-Bounds exception.
3. **Community Verification (Bonus Factor):**
   Once a failure is repeatedly replicated by our script, we will review the Kiwix Desktop `GitHub Issue Tracker` to ensure the exact bug isn't recognized. 
4. **Issue Drafting:**
   A comprehensive Community Bug Report will be drafted detailing:
   - *Operating Environment* (OS, Commit Hash).
   - *Automated Reproduction Steps* (The exact Fuzz payload discovered by GTest).
   - *Expected vs Actual Behavior* (Crash vs Warning).
   - *Source File Identification* (Trace logs pointing to faulty `.cpp` code).

---

### 6. FINAL REPORT STRUCTURE REQUIREMENTS
The concluding assignment submission will bundle the following artifacts:
1. **Test Plan Document:** This complete methodology overview.
2. **Test Case Inventory:** A generated `.csv` log exhibiting all 1,160 Test ID instances alongside their inputs and assertions.
3. **Execution Record:** Full Terminal output logs (and CI/CD pipelines if utilizing GitHub actions) proving the seamless sequential run context.
4. **Bug Trace Evidence:** GDB Stack Trace logs and links to publicly verified GitHub Community Bug Submissions attributing to our group members.
