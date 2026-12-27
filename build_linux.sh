#!/usr/bin/env bash
set -e
echo "Building JARVIS C++ Assistant (Linux)..."
g++ -std=c++17 -O2 -pthread \
    main.cpp \
    gemini_client.cpp \
    bluetooth_bridge.cpp \
    memory_manager.cpp \
    -o jarvis_assistant
echo "Build complete! Run with: ./jarvis_assistant"
