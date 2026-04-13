# Team Meeting Notes: Kiwix Desktop Testing Strategy & Architecture

## 1. Strategy: Why "Headless True-Logic Testing"?
Testing a Qt/C++ graphical application (GUI) directly via automated pipelines is notoriously brittle and slow due to deep display server dependencies. Our approach avoids this bottleneck completely. 

**Our Strategy:**
*   **Decouple Logic from UI:** We identified and extracted the core data-processing algorithms from `src/*.cpp` (e.g., URL routing, filtering, sorting, indexing).
*   **Headless Mocking:** We built a lightweight C++ environment that feeds mock data directly into these algorithms without booting the Qt interface.
*   **Data-Driven Parameterization:** Because execution is headless, tests run at lightning speed (all tests finish in < 20ms). This allowed us to apply extreme Fuzzing and Parameterized Testing to push the coverage over the 1,000 test case milestone required by our CSCI926 project.

---

## 2. Test Suites to Source Logic Mapping

Here is the exact 1-to-1 breakdown of what each test file validates inside the core components of Kiwix Desktop:

### A. `test_port_url_settings.cpp` (Configuration & Networking)
*   **Targets:** `src/urlschemehandler.cpp`, `src/settingsmanager.cpp`, `src/opdsrequestmanager.cpp`
*   **What it does:**
    *   **ZIM URL Routing:** Validates `zim://` internal protocols. Ensures the code correctly routes traffic to search handlers (`.search`), metadata handlers (`.meta`), or content renderers (`.zim`) based on suffix extraction.
    *   **ZIM ID Extraction:** Verifies the string slicing algorithm that strips the `zim://` prefix to extract the exact book UUID.
    *   **Settings Constraints:** Tests configurations like zoom factors (verifying bounds `MIN=0.1`, `MAX=5.0`) and network port validations (`1 - 65535`).

### B. `test_library_filter_sort.cpp` (Core Business Logic)
*   **Targets:** `src/library.cpp`, `src/contentmanager.cpp`
*   **What it does:**
    *   **Multi-dimensional Search:** Simulates the UI book library. Validates algorithmic filtering by Language (ISO 639), Category tags (`wikipedia`, `ted`), and dynamic queries. Notably handles edge cases like empty strings `""` correctly resolving to "No Filter" rather than "Empty Array".
    *   **Sorting Algorithms:** Feeds a chaotic array of 15 fully-mocked books into the `std::sort` comparators. Asserts that ascending and descending sorting by Title, Size, and Date accurately mirror native chronological and binary ordering.

### C. `test_fuzz_extended.cpp` (Stress & Boundary Fuzzing)
*   **Targets:** `src/tabbar.cpp`, `src/searchbar.cpp`, `src/urlschemehandler.cpp` (MIME Parsers)
*   **What it does:**
    *   **Tab Index Math Boundaries:** The Qt `QTabBar` uses a "+ New Tab" pseudo-tab at the end. The real count is always `Total - 1`. This mathematical boundary is prone to `Out-of-Bounds` crash bugs. Tests strictly assert that closing the 0th or maximum tab index is safely blocked by the logic.
    *   **MIME Splitting Validations:** Validates the binary string handler that strips charset encodings (e.g., extracting `text/html` from `text/html;charset=utf-8`).
    *   **Adversarial Fuzzing:** The crown jewel for reaching 1,000+ tests. We generated over 70+ massive malicious payloads (SQL Injection `admin'--`, XSS `<script>`, path traversals `../../`, control bytes `\x00`). These are fed simultaneously across 5 distinct system parsers to prove the C++ backend operates safely and ignores payload attacks.

---

## 3. Next Steps & Action Items
*   **CI/CD Integration:** We can leverage this fast, headless execution by embedding `run_all_tests.ps1` natively into GitHub Actions.
*   **Expand Testing Domain:** Now that our Mock Framework is established, team members can divide and conquer untested `src/` modules (e.g., ZIM extraction algorithms or OPDS download handling).
*   **Community Contribution:** Prepare a report of the specific search-query design flaws we found and propose pushing our internal Fuzz testing suite upstream to the official Kiwix GitHub repository.
