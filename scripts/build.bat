@echo off
setlocal enabledelayedexpansion

echo ========================================
echo  Asset Inspector Build Script
echo ========================================
echo.

REM Ellenőrizzük, hogy CMake elérhető
where cmake >nul 2>nul
if %errorlevel% neq 0 (
    echo ERROR: CMake not found in PATH!
    echo Please install CMake and add it to your PATH.
    exit /b 1
)

REM Ellenőrizzük, hogy MSBuild elérhető
where msbuild >nul 2>nul
if %errorlevel% neq 0 (
    echo ERROR: MSBuild not found in PATH!
    echo Please open Developer Command Prompt for Visual Studio.
    exit /b 1
)

echo [1/4] Creating build directories...
mkdir build 2>nul
mkdir bin 2>nul
mkdir output 2>nul
mkdir metadata 2>nul

echo [2/4] Building C++ Core...
cd build
cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
if %errorlevel% neq 0 (
    echo ERROR: CMake configuration failed!
    cd ..
    exit /b 1
)

cmake --build . --config Release --parallel
if %errorlevel% neq 0 (
    echo ERROR: C++ build failed!
    cd ..
    exit /b 1
)
cd ..

echo [3/4] Building C# UI...
cd src\UI
dotnet restore
if %errorlevel% neq 0 (
    echo ERROR: dotnet restore failed!
    cd ..\..
    exit /b 1
)

dotnet build -c Release --no-restore
if %errorlevel% neq 0 (
    echo ERROR: C# build failed!
    cd ..\..
    exit /b 1
)
cd ..\..

echo [4/4] Copying binaries...
xcopy /Y /E build\bin\Release\*.dll bin\ 2>nul
xcopy /Y src\UI\bin\Release\net472\*.exe bin\ 2>nul
xcopy /Y src\UI\bin\Release\net472\*.dll bin\ 2>nul

echo.
echo ========================================
echo  Build completed successfully!
echo  Executable: bin\AssetInspector.exe
echo ========================================
pause