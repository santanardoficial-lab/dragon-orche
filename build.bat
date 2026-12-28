@echo off
python fetch_samples.py || exit /b 1
cmake -B build -A x64 || exit /b 1
cmake --build build --config Release --parallel || exit /b 1
where iscc >nul 2>nul && iscc installer.iss
pause
