$ErrorActionPreference = 'Stop'

# Adjust these two paths if Qt/MinGW were installed elsewhere.
$QtRoot = 'C:\Qt\6.12.1\mingw_64'
$MinGWRoot = 'C:\Qt\Tools\mingw1510_64'

$Gxx = Join-Path $MinGWRoot 'bin\g++.exe'
$Make = Join-Path $MinGWRoot 'bin\mingw32-make.exe'
$QtConfig = Join-Path $QtRoot 'lib\cmake\Qt6\Qt6Config.cmake'
$QtBin = Join-Path $QtRoot 'bin'

foreach ($required in @($Gxx, $Make, $QtConfig)) {
    if (-not (Test-Path $required)) {
        throw "Required Qt/MinGW component was not found: $required`nEdit QtRoot and MinGWRoot at the top of build_mingw.ps1."
    }
}

$env:Path = "$($MinGWRoot)\bin;$QtBin;$env:Path"

Write-Host 'Checking MinGW compiler...' -ForegroundColor Cyan
& $Gxx --version
if ($LASTEXITCODE -ne 0) { throw 'g++ failed.' }

$buildDir = Join-Path $PSScriptRoot 'build-mingw'
if (Test-Path $buildDir) {
    Remove-Item -Recurse -Force $buildDir
}

Write-Host 'Configuring graphical Project War with Qt 6...' -ForegroundColor Cyan
& cmake -S $PSScriptRoot -B $buildDir -G 'MinGW Makefiles' `
    "-DCMAKE_CXX_COMPILER=$Gxx" `
    "-DCMAKE_MAKE_PROGRAM=$Make" `
    "-DQt6_DIR=$(Split-Path $QtConfig -Parent)"
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }

Write-Host 'Building Project War...' -ForegroundColor Cyan
& cmake --build $buildDir --parallel
if ($LASTEXITCODE -ne 0) { throw 'Project War build failed.' }

$exe = Join-Path $buildDir 'project_war_cpp.exe'
if (-not (Test-Path $exe)) { throw "Expected executable was not created: $exe" }

# Copy the Qt runtime dependencies so the EXE can also be started from Explorer.
$windeployqt = Join-Path $QtBin 'windeployqt.exe'
if (Test-Path $windeployqt) {
    Write-Host 'Deploying Qt runtime DLLs...' -ForegroundColor Cyan
    & $windeployqt --compiler-runtime $exe
    if ($LASTEXITCODE -ne 0) {
        Write-Warning 'windeployqt returned an error. The application may still run from this PowerShell because PATH includes Qt.'
    }
}
else {
    Write-Warning 'windeployqt.exe was not found. Launch the app from a PowerShell where Qt/bin is in PATH.'
}

Write-Host "`nBuild completed: $exe" -ForegroundColor Green
Write-Host 'Run it with: .\build-mingw\project_war_cpp.exe'
