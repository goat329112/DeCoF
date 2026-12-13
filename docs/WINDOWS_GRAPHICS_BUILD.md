# Windows graphics build

This builds the modified client.dll, compiles a native Windows DeCoFGraphicsLauncher.exe, and assembles a separate local Cry of Fear folder in dist/. It does not modify the Steam installation and does not copy retail game files into tracked repository content.

## What is rebuilt

Only client.dll is rebuilt because the graphics changes in this branch are in the client renderer and texture manager. The remaining executable/DLL files and game data are copied from the user's own installed Cry of Fear 1.6a files. The helper uses an isolated one-DLL input folder when assembling dist/, so old files in build/bin/ cannot accidentally replace other retail binaries.

## Requirements

- Windows 10 or Windows 11, PowerShell, Git, and Python 3.
- Python packages: pefile and capstone (python -m pip install pefile capstone).
- The MSVC 14.27 x86 compiler/linker, its headers, and Windows 10 SDK 10.0.19041.0. The default paths match docs/tooling.md. The original 14.27.29112 compiler package is preferred for the closest match to retail; a different 14.27 compiler may produce different binary bytes.
- The link-time SDK libraries expected by tools/msvc.py.
- The VGUI library from the Half-Life SDK at refs/halflife/utils/vgui/lib/win32_vc6/vgui.lib.
- The no-irrKlang fallback in this branch disables MP3 music and irrKlang-backed 2D sound effects; no irrKlang SDK is required.
- id3lib 3.8.3 headers under refs/id3lib-3.8.3/include/.
- A local Cry of Fear 1.6a installation. The script tries to locate it through the Steam registry and library folders; otherwise pass -GamePath pointing to the folder containing cof.exe.

The helper deliberately stops before compiling when a required file or toolchain component is missing. It does not download licensed SDKs or game assets.

## Build

From the repository root in PowerShell:

~~~powershell
python -m pip install pefile capstone
.\tools\build_graphics_release.ps1
~~~

To specify the game directory manually:

~~~powershell
.\tools\build_graphics_release.ps1 -GamePath "C:\Program Files (x86)\Steam\steamapps\common\Cry of Fear"
~~~

If an older dist/ folder already exists, pass -OverwriteDist to replace that generated folder:

~~~powershell
.\tools\build_graphics_release.ps1 -OverwriteDist
~~~

If the compiler or SDK is installed elsewhere, the helper accepts explicit locations. Example:

~~~powershell
.\tools\build_graphics_release.ps1 -GamePath "D:\SteamLibrary\steamapps\common\Cry of Fear" -MsvcToolsDir "C:\Tools\msvc-14.27.29112\bin\Hostx86\x86" -MsvcVcDir "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Tools\MSVC\14.27.29110" -WindowsSdkDir "C:\Program Files (x86)\Windows Kits\10" -WindowsSdkVersion "10.0.19041.0" -WindowsSdkLibDir "C:\Tools\winsdk-10.0.19041.1\Windows Kits\10"
~~~

The tool paths can also be supplied through the DECOF_MSVC_TOOLS_DIR, DECOF_MSVC_VC_DIR, DECOF_WINDOWS_SDK_DIR, DECOF_WINDOWS_SDK_VERSION, and DECOF_WINDOWS_SDK_LIB_DIR environment variables. Defaults remain unchanged for existing users.

## Output and safety

On success, the local folder is dist/. The helper places cof_cinematic_graphics.cfg in dist/cryoffear/ and adds an exec line to that copy's autoexec.cfg. Launch the separate copy with dist/DeCoFGraphicsLauncher.exe. The launcher resolves cof.exe relative to its own folder and starts it with dist/ as the working directory.

The helper verifies that the client.dll copied into dist/ has the same SHA-256 hash as the freshly linked DLL. This proves the right DLL was staged; it does not prove the game starts or that the renderer looks correct. A real Windows launch and in-game visual test are still required before calling the build a verified playable release.

## Direct launcher usage

The native `DeCoFGraphicsLauncher.exe` can also be copied directly into the root of an existing Cry of Fear installation, next to `cof.exe`. When run, it verifies the `cryoffear/cl_dlls/client.dll` path, creates a default `cryoffear/cof_cinematic_graphics.cfg` only when one does not already exist (preserving the full preset in a branch-built package), adds an `exec cof_cinematic_graphics.cfg` line to that installation's `cryoffear/autoexec.cfg` if it is not already present, and then starts `cof.exe`. It changes only those two configuration files; it does not replace DLLs or game assets. The default launcher preset enables renderer options already registered by the retail game. The extra anisotropic-filtering cvar is deliberately kept out of this default preset because it exists only in the branch-built client DLL; the full local build process copies the richer preset into `dist/`.


### Audio fallback build

The `graphics/no-irrklang-fallback` branch defines `DECOF_NO_IRRKLANG` for the client DLL. It keeps the MP3 interface symbols so the client can link without the irrKlang 1.6.0 SDK, but music playback and irrKlang-backed 2D sound effects are no-ops. Other engine/game audio paths are not intentionally changed. This is a compatibility build, not a fully audio-equivalent release.
