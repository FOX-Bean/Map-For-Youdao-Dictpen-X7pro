@echo off
setlocal
chcp 65001 >nul

set "SRC=%~dp0"
set "SRC=%SRC:~0,-1%"
for %%I in ("%SRC%") do set "NAME=%%~nxI"

set "WSL_DIR=/home/scy/work/%NAME%"

echo =========================================
echo Project: %NAME%
echo =========================================

if not exist "%SRC%\jsapi" (
    echo [ERROR] Cannot find jsapi in %SRC%
    pause
    exit /b 1
)

set "FILES=jsapi buildf.sh ui"
if exist "%SRC%\aarch64--glibc--stable-2022.08-1.tar.bz2" set "FILES=%FILES% aarch64--glibc--stable-2022.08-1.tar.bz2"
if exist "%SRC%\pnpm-lock.yaml" set "FILES=%FILES% pnpm-lock.yaml"
if exist "%SRC%\pnpm-workspace.yaml" set "FILES=%FILES% pnpm-workspace.yaml"

echo [1/2] Cleaning and copying to WSL...
pushd "%SRC%"
tar -cf - --exclude=node_modules --exclude=jsapi/build --exclude=jsapi/toolchains --exclude=.git %FILES% | wsl bash -c "mkdir -p '%WSL_DIR%'; [ -e '%WSL_DIR%/jsapi' ] && rm -rf '%WSL_DIR%/jsapi'; [ -e '%WSL_DIR%/ui' ] && rm -rf '%WSL_DIR%/ui'; tar -xf - -C '%WSL_DIR%'"
set "RC=%ERRORLEVEL%"
popd

if not "%RC%"=="0" (
    echo [ERROR] Copy failed.
    pause
    exit /b 1
)
echo Copy completed.

echo [2/2] Running buildf.sh...
wsl bash -c "cd '%WSL_DIR%' && bash buildf.sh"
if errorlevel 1 (
    echo [ERROR] Build failed.
    pause
    exit /b 1
)

echo All tasks completed successfully.
endlocal
pause