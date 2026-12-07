#!/bin/bash
cd "$(dirname "$0")" || exit 1
if ! command -v clang++ >/dev/null 2>&1; then
  echo 'Apple Command Line Tools are required to compile. Run: xcode-select --install'
  read -r -p 'Press Enter to close...'
  exit 1
fi
clang++ -std=c++17 -O2 -Wall -Wextra main.cpp -o UniversityManagementSystem && ./UniversityManagementSystem
