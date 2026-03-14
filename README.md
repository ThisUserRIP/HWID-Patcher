# Unity IL2CPP HWID Patcher

A lightweight C++ library for spoofing `SystemInfo.deviceUniqueIdentifier` in Unity-based games (IL2CPP). 

### 🧩 Key Features
* **Module Awareness**: Waits for `GameAssembly.dll` to load before attempting any hooks.
* **Persistent Identification**: Generates a 32-character random HWID and saves it to `hwid_patch.cfg`.
* **MinHook Integration**: Uses the MinHook library for stable function redirection.
* **Auto-Cleanup**: Automatically removes hooks 7 seconds after initialization to reduce detection footprint.

### 🛠 Build Instructions (Visual Studio)
1. **Project Type**: Create a **Dynamic Library (.dll)** project.
2. **Architecture**: Set to **x64** (most Unity games are 64-bit).
3. **Dependencies**: 
   * Include the [MinHook](https://github.com/TsudaKageyu/minhook) headers and library.
   * Add `shlwapi.lib` to Linker -> Input -> Additional Dependencies.
4. **Build**: Select **Release | x64** and build (`Ctrl+Shift+B`).

### 📂 Files Generated
* `hwid_patch.cfg` — Stores your spoofed ID.
* `hwid_patcher.log` — Initialization logs and error reporting.

### ⚠️ Disclaimer
This project is for educational purposes only. Use it at your own risk.