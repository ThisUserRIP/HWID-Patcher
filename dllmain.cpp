#include <Windows.h>
#include <string>
#include <fstream>
#include <random>
#include <vector>
#include <sstream>
#include <iomanip>
#include <Shlwapi.h>
#include "minhook/include/MinHook.h"

#pragma comment(lib, "shlwapi.lib")

struct Il2CppString;
typedef Il2CppString* (*il2cpp_string_new_t)(const char*);
typedef void* (*il2cpp_resolve_icall_t)(const char*);
typedef Il2CppString* (*tGetDeviceUniqueIdentifier)();

static il2cpp_string_new_t il2cpp_string_new;
static il2cpp_resolve_icall_t il2cpp_resolve_icall;
static tGetDeviceUniqueIdentifier originalGetDeviceId = nullptr;
static Il2CppString* ourGeneratedHwidString = nullptr;
static void* targetFunc = nullptr;
static bool hookApplied = false;

std::string dllDirectory;
std::string hwidValue;

void LogMessage(const std::string& message) {
    std::ofstream logFile(dllDirectory + "\\hwid_patcher.log", std::ios::app);
    if (logFile.is_open()) {
        logFile << "[" << __TIME__ << "] " << message << std::endl;
        logFile.close();
    }
}

Il2CppString* GetDeviceIdPatch() {
    return ourGeneratedHwidString;
}

std::string GenerateRandomHWID(size_t length) {
    std::vector<uint8_t> bytes(length / 2);
    std::random_device rd;
    std::uniform_int_distribution<uint16_t> dist(0, 255);
    for (auto& byte : bytes) byte = static_cast<uint8_t>(dist(rd));
    
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (const auto& byte : bytes) oss << std::setw(2) << static_cast<int>(byte);
    
    return oss.str();
}

void InitIl2Cpp() {
    HMODULE il2cppModule = GetModuleHandleA("GameAssembly.dll");
    if (!il2cppModule) return;
    
    il2cpp_string_new = (il2cpp_string_new_t)GetProcAddress(il2cppModule, "il2cpp_string_new");
    il2cpp_resolve_icall = (il2cpp_resolve_icall_t)GetProcAddress(il2cppModule, "il2cpp_resolve_icall");

    if (!il2cpp_string_new || !il2cpp_resolve_icall) LogMessage("Failed to resolve Il2Cpp");    
}

void SSMessage(const std::string& hwid) {
    std::string message = "HWID Patch succesfully!\n\n"
        "new HWID: " + hwid + "\n\n"
        "logs and cfg saved to:\n" + dllDirectory;

    MessageBoxA(nullptr, message.c_str(), "HWID Patch", MB_OK | MB_ICONINFORMATION);
}

void UnhookE() {
    if (hookApplied && targetFunc) {
        MH_DisableHook(targetFunc);
        MH_RemoveHook(targetFunc);
    }
    MH_Uninitialize();
}

void FHFunction() {
    const char* icallNames[] = {
        "UnityEngine.SystemInfo::GetDeviceUniqueIdentifier",
        "UnityEngine.SystemInfo::get_deviceUniqueIdentifier",
        "get_deviceUniqueIdentifier",
        "SystemInfo::GetDeviceUniqueIdentifier"
    };

    for (const char* name : icallNames) {
        targetFunc = il2cpp_resolve_icall(name);
        if (targetFunc) break;     
    }

    if (!targetFunc) return;  

    if (MH_Initialize() == MH_OK) {
        if (MH_CreateHook(targetFunc, GetDeviceIdPatch,
            reinterpret_cast<void**>(&originalGetDeviceId)) == MH_OK) {
            if (MH_EnableHook(targetFunc) == MH_OK) {
                hookApplied = true;
                SSMessage(hwidValue);
                return;
            }
        }
    }
}

void InitPatch() {
    char dllPath[MAX_PATH];
    GetModuleFileNameA(GetModuleHandleA(nullptr), dllPath, MAX_PATH);
    PathRemoveFileSpecA(dllPath);
    dllDirectory = dllPath;

    std::string configPath = dllDirectory + "\\hwid_patch.cfg";

    std::ifstream inFile(configPath);
    if (inFile.good()) {
        std::getline(inFile, hwidValue);
        inFile.close();
    }

    if (hwidValue.empty() || hwidValue.length() != 32) {
        hwidValue = GenerateRandomHWID(32);

        std::ofstream outFile(configPath);
        if (outFile.good()) {
            outFile << hwidValue;
            outFile.close();
        }
        else LogMessage("error save configuration");      
    }

    InitIl2Cpp();

    if (il2cpp_string_new) ourGeneratedHwidString = il2cpp_string_new(hwidValue.c_str());
    if (il2cpp_resolve_icall) FHFunction();
    

    if (!hookApplied) {
        MessageBoxA(nullptr, "Error initializing the HWID patch",
            "HWIDPatcher Error", MB_OK | MB_ICONERROR);
    }
}

DWORD WINAPI Unhook(LPVOID) {
    Sleep(7000);
    UnhookE();
    MessageBoxA(nullptr, "Succesfully unhooked!",
        "HWIDPatcher", MB_OK | MB_ICONWARNING);
    return 0;
}

DWORD WINAPI InitThread(LPVOID) {
    int attempts = 0;
    while (GetModuleHandleA("GameAssembly.dll") == nullptr) {
        Sleep(250);
        if (++attempts > 160) {
            return 0;
        }
    }

    InitPatch();

    if (hookApplied) CreateThread(nullptr, 0, Unhook, nullptr, 0, nullptr);   

    return 0;
}

BOOL WINAPI DllMain(HMODULE hMod, DWORD dwReason, LPVOID lpReserved) {
    if (dwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hMod);
        CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
    }
    else if (dwReason == DLL_PROCESS_DETACH) UnhookE();  
    return TRUE;
}