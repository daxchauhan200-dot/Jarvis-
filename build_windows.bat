@echo off
echo Building JARVIS C++ Assistant (Windows)...
g++ -std=c++17 -O2 ^
    main.cpp ^
    gemini_client.cpp ^
    bluetooth_bridge.cpp ^
    memory_manager.cpp ^
    -lws2_32 -o jarvis_assistant.exe
if %ERRORLEVEL% EQU 0 (
    echo Build complete! Run: jarvis_assistant.exe
) else (
    echo Build failed. Make sure MinGW g++ is installed and in PATH.
)
pause
