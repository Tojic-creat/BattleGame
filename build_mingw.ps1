$ErrorActionPreference = 'Stop'

# Paths match the Qt/MinGW installation used for this project.
$QtRoot = 'C:/Qt/6.12.1/mingw_64'
$MinGWRoot = 'C:/Qt/Tools/mingw1510_64'
$ProjectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$BuildDir = Join-Path $ProjectRoot 'build'

$Gpp = Join-Path $MinGWRoot 'bin/g++.exe'
$Make = Join-Path $MinGWRoot 'bin/mingw32-make.exe'
$WindeployQt = Join-Path $QtRoot 'bin/windeployqt.exe'

foreach ($requiredPath in @($QtRoot, $MinGWRoot, $Gpp, $Make)) {
    if (-not (Test-Path $requiredPath)) {
        throw "Не найден путь: $requiredPath. Проверьте QtRoot и MinGWRoot в build_mingw.ps1."
    }
}

$env:Path = "$(Join-Path $MinGWRoot 'bin');$(Join-Path $QtRoot 'bin');$env:Path"
$env:CMAKE_PREFIX_PATH = $QtRoot

Write-Host '=== Configure Project War (Qt 6 + MinGW) ===' -ForegroundColor Cyan
cmake -S $ProjectRoot -B $BuildDir -G 'MinGW Makefiles' `
    "-DCMAKE_CXX_COMPILER=$Gpp" `
    "-DCMAKE_MAKE_PROGRAM=$Make" `
    "-DCMAKE_PREFIX_PATH=$QtRoot" `
    -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw 'Ошибка конфигурации CMake.' }

Write-Host '=== Build Project War ===' -ForegroundColor Cyan
cmake --build $BuildDir --parallel 4
if ($LASTEXITCODE -ne 0) { throw 'Ошибка компиляции Project War.' }

$Executable = Join-Path $BuildDir 'project_war_cpp.exe'
if (Test-Path $WindeployQt) {
    Write-Host '=== Deploy Qt runtime libraries ===' -ForegroundColor Cyan
    & $WindeployQt $Executable
    if ($LASTEXITCODE -ne 0) { throw 'Ошибка windeployqt.' }
} else {
    Write-Warning "windeployqt.exe не найден: $WindeployQt. Для запуска могут понадобиться Qt DLL в PATH."
}

Write-Host "Сборка завершена. Исполняемый файл: $Executable" -ForegroundColor Green
