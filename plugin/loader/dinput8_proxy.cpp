#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

extern "C" {
FARPROC g_pfnDirectInput8Create = nullptr;
FARPROC g_pfnDllCanUnloadNow = nullptr;
FARPROC g_pfnDllGetClassObject = nullptr;
FARPROC g_pfnDllRegisterServer = nullptr;
FARPROC g_pfnDllUnregisterServer = nullptr;
FARPROC g_pfnGetdfDIJoystick = nullptr;

#pragma const_seg(push, ".rdata")
extern __declspec(dllexport) const char Nioh3Dinput8ProxyMarker[] =
    "NIOH3_KATANA_DINPUT8_PROXY_V1";
#pragma const_seg(pop)
}

namespace {
INIT_ONCE g_realDinput8Once = INIT_ONCE_STATIC_INIT;
HMODULE g_proxyModule = nullptr;

BOOL CALLBACK LoadRealDinput8(PINIT_ONCE, PVOID, PVOID*)
{
    constexpr wchar_t suffix[] = L"\\dinput8.dll";
    wchar_t path[MAX_PATH + _countof(suffix)];
    const UINT length = GetSystemDirectoryW(path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH)
        return FALSE;

    std::memcpy(path + length, suffix, sizeof(suffix));
    HMODULE real = LoadLibraryW(path);
    if (!real)
        return FALSE;

    if (real == g_proxyModule) {
        FreeLibrary(real);
        return FALSE;
    }

    // Keep the module loaded for the lifetime of the published function pointers.
    g_pfnDirectInput8Create = GetProcAddress(real, "DirectInput8Create");
    g_pfnDllCanUnloadNow = GetProcAddress(real, "DllCanUnloadNow");
    g_pfnDllGetClassObject = GetProcAddress(real, "DllGetClassObject");
    g_pfnDllRegisterServer = GetProcAddress(real, "DllRegisterServer");
    g_pfnDllUnregisterServer = GetProcAddress(real, "DllUnregisterServer");
    g_pfnGetdfDIJoystick = GetProcAddress(real, "GetdfDIJoystick");
    return TRUE;
}

void LoadPlugin(const std::filesystem::path& path, std::ofstream& log)
{
    log << "Loading " << path.filename().u8string() << std::endl;
    HMODULE hPlugin = LoadLibraryW(path.c_str());
    if (!hPlugin) {
        const DWORD error = GetLastError();
        log << "  LoadLibraryW failed with error " << error << std::endl;
        return;
    }

    FARPROC fn = GetProcAddress(hPlugin, "nioh3_plugin_initialize");
    if (!fn) {
        log << "  Loaded without nioh3_plugin_initialize" << std::endl;
        return;
    }

    try {
        reinterpret_cast<void(*)()>(fn)();
        log << "  Initialized" << std::endl;
    } catch (...) {
        log << "  nioh3_plugin_initialize threw an exception" << std::endl;
    }
}

DWORD WINAPI PluginLoaderThread(LPVOID)
{
    try {
        std::wstring exePath(32768, L'\0');
        const DWORD length = GetModuleFileNameW(
            nullptr, exePath.data(), static_cast<DWORD>(exePath.size()));
        if (length == 0)
            return GetLastError();
        if (length >= exePath.size())
            return ERROR_INSUFFICIENT_BUFFER;

        exePath.resize(length);
        const auto pluginDir = std::filesystem::path(exePath).parent_path() / L"plugins";
        if (!CreateDirectoryW(pluginDir.c_str(), nullptr)) {
            const DWORD error = GetLastError();
            if (error != ERROR_ALREADY_EXISTS)
                return error;
        }

        std::ofstream log(pluginDir / L"dinput8_loader.log", std::ios::app);
        log << "Nioh 3 plugin scan started" << std::endl;

        WIN32_FIND_DATAW entry{};
        HANDLE first = FindFirstFileW((pluginDir / L"*.dll").c_str(), &entry);
        if (first == INVALID_HANDLE_VALUE) {
            const DWORD error = GetLastError();
            if (error == ERROR_FILE_NOT_FOUND) {
                log << "No plugin DLLs found" << std::endl;
                return ERROR_SUCCESS;
            }
            log << "FindFirstFileW failed with error " << error << std::endl;
            return error;
        }

        const std::unique_ptr<void, decltype(&FindClose)> search(first, &FindClose);
        do {
            if (!(entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                LoadPlugin(pluginDir / entry.cFileName, log);
        } while (FindNextFileW(search.get(), &entry));

        const DWORD error = GetLastError();
        if (error != ERROR_NO_MORE_FILES) {
            log << "FindNextFileW failed with error " << error << std::endl;
            return error;
        }

        log << "Nioh 3 plugin scan complete" << std::endl;
        return ERROR_SUCCESS;
    } catch (...) {
        return ERROR_UNHANDLED_EXCEPTION;
    }
}
} // namespace

extern "C" void EnsureRealDinput8Loaded()
{
    InitOnceExecuteOnce(&g_realDinput8Once, LoadRealDinput8, nullptr, nullptr);
}

BOOL WINAPI DllMain(HMODULE hMod, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_proxyModule = hMod;
        DisableThreadLibraryCalls(hMod);
        HANDLE thread = CreateThread(nullptr, 0, PluginLoaderThread, hMod, 0, nullptr);
        if (thread)
            CloseHandle(thread);
    }
    return TRUE;
}
