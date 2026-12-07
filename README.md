# University Management System — C++17, Windows and macOS

This is a C++ desktop-hosted web GUI: the interface opens in the default browser, while **all student operations and storage run in the C++ application**. It does not require Qt, CMake, Homebrew, Node.js, Python, a database server, or an internet connection.

## Windows

Double-click `build_windows.bat` **if a C++ compiler is already installed** (MinGW g++ or Visual Studio's `cl` in a Developer Command Prompt). Alternatively compile with:

`g++ -std=c++17 -O2 main.cpp -o UniversityManagementSystem.exe -lws2_32`

Then double-click `UniversityManagementSystem.exe` (once built). The app launches your browser at `http://127.0.0.1:8765`. Keep the console window open while using it.

**Important:** A Windows `.exe` is not included because a Windows compiler is not available in the authoring environment. A Windows user without a compiler needs a Windows-built `.exe` from your team. Compile once on a Windows computer, then include that `.exe` for the TA; no additional runtime libraries are needed beyond standard Windows system libraries.

## macOS

Open Terminal in this folder and run:

`clang++ -std=c++17 -O2 main.cpp -o UniversityManagementSystem`

`./UniversityManagementSystem`

Or double-click `build_mac.command` (you may need `chmod +x build_mac.command`). Apple Command Line Tools (`clang++`) must be installed to compile; they are not needed to run an already-compiled executable for the same Mac architecture. No Homebrew or Qt required.

## Features

- Parent abstract `Student` class, with `Undergraduate`, `MSStudent`, `PhDStudent` inheriting **directly** from it (single inheritance).
- Add students, with first/last name, ID, phone, address, student type.
- View all available courses and per-student registered courses.
- Register courses and display student first/last name, ID, and registered courses.
- Record A/B/C/D/F grades, display individual course grades and simple unweighted GPA (A=4, B=3, C=2, D=1, F=0; ungraded courses excluded).
- MS/PhD project registration; PhD-only dissertation registration.
- Automatic persistence to `students.db` in the working directory.

## Notes

- Use `http://127.0.0.1:8765` if the browser does not open automatically.
- Only one instance can use port 8765 at a time.
- Data stays on the computer, and the server listens only on loopback (not exposed to the network).
- This is a course demonstration, not a production university information system. No login/authentication is implemented.
- The course catalog is defined in `main.cpp` and can be edited there.
- Run the program from its project directory so `students.db` is created there.

## Suggested team division

Teammate A: `Student` hierarchy, GPA, registration rules, persistence.
Teammate B: HTML GUI generation, forms, HTTP request handling, tests and documentation.

## Submission

Submit `main.cpp`, build scripts, and README. For a **no-compiler Windows handoff**, additionally include a Windows-built `UniversityManagementSystem.exe`. For a no-compiler Mac handoff, include a Mac-built executable matching the TA's architecture.
