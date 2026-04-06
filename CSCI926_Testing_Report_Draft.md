# Software Testing and Analysis (CSCI926) - Testing Report

## 1. Tool Selection and Rationale
To fulfill the requirement of generating 1,000 or more test cases and thoroughly evaluating the target software (**Kiwix Desktop**), our team selected **Google Test (GTest)** as the primary unit testing framework, combined with a **Data-Driven (Fuzz) Testing** approach.

**Why Google Test?**
- **Seamless Integration:** Kiwix Desktop is fundamentally built on C++. Google Test is the industry-standard framework for C++, allowing deep integration into native classes.
- **Value-Parameterized Tests:** Perhaps the most critical reason for its selection is GTest's `INSTANTIATE_TEST_SUITE_P` macro. This feature empowers us to write a single robust test logic block and inject thousands of automatically generated, chaotic inputs (Fuzzing) into it sequentially. This directly satisfies the *1,000+ test cases* requirement autonomously.

**Why MinGW64 (GCC)?**
- The software heavily relies on cross-platform compilation. Using MSYS2/MinGW64 ensures our testing environment mimics standard Linux/Windows compilation pipelines necessary for Kiwix's underlying dependencies (like `libzim`).

## 2. Environment Setup
Setting up the environment for C++ UI-based testing on Windows required careful configuration of system paths and dynamic link libraries (DLLs).
- **Core Frameworks:** Google Test and Google Mock were compiled using CMake and MinGW Makefiles.
- **Execution Pipeline:** Because Kiwix components depend extensively on the Qt Framework (e.g., `<QString>`, `<QApplication>`), initializing any UI class for testing without proper linking causes segmentation faults. To stabilize execution, the environment `$env:PATH` was explicitly directed to GCC and GTest dynamic runtime libraries. A `TestFixture` ensuring the pre-instantiation of `QApplication` was deployed to handle all UI-bound objects safely.

## 3. Testing Strategy: Automated Data-Driven Fuzzing
Generating 1,000 unique manual test cases is highly inefficient and rarely leads to critical bug discovery in a mature open-source product. Instead, we shifted the paradigm to **Targeted Edge-Case Fuzzing**.

**The Strategy:**
1. **Target Identification:** We bypass stable GUI wrappers and directly target robust backend modules that process external or unpredictable user data (e.g., `UrlSchemeHandler` for parsing embedded links, or `SearchBar` for string manipulation).
2. **Data Generation:** A generator script automatically populates a collection of 1,000 to 1,200 chaotic test strings. These include:
   - *Buffer Overflow Triggers:* Strings exceeding 60,000 characters.
   - *Security Injections:* Trivial SQL Injection characters (`DROP TABLE`) and Directory Traversals (`../../../`).
   - *Encoding Failures:* Malformed UTF-8 characters and rapid emoji repetitions.
   - *Boundary Logic:* Empty strings and null bytes.

## 4. Implementation Details and Sequential Execution
Once the chaotic inputs are generated, they are fed sequentially into the targeted C++ class.

**Sequential Execution:** 
By leveraging GTest's parameterized suite, the framework isolates each injected input as a distinct Test Case. When executed, the system processes `Test/000` through `Test/1000` in precise chronological sequence. 

**Outcomes and Failure Detection:**
The expected outcome of blasting the application with 1000 malformed requests is an eventual break in logic or an unhandled exception (Failure). 
- If an input crashes the backend function, GTest immediately flags the exact iteration and input value with `[  FAILED  ]`.
- We utilize the `EXPECT_NO_THROW()` assertion. If the Kiwix logic fails to sanitize the input and issues a runtime crash (such as `std::out_of_range`), the test catches the exception, logs the vulnerable parameter, and safely continues executing without halting the entire test suite.

## 5. Traceability and Community Reporting
Whenever an automated test case fails, we proceed with manual reproduction:
1. We extract the exact malicious input string reported by GTest.
2. We utilize a source-level debugger (GDB) to trace the exact line of execution in the Kiwix Desktop source code (e.g., tracing a Buffer Overflow or Null Pointer Dereference).
3. We audit the official Kiwix Desktop GitHub repository to ensure the bug is genuinely new.
4. A professional bug report containing reproduction steps based on our Fuzz input is submitted for the prospect of community recognition and bonus marks.
