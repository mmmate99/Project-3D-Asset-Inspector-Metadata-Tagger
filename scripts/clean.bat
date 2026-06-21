@echo off
echo Cleaning build artifacts...

REM C++ build artifacts
if exist build (
    echo Removing build directory...
    rmdir /s /q build
)

REM C# build artifacts
if exist src\UI\bin (
    echo Removing UI bin directory...
    rmdir /s /q src\UI\bin
)

if exist src\UI\obj (
    echo Removing UI obj directory...
    rmdir /s /q src\UI\obj
)

REM Output directories
if exist bin (
    echo Removing bin directory...
    rmdir /s /q bin
)

if exist output (
    echo Removing output directory...
    rmdir /s /q output
)

if exist metadata (
    echo Removing metadata directory...
    rmdir /s /q metadata
)

if exist dependencies (
    echo Removing dependencies directory...
    rmdir /s /q dependencies
)

echo Clean completed!
pause