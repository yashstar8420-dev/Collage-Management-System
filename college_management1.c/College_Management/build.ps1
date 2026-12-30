param(
    [string]$Database = 'Local',
    [string]$Compiler = 'C:\msys64\ucrt64\bin\gcc.exe'
)

$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

$BuildDir = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Force $BuildDir | Out-Null

if (!(Test-Path $Compiler)) {
    Write-Host "GCC not found: $Compiler" -ForegroundColor Red
    exit 1
}

$Makefile = Get-Content .\Makefile -Raw
$Match = [regex]::Match(
    $Makefile,
    '(?ms)^SOURCES\s*=\s*(.*?)(?=^HEADERS\s*=)'
)

if (!$Match.Success) {
    Write-Host "Could not find SOURCES in Makefile." -ForegroundColor Red
    exit 1
}

$Sources = ($Match.Groups[1].Value -replace '\\', ' ') -split '\s+' |
    Where-Object { $_ -match '\.c$' }

foreach ($Source in $Sources) {
    if (!(Test-Path $Source)) {
        Write-Host "Missing source: $Source" -ForegroundColor Red
        exit 1
    }
}

$Output = Join-Path $BuildDir 'college_local.exe'

if (Test-Path $Output) {
    Remove-Item $Output -Force
}

$Arguments = @(
    '-O2',
    '-g',
    '-std=c11',
    '-Wall',
    '-Wextra',
    '-Iinclude',
    '-Isrc',
    '-Itests',
    '-DCMS_DYNAMIC_SQLITE'
) + $Sources + @(
    '-o', $Output,
    '-lm'
)

Write-Host "Building College Management System..." -ForegroundColor Cyan

& $Compiler @Arguments 2>&1 |
    Tee-Object -FilePath (Join-Path $BuildDir 'build-errors.txt')

if ($LASTEXITCODE -ne 0) {
    Write-Host "BUILD FAILED" -ForegroundColor Red
    exit $LASTEXITCODE
}

Write-Host "BUILD SUCCESSFUL!" -ForegroundColor Green
Write-Host "Executable: $Output"
