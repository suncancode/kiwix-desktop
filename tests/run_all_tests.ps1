# =============================================================================
# CSCI926 - Kiwix Desktop Testing - Build & Run Script
# File: run_all_tests.ps1
# Usage: .\run_all_tests.ps1
# =============================================================================

$GXX = "C:\msys64\mingw64\bin\g++.exe"
$GTEST_INC = "C:\gtest\googletest\include"
$GMOCK_INC = "C:\gtest\googlemock\include"
$GTEST_LIB = "C:\gtest\build\lib"
$FLAGS = "-std=c++17 -I`"$GTEST_INC`" -I`"$GMOCK_INC`" -L`"$GTEST_LIB`""
$LIBS = "-lgtest -lgtest_main -lgmock"

# Set PATH for runtime DLLs
$env:PATH += ";C:\msys64\mingw64\bin;C:\gtest\build\bin;C:\gtest\build\lib"

$TestFiles = @(
    @{ src = "tests\test_port_url_settings.cpp"; exe = "test_port_url.exe"; desc = "Port/URL/Settings Logic" },
    @{ src = "tests\test_library_filter_sort.cpp"; exe = "test_library.exe"; desc = "Library Filter & Sort" },
    @{ src = "tests\test_fuzz_extended.cpp"; exe = "test_fuzz.exe"; desc = "Fuzz/Stress Tests" }
)

$totalPassed = 0
$totalFailed = 0
$totalTests  = 0

Write-Host ""
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host " CSCI926 Kiwix Desktop Test Suite" -ForegroundColor Cyan
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host ""

foreach ($t in $TestFiles) {
    Write-Host "[ COMPILE ] $($t.desc)" -ForegroundColor Yellow
    $cmd = "$GXX $FLAGS `"$($t.src)`" $LIBS -o $($t.exe)"
    Invoke-Expression $cmd
    if ($LASTEXITCODE -ne 0) {
        Write-Host "  FAILED to compile $($t.src)" -ForegroundColor Red
        continue
    }
    Write-Host "  OK - compiled to $($t.exe)" -ForegroundColor Green

    Write-Host "[ RUN     ] $($t.desc)" -ForegroundColor Yellow
    $output = & ".\$($t.exe)" 2>&1
    $output | ForEach-Object { Write-Host "  $_" }

    # Parse result
    $passedLine = $output | Select-String "\[  PASSED  \] (\d+) test"
    $failedLine = $output | Select-String "\[  FAILED  \] (\d+) test"
    $totalLine  = $output | Select-String "Running (\d+) test"

    if ($passedLine) {
        $passed = [int]$passedLine.Matches[0].Groups[1].Value
        $totalPassed += $passed
    }
    if ($failedLine) {
        $failed = [int]$failedLine.Matches[0].Groups[1].Value
        $totalFailed += $failed
    }
    if ($totalLine) {
        $total = [int]$totalLine.Matches[0].Groups[1].Value
        $totalTests += $total
    }
    Write-Host ""
}

Write-Host "============================================================" -ForegroundColor Cyan
Write-Host " SUMMARY" -ForegroundColor Cyan
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host " Total tests run : $totalTests"
Write-Host " Passed          : $totalPassed" -ForegroundColor Green
if ($totalFailed -gt 0) {
    Write-Host " Failed          : $totalFailed" -ForegroundColor Red
} else {
    Write-Host " Failed          : 0" -ForegroundColor Green
}
Write-Host "============================================================" -ForegroundColor Cyan
