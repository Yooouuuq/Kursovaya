@echo off
echo Compiling kursov.cpp...
g++ -std=c++17 -Wall -Wextra -pedantic kursov.cpp -o clinic_app.exe

if %errorlevel% neq 0 (
    echo Build failed!
    pause
    exit /b %errorlevel%
)

echo Build successful: clinic_app.exe
pause
