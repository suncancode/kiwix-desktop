# Test Functions Dictionary: Explanation & Purpose

This document explains the specific Google Test functions written across our testing suites. It serves as a dictionary for developers to understand what each automated test is validating.

---

## 1. `test_port_url_settings.cpp`
Focus: Settings bounds, string parsing for URLs, and network query logic.

*   `ZoomBoundsTest`
    *   **Logic Modeled:** `zoomFactor()`
    *   **Purpose:** Ensures the frontend zoom level stays within safe bounds (MIN = 0.1, MAX = 5.0). Prevents Qt WebEngine rendering crashes if the internal scaling logic receives negative or extremely large variables.
*   `PortStoreTest`
    *   **Logic Modeled:** `kiwixServerPort()`
    *   **Purpose:** The local server port must fall within `1` to `65535`. This test feeds inputs such as `0`, `-1`, or `99999`. The expected outcome is that invalid out-of-bounds parameters automatically forcefully resolve to the default port `8080`.
*   `ExtractZimIdTest`
    *   **Logic Modeled:** `zimIdFromUrl()`
    *   **Purpose:** When provided an internal URL like `zim://[ID_HASH]/path/to/article.html`, this tests the substring logic that strips the scheme and stops at the first slash to cleanly return only `[ID_HASH]`.
*   `RoutingTest`
    *   **Logic Modeled:** `requestStarted()`
    *   **Purpose:** Tests the algorithm identifying HTTP request targets by examining the suffix. Ensures `.zim` correctly identifies as Content routing, `.meta` as Metadata tasks, and `.search` for query routines.

---

## 2. `test_library_filter_sort.cpp`
Focus: Content Manager data sorting, filtering constraints, and Library displays.

*   `LanguageFilterTest`
    *   **Logic Modeled:** `bookMatchesFilter()`
    *   **Purpose:** Tests the array searching functionality. Checks if a book with language tag `eng` is correctly parsed. Additionally tests the crucial edge case where sending an empty language `""` string returns all array items rather than returning an empty array.
*   `QueryFilterTest`
    *   **Logic Modeled:** `bookMatchesFilter()` (Title matching)
    *   **Purpose:** A parameterized test validating search logic. It verifies that substrings are matched symmetrically and case-insensitively using `std::transform` lowercasing algorithms (e.g., `WiKiPeDiA` matches `wikipedia`).
*   `SortDateTest`, `SortTitleTest`, `SortSizeTest`
    *   **Logic Modeled:** `std::sort` / `Ascending-Descending comparators`
    *   **Purpose:** Validates the application's C++ lambda sorting comparators. Feeds an intentionally chaotic, unsorted array of mock ZIM book datasets, and asserts that the final output guarantees precise chronologic or byte-size ordering according to the Ascending/Descending switch.
*   `CategoryFormatTest`
    *   **Logic Modeled:** UI translation layer for categories
    *   **Purpose:** Validates string extraction so raw dictionary outputs like `category=ted` map gracefully into standard front-end labels.

---

## 3. `test_fuzz_extended.cpp`
Focus: Extreme boundary checking, stress payloads, and arithmetic vulnerability tests.

*   `RealTabCountTest`
    *   **Logic Modeled:** `TabBar::realTabCount()`
    *   **Purpose:** Qt injects a permanent pseudo-tab (+ Button) on the TabBar interface. Real tabs are technically `totalCount - 1`. This tests the protective mathematical rule guaranteeing a minimum floor of `0` even if Qt behavior bugs out and reports internal count as -1, preventing Segfaults.
*   `CloseTabTest`
    *   **Logic Modeled:** `TabBar::closeTab(int index)`
    *   **Purpose:** Prevents attempting to delete array elements out of the boundary. Tests ensuring `index <= 0` (The master locked Libary Tab) or `index >= realTabCount` (The pseudo-button) immediately evaluates false and prevents execution.
*   `MimeSplitTest`
    *   **Logic Modeled:** URL Protocol String Mime Validation
    *   **Purpose:** Verifies proper string splitting parsing rules so parameters trailing a semicolon (e.g., `;charset=UTF-8`) are reliably stripped, outputting only safe, standard `text/html`-style Mime identifiers for the backend renderer.
*   `Adversarial Tests Suite` (`AdversarialRouteTest`, etc.)
    *   **Logic Modeled:** Input Sanitization Resilience 
    *   **Purpose:** Executes functions heavily utilizing loops, `std::string` operations, and bounds constraints using a dictionary array of `70+` malicious payloads. Payloads include massive un-null-terminated buffers, Path Traversals, and Injection symbols, designed to check if purely algorithmic paths can survive malicious buffers without crashing.
