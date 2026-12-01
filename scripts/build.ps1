$ErrorActionPreference = 'Stop'

# Prefer the user's MSYS2 UCRT64 compiler when installed; otherwise use PATH.
$preferredCompiler = 'C:\msys64\ucrt64\bin\g++.exe'
if (Test-Path $preferredCompiler) {
    $compiler = $preferredCompiler
} else {
    $compiler = (Get-Command g++ -ErrorAction Stop).Source
}

$sources = @(Get-ChildItem -Path .\src -Filter *.cpp | Select-Object -ExpandProperty FullName)
if ($sources.Count -eq 0) { throw 'No C++ source files found in .\src' }

Write-Host "Using compiler: $compiler"
Write-Host 'Required dependency: libsodium (MSYS2: mingw-w64-ucrt-x86_64-libsodium)'
& $compiler -std=c++17 -Wall -Wextra -pedantic -Iinclude $sources -lsodium -o BankCore.exe
if ($LASTEXITCODE -ne 0) { throw 'BANKCORE compilation failed.' }
Write-Host 'BANKCORE build successful: BankCore.exe'
