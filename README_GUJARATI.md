# JARVIS C++ + HTML + Bluetooth Assistant (All-in-One Folder)

Aa project ma **badhij files ek j main folder ma che** — andar koi alag subfolder nathi.

## 1. Gemini API Key kya nakhvi?
- `config.json` kholo ane `"gemini_api_key": "YOUR_GEMINI_API_KEY_HERE"` ni jagya e tamari [Google AI Studio](https://aistudio.google.com/apikey) ni real API key paste karo.
- Athva program chalu karya pachi browser ma `http://localhost:8080` kholi ne **⚙️ Settings / API Key** button thi pan key save kari shako cho.

## 2. Bluetooth Setup
- Windows: Bluetooth dongle lagavi phone pair karo, Device Manager mathi COM port (e.g. `COM5`) `config.json` ma `"windows_com_port"` ma nakho.
- Linux: `sudo rfcomm bind 0 AA:BB:CC:DD:EE:FF 1` ane `config.json` ma `"/dev/rfcomm0"` rakho.

## 3. Run karvani rit
- **Windows:** `build_windows.bat` run karo -> pachi `jarvis_assistant.exe`
- **Linux:** `chmod +x build_linux.sh && ./build_linux.sh && ./jarvis_assistant`
- Browser ma kholo: **http://localhost:8080**

## Files List (Ek j Folder ma)
- `config.json` — API Key, Bluetooth ane Profile settings
- `main.cpp` — C++ HTTP server (port 8080)
- `gemini_client.hpp` / `gemini_client.cpp` — Gemini API integration
- `bluetooth_bridge.hpp` / `bluetooth_bridge.cpp` — PC ↔ Phone Bluetooth bridge
- `memory_manager.hpp` / `memory_manager.cpp` — JARVIS memory ane habits
- `index.html` — Live Voice + Text chat frontend
- `BluetoothBridgeService.java` — Android side Bluetooth listener starter code
- `build_windows.bat` / `build_linux.sh` / `CMakeLists.txt` — Build files
