#include <windows.h>
#include <string>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int) {
    wchar_t path[32768];
    DWORD length = GetModuleFileNameW(nullptr, path, 32768);
    if (!length || length >= 32768) return 1;
    std::wstring dir(path, length);
    dir.resize(dir.find_last_of(L'\\') + 1);
    auto dev = dir + L"Cpp\\build\\dev\\bin";
    dir = GetFileAttributesW((dev + L"\\Teensie Dungeons.exe").c_str()) != INVALID_FILE_ATTRIBUTES
        ? dev : dir + L"Cpp\\dist";
    auto exe = dir + L"\\Teensie Dungeons.exe";
    auto command = L"\"" + exe + L"\" " + args;
    STARTUPINFOW startup{sizeof(STARTUPINFOW)};
    PROCESS_INFORMATION child{};
    if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, dir.c_str(), &startup, &child)) {
        MessageBoxW(nullptr, L"Could not start the game. Run Cpp\\Build.cmd to rebuild it.",
                    L"Teensie Dungeons", MB_ICONERROR);
        return 1;
    }
    CloseHandle(child.hThread);
    WaitForSingleObject(child.hProcess, INFINITE);
    DWORD result = 1;
    GetExitCodeProcess(child.hProcess, &result);
    CloseHandle(child.hProcess);
    return static_cast<int>(result);
}
