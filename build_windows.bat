@echo off
cd /d "%~dp0"
where g++ >nul 2>nul
if %errorlevel%==0 (
  g++ -std=c++17 -O2 main.cpp -o UniversityManagementSystem.exe -lws2_32
) else (
  where cl >nul 2>nul
  if %errorlevel%==0 (
    cl /nologo /EHsc /std:c++17 /O2 main.cpp /Fe:UniversityManagementSystem.exe ws2_32.lib
  ) else (
    echo No C++ compiler detected. Install Visual Studio C++ Build Tools or use a precompiled Windows executable.
    pause
    exit /b 1
  )
)
if errorlevel 1 (pause & exit /b 1)
UniversityManagementSystem.exe
pause
