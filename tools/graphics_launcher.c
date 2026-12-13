#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include <string.h>

#define PATH_CAPACITY 32768
#define AUTOEXEC_READ_LIMIT 65536

static const char graphicsPreset[] =
    "// DeCoF graphics preset - installed by DeCoFGraphicsLauncher.exe\r\n"
    "// Enables the Paranoia OpenGL renderer features already present in the game.\r\n"
    "// The optional anisotropy cvar takes effect with a branch-built client.dll.\r\n"
    "gl_renderer \"1\"\r\n"
    "gl_bump \"1\"\r\n"
    "gl_detailtex \"1\"\r\n"
    "gl_specular \"1\"\r\n"
    "gl_highspecular \"1\"\r\n"
    "gl_dynlight \"1\"\r\n"
    "gl_dynlight_ent \"1\"\r\n"
    "gl_texture_anisotropy \"8\"\r\n"
    "gl_modelrenderer \"1\"\r\n"
    "gl_brushents \"1\"\r\n"
    "gl_lambert \"2\"\r\n";

static int AppendAutoexecCommand(const wchar_t *autoexecPath)
{
    static const char command[] = "\r\nexec cof_cinematic_graphics.cfg\r\n";
    HANDLE file;
    DWORD size;
    DWORD readBytes = 0;
    DWORD written = 0;
    char *contents = NULL;
    int alreadyPresent = 0;
    int result = 0;

    file = CreateFileW(autoexecPath, GENERIC_READ | GENERIC_WRITE,
                       FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return 0;

    size = GetFileSize(file, NULL);
    if (size == INVALID_FILE_SIZE || size > AUTOEXEC_READ_LIMIT)
        goto cleanup;

    if (size > 0) {
        contents = (char *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size + 1);
        if (!contents)
            goto cleanup;

        if (!ReadFile(file, contents, size, &readBytes, NULL) || readBytes != size)
            goto cleanup;

        if (strstr(contents, "exec cof_cinematic_graphics.cfg") != NULL)
            alreadyPresent = 1;
    }

    if (alreadyPresent) {
        result = 1;
        goto cleanup;
    }

    if (SetFilePointer(file, 0, NULL, FILE_END) == INVALID_SET_FILE_POINTER)
        goto cleanup;

    if (!WriteFile(file, command, (DWORD)(sizeof(command) - 1), &written, NULL) ||
        written != sizeof(command) - 1)
        goto cleanup;

    FlushFileBuffers(file);
    result = 1;

cleanup:
    if (contents)
        HeapFree(GetProcessHeap(), 0, contents);
    CloseHandle(file);
    return result;
}

static int InstallGraphicsPreset(const wchar_t *gameDirectory)
{
    wchar_t modDirectory[PATH_CAPACITY];
    wchar_t clientDll[PATH_CAPACITY];
    wchar_t presetPath[PATH_CAPACITY];
    wchar_t autoexecPath[PATH_CAPACITY];
    HANDLE file;
    DWORD written = 0;
    DWORD attributes;

    if (lstrlenW(gameDirectory) + 32 >= PATH_CAPACITY)
        return 0;

    lstrcpynW(modDirectory, gameDirectory, PATH_CAPACITY);
    lstrcatW(modDirectory, L"\\cryoffear");

    attributes = GetFileAttributesW(modDirectory);
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        !(attributes & FILE_ATTRIBUTE_DIRECTORY))
        return 0;

    lstrcpynW(clientDll, modDirectory, PATH_CAPACITY);
    lstrcatW(clientDll, L"\\cl_dlls\\client.dll");
    if (GetFileAttributesW(clientDll) == INVALID_FILE_ATTRIBUTES)
        return 0;

    lstrcpynW(presetPath, modDirectory, PATH_CAPACITY);
    lstrcatW(presetPath, L"\\cof_cinematic_graphics.cfg");

    // Preserve an existing preset so a full branch build can keep its
    // additional options such as anisotropic filtering.
    file = CreateFileW(presetPath, GENERIC_WRITE, FILE_SHARE_READ,
                       NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file != INVALID_HANDLE_VALUE) {
        if (!WriteFile(file, graphicsPreset, (DWORD)(sizeof(graphicsPreset) - 1),
                       &written, NULL) || written != sizeof(graphicsPreset) - 1) {
            CloseHandle(file);
            return 0;
        }
        FlushFileBuffers(file);
        CloseHandle(file);
    } else if (GetLastError() != ERROR_FILE_EXISTS) {
        return 0;
    }

    lstrcpynW(autoexecPath, modDirectory, PATH_CAPACITY);
    lstrcatW(autoexecPath, L"\\autoexec.cfg");

    return AppendAutoexecCommand(autoexecPath);
}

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
                    L"Put DeCoFGraphicsLauncher.exe in the root of your Cry of Fear folder.",
                    L"DeCoF Graphics Launcher",
                    MB_OK | MB_ICONERROR);
        return 1;
    }

    if (!InstallGraphicsPreset(gameDirectory)) {
        MessageBoxW(NULL,
                    L"The game files were found, but the graphics preset could not be installed.\n\n"
                    L"Check that cryoffear\\cl_dlls\\client.dll exists and that this folder is writable.",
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
                    L"The graphics preset was installed, but Windows could not start cof.exe.",
                    L"DeCoF Graphics Launcher",
                    MB_OK | MB_ICONERROR);
        return (int)errorCode;
    }

    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return 0;
}
