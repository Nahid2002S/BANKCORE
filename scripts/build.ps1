$ErrorActionPreference = 'Stop'

$compiler = (Get-Command g++ -ErrorAction Stop).Source
$sources = @(Get-ChildItem -Path .\src -Filter *.cpp | Select-Object -ExpandProperty FullName)
if ($sources.Count -eq 0) { throw 'No C++ source files found in .\src' }

& $compiler -std=c++17 -Wall -Wextra -pedantic -Iinclude $sources -o BankCore.exe
if ($LASTEXITCODE -ne 0) { throw 'BANKCORE compilation failed.' }
Write-Host 'BANKCORE build successful: BankCore.exe'
