#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>

// Launch a known binary directly. No shell command or user-supplied arguments.
bool launchStudio(const std::wstring &root, bool verify) {
    auto app = root + L"\\Sound Studio.exe";
    auto args = L"\"" + app + L"\" " + (verify ? L"--verify" : L"--project") + L" \"Teensie Dungeons\"";
    STARTUPINFOW info{};
    info.cb = sizeof(info);
    PROCESS_INFORMATION child{};
    if (!CreateProcessW(app.c_str(), args.data(), nullptr, nullptr, FALSE, 0, nullptr, root.c_str(), &info,
                        &child))
        return false;
    CloseHandle(child.hThread);
    DWORD code = 0;
    if (verify && (WaitForSingleObject(child.hProcess, 30000) != WAIT_OBJECT_0 ||
                   !GetExitCodeProcess(child.hProcess, &code)))
        code = 1;
    CloseHandle(child.hProcess);
    return code == 0;
}
