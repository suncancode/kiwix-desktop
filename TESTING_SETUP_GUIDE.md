# Kiwix Desktop Testing Setup Guide

This guide provides a step-by-step walkthrough to set up the environment, compile, and run the C++ test cases for the Kiwix Desktop project on a Windows machine.

## 1. Prerequisites

You must have the following tools installed on your Windows machine:
- **MSYS2 (MinGW64)**: Provides the `g++` compiler and necessary C++ standard libraries for Windows. 
- **Qt Framework (Qt5 or Qt6)**: The GUI framework used by Kiwix. Required because the unit tests interact with Kiwix source code that heavily relies on Qt classes (like `QString` or `QDir`).
- **CMake**: Required to build the Google Test framework.
- **Git**: To clone the Google Test repository.

### Installing MSYS2 & MinGW64
1. Download MSYS2 from [msys2.org](https://www.msys2.org/) and run the installer.
2. Open the **MSYS2 MinGW 64-bit** terminal (from your Start menu).
3. Run the following command to install the GCC compiler and Make tools:
   ```bash
   pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-make
   ```

## 2. Setting up Google Test (GTest)

The tests use Google Test (and Google Mock) as the testing framework.

1. Open a terminal (CMD or PowerShell) and navigate to a folder where you want to install GTest (e.g., `C:\gtest`).
2. Clone the Google Test repository:
   ```cmd
   git clone https://github.com/google/googletest.git
   cd googletest
   ```
3. Create a build directory and use CMake to compile it:
   ```cmd
   mkdir build
   cd build
   cmake -G "MinGW Makefiles" ..
   mingw32-make
   ```
   *(Note: This compiles the `.a` library files inside the `build/lib` folder.)*

## 3. Building the Test Executable

To compile tests (like `test_contentmanager.cpp`) into a runnable executable (`test.exe`), you use the `g++` compiler.

1. Open **Command Prompt (CMD)** or **PowerShell** and navigate to your `kiwix-desktop` project folder.
2. Run the following command. **Make sure to adjust the paths** if your MinGW or GTest installations are in different locations!

```powershell
g++ -std=c++17 -I"C:\gtest\googletest\include" -I"C:\gtest\googlemock\include" -L"C:\gtest\build\lib" "tests\test_contentmanager.cpp" -lgtest -lgtest_main -lgmock -o test.exe
```
**Explanation of flags:**
- `-std=c++17`: Compiles using the C++17 standard (matching Kiwix).
- `-I"..."`: Tells the compiler where to find the GTest and GMock header files.
- `-L"..."`: Tells the compiler where the compiled GTest library files are.
- `-lgtest -lgtest_main -lgmock`: Links the executable against Google Test and Google Mock.
- `-o test.exe`: Names the output executable file.

*(Note on Qt: Once you start testing real Kiwix functions and include headers like `contentmanager.h`, you will also need to add `-I` flags pointing to your Qt `include` folders and `-l` flags for Qt libraries like `-lQt5Core`, otherwise the compiler will fail).*

## 4. Setting up the Execution Environment

Because `test.exe` relies on dynamic link libraries (DLLs) from MinGW (like `libstdc++-6.dll`) and soon from Qt (like `Qt5Core.dll`), Windows needs to know where these DLLs are located *before* you can run the test executable.

You must add the compiler's `bin` directory (and your Qt `bin` directory) to your system's `PATH`.

### Option A: Temporary PATH Update (Current Session Only)
**If using PowerShell:**
```powershell
$env:PATH += ";C:\msys64\mingw64\bin;C:\gtest\build\bin;C:\gtest\build\lib"
```
**If using Command Prompt (CMD):**
```cmd
set PATH=%PATH%;C:\msys64\mingw64\bin;C:\gtest\build\bin;C:\gtest\build\lib
```

### Option B: Permanent PATH Update (Recommended)
1. Press `Win + R`, type `sysdm.cpl`, and hit Enter.
2. Go to the **Advanced** tab -> **Environment Variables**.
3. Under **User variables**, select `Path` and click **Edit**.
4. Click **New** and add `C:\msys64\mingw64\bin`.
5. Click **New** again and add `C:\gtest\build\bin` and `C:\gtest\build\lib`.
6. Click **OK** to save. *(You will need to restart your terminal/VSCode for this to take effect).*

## 5. Running the Tests

Once the executable is built and your `PATH` is correctly configured so the DLLs are found, executing the tests is very simple!

Open your terminal in the `kiwix-desktop` directory and run:

**Run all tests:**
```cmd
test.exe
```

**Run a specific test case:**
```cmd
test.exe --gtest_filter=SimpleTest.SetupWorks
```
