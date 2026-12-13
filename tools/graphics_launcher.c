#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>

#define PATH_CAPACITY 32768

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR commandLine, int showCommand)
{
    wchar_t modulePath[PATH_CAPACITY];
    wchar_t gameDirectory[PATH_CAPACITY];
    wchar_t gameExecutable[PATH_CAPACITY];
    wchar_t launchCommand[PATH_CAPACITY + 8];
    DWORD pathLength;
    wchar_t *lastSlash;
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    DWORD errorCode;

    (void)instance;
    (void)previous;
    (void)commandLine;
    (void)showCommand;

    pathLength = GetModuleFileNameW(NULL, modulePath, PATH_CAPACITY);
    if (pathLength == 0 || pathLength >= PATH_CAPACITY) {
        MessageBoxW(NULL,
                    L"Could not determine the launcher folder.",
                    L"DeCoF Graphics Launcher",
                    MB_OK | MB_ICONERROR);
        return 1;
    }

    lastSlash = wcsrchr(modulePath, L'\\');
    if (lastSlash == NULL) {
        MessageBoxW(NULL,
                    L"The launcher path is invalid.",
                    L"DeCoF Graphics Launcher",
                    MB_OK | MB_ICONERROR);
        return 1;
    }

    *lastSlash = L'\0';
    if (lstrlenW(modulePath) + lstrlenW(L"\\cof.exe") + 1 >= PATH_CAPACITY) {
        MessageBoxW(NULL,
                    L"The game path is too long.",
                    L"DeCoF Graphics Launcher",
                    MB_OK | MB_ICONERROR);
        return 1;
    }

    lstrcpynW(gameDirectory, modulePath, PATH_CAPACITY);
    lstrcpynW(gameExecutable, modulePath, PATH_CAPACITY);
    lstrcatW(gameExecutable, L"\\cof.exe");

    if (GetFileAttributesW(gameExecutable) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(NULL,
                    L"cof.exe was not found next to this launcher.\n\n"
                    L"Put DeCoFGraphicsLauncher.exe in the root of the assembled dist folder.",
                    L"DeCoF Graphics Launcher",
                    MB_OK | MB_ICONERROR);
        return 1;
    }

    launchCommand[0] = L'"';
    lstrcpynW(launchCommand + 1, gameExecutable, PATH_CAPACITY + 6);
    lstrcatW(launchCommand, L"\"");

    ZeroMemory(&startup, sizeof(startup));
    ZeroMemory(&process, sizeof(process));
    startup.cb = sizeof(startup);

    if (!CreateProcessW(gameExecutable,
                        launchCommand,
                        NULL,
                        NULL,
                        FALSE,
                        0,
                        NULL,
                        gameDirectory,
                        &startup,
                        &process)) {
        errorCode = GetLastError();
        MessageBoxW(NULL,
                    L"Windows could not start cof.exe. Check that the game files are present.",
                    L"DeCoF Graphics Launcher",
                    MB_OK | MB_ICONERROR);
        return (int)errorCode;
    }

    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return 0;
}
