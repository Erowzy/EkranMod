@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
zig rc /c 65001 app.rc build/app.res || exit /b 1
zig c++ -target x86_64-windows-gnu -std=c++17 -Os -DUNICODE -D_UNICODE -DNOMINMAX -isystem third_party/adlx -municode -Wl,--subsystem,windows -s src/main.cpp src/display.cpp src/data.cpp src/system.cpp build/app.res -lgdiplus -lgdi32 -luser32 -lwinhttp -lbcrypt -lversion -lshell32 -o build/EkranModu.exe || exit /b 1
echo build\EkranModu.exe
