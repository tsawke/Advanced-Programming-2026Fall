param([string]$Compiler = "C:/msys64/ucrt64/bin/g++.exe")

$ErrorActionPreference = "Stop"
$env:PATH = "$(Split-Path -Parent $Compiler);$env:PATH"

foreach ($lab in @("Lab04", "Lab05", "Lab06")) {
    $directory = Join-Path $PSScriptRoot $lab
    $bin = Join-Path $directory "bin"
    New-Item -ItemType Directory -Path $bin -Force | Out-Null
    foreach ($source in Get-ChildItem -LiteralPath $directory -Filter "*.cpp") {
        & $Compiler -std=c++11 -g -static $source.FullName -o (Join-Path $bin ($source.BaseName + ".exe"))
        if ($LASTEXITCODE -ne 0) { throw "Compilation failed: $($source.FullName)" }
    }
}
