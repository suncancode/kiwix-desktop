# CSCI926 – Kiwix Desktop Testing: Team Setup Guide

> 💡 **Recommended:** Use **Antigravity** (the AI assistant in VS Code) to help you through every step.
> Open Antigravity, paste any command or error you encounter, and it will guide you in real time.

---

## 🚀 Start Here — Clone the Branch & What to Expect

Your teammate has already committed all test files and guides to the branch `feature/unit_tests`.
**You do NOT need to write any test code.** Just clone this branch, install the required tools below, and run.

### Clone the repo and switch to the correct branch:

```powershell
git clone <your-team-repo-url> kiwix-desktop
cd kiwix-desktop
git checkout feature/unit_tests
```

After cloning, your project folder will already contain:

```
kiwix-desktop/
  tests/
    simple_test.cpp         ← Simple GTest sanity check (no Qt needed)
    test_fuzzing_demo.cpp   ← 1000+ parameterized fuzz tests
    test_about.cpp          ← Qt-dependent test (advanced, skip for now)
  TEAM_SETUP_GUIDE.md       ← This file
  TESTING_SETUP_GUIDE.md    ← Older supplementary reference
  CSCI926_Test_Plan.md      ← Assignment test plan document
  CSCI926_Testing_Report_Draft.md  ← Report draft
```

**To run `simple_test.cpp`, you need to install 4 things:**

| # | Tool | Purpose | Install Location |
|---|---|---|---|
| 1 | MSYS2 (MinGW64) | G++ compiler for Windows | `C:\msys64` |
| 2 | Git | Clone the Google Test repo | System-wide |
| 3 | CMake | Build Google Test from source | System-wide |
| 4 | Google Test (GTest + GMock) | The actual test framework | `C:\gtest` |

> **📌 Qt is NOT needed** for `simple_test.cpp` or `test_fuzzing_demo.cpp`.
> Qt is only required for `test_about.cpp` (advanced — skip unless explicitly needed).

**Verified working environment:**
- **Compiler:** `g++ 15.2.0` (MSYS2 MinGW64)
- **CMake:** `4.3.0`
- **GTest version:** `1.17.0`

---

## Step 1 — Install MSYS2 (Provides G++ Compiler)

MSYS2 gives you the `g++` compiler needed to build C++ programs on Windows.

### 1.1 — Download and Install MSYS2

1. Go to **[https://www.msys2.org](https://www.msys2.org)** and download the installer (`msys2-x86_64-*.exe`).
2. Run the installer. **Accept the default path: `C:\msys64`** — do not change this.
   All compile commands in this guide depend on this exact location.
3. After installation, the MSYS2 terminal may open automatically. Close it.

### 1.2 — Install the MinGW64 Compiler

Open **PowerShell** and run:

```powershell
C:\msys64\usr\bin\bash.exe -lc "pacman -S --noconfirm mingw-w64-x86_64-gcc mingw-w64-x86_64-make"
```

This installs `g++`, `gcc`, and `mingw32-make` under `C:\msys64\mingw64\bin\`.

### 1.3 — Verify

```powershell
C:\msys64\mingw64\bin\g++.exe --version
```

**Expected output:**
```
g++.exe (Rev13, Built by MSYS2 project) 15.2.0
```

---

## Step 2 — Install Git

1. Go to **[https://git-scm.com/download/win](https://git-scm.com/download/win)** and install with all default options.
2. **Verify:**
   ```powershell
   git --version
   ```
   **Expected:** `git version 2.x.x.windows.x`

---

## Step 3 — Install CMake

1. Go to **[https://cmake.org/download](https://cmake.org/download)** → download the **Windows x64 Installer** (`.msi`).
2. During install, **select "Add CMake to the system PATH for all users"**.
3. **Verify:**
   ```powershell
   cmake --version
   ```
   **Expected:** `cmake version 4.x.x`

---

## Step 4 — Download and Build Google Test

Google Test must be compiled from source. We install it at `C:\gtest` — **this exact path is required** by all compile commands in this project.

### 4.1 — Create the install directory

```powershell
mkdir C:\gtest
```

### 4.2 — Clone Google Test into it

```powershell
cd C:\gtest
git clone https://github.com/google/googletest.git .
```

> Note the trailing dot `.` — this clones directly into `C:\gtest`, not into a subfolder.

After cloning, `C:\gtest` should contain:
```
C:\gtest\
  googletest\        ← GTest source & headers
  googlemock\        ← GMock source & headers
  CMakeLists.txt
```

### 4.3 — Build GTest with CMake + MinGW

```powershell
cd C:\gtest
mkdir build
cd build
cmake -G "MinGW Makefiles" ..
C:\msys64\mingw64\bin\mingw32-make.exe
```

> ⏳ Takes about **1–3 minutes** to compile.

> ⚠️ If CMake says it cannot find the C compiler, run this first:
> ```powershell
> $env:PATH += ";C:\msys64\mingw64\bin"
> cmake -G "MinGW Makefiles" ..
> ```

### 4.4 — Verify the build

```powershell
Get-ChildItem C:\gtest\build\lib
```

You should see **exactly these 4 files**:
```
libgmock.a
libgmock_main.a
libgtest.a
libgtest_main.a
```

✅ If you see them — GTest is ready!

---

## Step 5 — Open the Project in VS Code

1. Open VS Code, then open the `kiwix-desktop` folder you cloned in the **Start Here** section.
2. Open the built-in terminal: **`Ctrl + `` ` ``**
3. Make sure the terminal is in the `kiwix-desktop` directory.

> 💡 Open **Antigravity** from the left Activity Bar in VS Code. You can ask it to run any command
> from this guide for you, or troubleshoot any errors you encounter.

---

## Step 6 — Compile `simple_test.cpp`

In the VS Code terminal (PowerShell), run this command from the **root of the project folder**:

```powershell
C:\msys64\mingw64\bin\g++.exe -std=c++17 `
  -I"C:\gtest\googletest\include" `
  -I"C:\gtest\googlemock\include" `
  -L"C:\gtest\build\lib" `
  "tests\simple_test.cpp" `
  -lgtest -lgtest_main -lgmock `
  -o test.exe
```

**What each flag means:**
| Flag | Meaning |
|---|---|
| `-std=c++17` | Use C++17 standard (matches the Kiwix project) |
| `-I"C:\gtest\googletest\include"` | Where to find `<gtest/gtest.h>` |
| `-I"C:\gtest\googlemock\include"` | Where to find `<gmock/gmock.h>` |
| `-L"C:\gtest\build\lib"` | Where the compiled `.a` libraries are |
| `-lgtest -lgtest_main -lgmock` | Link against GTest and GMock |
| `-o test.exe` | Name the output executable |

If successful: **no output** is printed, and `test.exe` appears in the project root.

> ⚠️ Got an error? Paste it into **Antigravity** and ask: *"Why does this g++ command fail?"*

---

## Step 7 — Set Up Runtime PATH (Required Every Session)

Before running `test.exe`, Windows needs to find the DLL runtime files from MSYS2.

**Run this in every new PowerShell session before running tests:**

```powershell
$env:PATH += ";C:\msys64\mingw64\bin;C:\gtest\build\bin;C:\gtest\build\lib"
```

> **Why?** `test.exe` is dynamically linked to `libstdc++-6.dll`, `libgcc_s_seh-1.dll`, etc.
> These live in `C:\msys64\mingw64\bin`. Without the PATH update, Windows can't find them
> and the `.exe` will crash silently.

### Make PATH Permanent (Optional but Recommended)

To avoid running the PATH command every time:
1. Press `Win + R` → type `sysdm.cpl` → Enter
2. **Advanced** tab → **Environment Variables**
3. Under **User variables**, select `Path` → **Edit**
4. Click **New** → add `C:\msys64\mingw64\bin`
5. Click **New** → add `C:\gtest\build\lib`
6. Click OK → **restart VS Code**

---

## Step 8 — Run the Tests ✅

```powershell
# Run all tests in test.exe:
.\test.exe

# Or run only the SimpleTest suite:
.\test.exe --gtest_filter=SimpleTest.SetupWorks
```

### Expected Output

```
Running main() from C:/gtest/googletest/src/gtest_main.cc
[==========] Running 1 test from 1 test suite.
[----------] Global test environment set-up.
[----------] 1 test from SimpleTest
[ RUN      ] SimpleTest.SetupWorks
[       OK ] SimpleTest.SetupWorks (0 ms)
[----------] 1 test from SimpleTest (0 ms total)

[----------] Global test environment tear-down
[==========] 1 test from 1 test suite ran. (0 ms total)
[  PASSED  ] 1 test.
```

🎉 **If you see `[  PASSED  ] 1 test.` — your environment is fully working!**

---

## Quick Reference (Daily Workflow After Setup)

```powershell
# Step 1: Set PATH (every new terminal session)
$env:PATH += ";C:\msys64\mingw64\bin;C:\gtest\build\bin;C:\gtest\build\lib"

# Step 2: Compile
C:\msys64\mingw64\bin\g++.exe -std=c++17 -I"C:\gtest\googletest\include" -I"C:\gtest\googlemock\include" -L"C:\gtest\build\lib" "tests\simple_test.cpp" -lgtest -lgtest_main -lgmock -o test.exe

# Step 3: Run
.\test.exe
```

---

## Troubleshooting

| Error | Cause | Fix |
|---|---|---|
| `g++ : The term 'g++' is not recognized` | g++ not in PATH | Use full path: `C:\msys64\mingw64\bin\g++.exe` |
| `libgtest.a: No such file or directory` | GTest not built | Redo Step 4 |
| `test.exe` crashes instantly (no output) | DLL not found | Run the PATH command in Step 7 |
| `CMake Error: Could not find CMAKE_C_COMPILER` | gcc not in PATH during cmake | Add `$env:PATH += ";C:\msys64\mingw64\bin"` before running cmake |
| Any other error | — | Paste into **Antigravity** for diagnosis |

---

## Using Antigravity to Help You

**Antigravity** is the AI coding assistant built into VS Code. It knows this project's structure,
the test files, and the exact environment setup.

**Useful prompts:**
- *"Help me install MSYS2 and verify g++ is working"*
- *"Compile simple_test.cpp for me and run it"*
- *"I got this error: [paste error]. What do I do?"*
- *"Run all tests in test.exe and show me the output"*
- *"Explain what test_fuzzing_demo.cpp does"*

---

*Last updated: April 2026 | Verified: Windows 11, GTest 1.17.0, g++ 15.2.0, CMake 4.3.0*
