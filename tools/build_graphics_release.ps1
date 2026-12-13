[CmdletBinding()]
param(
    [string]$GamePath = "",
    [string]$MsvcToolsDir = "",
    [string]$MsvcVcDir = "",
    [string]$WindowsSdkDir = "",
    [string]$WindowsSdkVersion = "10.0.19041.0",
    [string]$WindowsSdkLibDir = "",
    [switch]$OverwriteDist
)

$ErrorActionPreference = "Stop"
$Root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$Retail = Join-Path $Root "versions\1.6a"
$Dist = Join-Path $Root "dist"
$DistBin = Join-Path $Root "build\graphics_release_bin"

function Find-CryOfFearInstall {
    $steamRoots = New-Object System.Collections.Generic.List[string]
    $registryPaths = @(
        "HKCU:\Software\Valve\Steam",
        "HKLM:\Software\Valve\Steam",
        "HKLM:\Software\WOW6432Node\Valve\Steam"
    )

    foreach ($key in $registryPaths) {
        try {
            $entry = Get-ItemProperty -Path $key -ErrorAction Stop
            foreach ($value in @($entry.SteamPath, $entry.InstallPath)) {
                if ($value -and (Test-Path $value) -and -not $steamRoots.Contains($value)) {
                    $steamRoots.Add($value)
                }
            }
        } catch {
            # Steam may be installed under a different registry view.
        }
    }

    $programFilesSteam = Join-Path $env:ProgramFiles "Steam"
    $programFilesX86 = [Environment]::GetEnvironmentVariable("ProgramFiles(x86)")
    $programFilesX86Steam = Join-Path $programFilesX86 "Steam"
    foreach ($candidate in @($programFilesSteam, $programFilesX86Steam)) {
        if ((Test-Path $candidate) -and -not $steamRoots.Contains($candidate)) {
            $steamRoots.Add($candidate)
        }
    }

    $libraries = New-Object System.Collections.Generic.List[string]
    foreach ($steamRoot in $steamRoots) {
        if (-not $libraries.Contains($steamRoot)) {
            $libraries.Add($steamRoot)
        }
        $vdf = Join-Path $steamRoot "steamapps\libraryfolders.vdf"
        if (Test-Path $vdf) {
            $raw = Get-Content -Raw -Path $vdf
            foreach ($match in [regex]::Matches($raw, '(?m)^\s*"path"\s+"([^"]+)"')) {
                $library = $match.Groups[1].Value.Replace("\\", "\")
                if ($library -and -not $libraries.Contains($library)) {
                    $libraries.Add($library)
                }
            }
        }
    }

    foreach ($library in $libraries) {
        foreach ($folder in @("Cry of Fear", "cryoffear", "CryOfFear")) {
            $candidate = Join-Path $library ("steamapps\common\" + $folder)
            if ((Test-Path (Join-Path $candidate "cof.exe")) -and
                (Test-Path (Join-Path $candidate "cryoffear\cl_dlls\client.dll"))) {
                return $candidate
            }
        }
    }
    return $null
}

function Require-Path([string]$Path, [string]$Description) {
    if (-not (Test-Path $Path)) {
        throw "Missing $Description : $Path"
    }
}

if (-not $GamePath) {
    $GamePath = Find-CryOfFearInstall
}
if (-not $GamePath) {
    throw "Cry of Fear was not found automatically. Re-run with -GamePath pointing to the folder containing cof.exe."
}
$GamePath = (Resolve-Path $GamePath).Path
Require-Path (Join-Path $GamePath "cof.exe") "Cry of Fear launcher"
Require-Path (Join-Path $GamePath "cryoffear\cl_dlls\client.dll") "retail client.dll"
Require-Path (Join-Path $GamePath "cryoffear\cl_dlls\hl.dll") "retail hl.dll"

# Keep the original hard-coded paths as defaults, but allow a local install
# of the same toolset/SDK to be selected without editing tools/msvc.py.
if (-not $MsvcToolsDir) {
    $MsvcToolsDir = "I:\Tools\msvc-14.27.29112\bin\Hostx86\x86"
}
if (-not $MsvcVcDir) {
    $MsvcVcDir = "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Tools\MSVC\14.27.29110"
}
if (-not $WindowsSdkDir) {
    $WindowsSdkDir = "C:\Program Files (x86)\Windows Kits\10"
}
if (-not $WindowsSdkLibDir) {
    $WindowsSdkLibDir = "I:\Tools\winsdk-10.0.19041.1\Windows Kits\10"
}
$env:DECOF_MSVC_TOOLS_DIR = $MsvcToolsDir
$env:DECOF_MSVC_VC_DIR = $MsvcVcDir
$env:DECOF_WINDOWS_SDK_DIR = $WindowsSdkDir
$env:DECOF_WINDOWS_SDK_VERSION = $WindowsSdkVersion
$env:DECOF_WINDOWS_SDK_LIB_DIR = $WindowsSdkLibDir

$Python = Get-Command python -ErrorAction SilentlyContinue
if (-not $Python) {
    throw "Python 3 was not found on PATH. Install Python 3 and re-run this script."
}
Push-Location $Root
try {
    & $Python.Source -c "import pefile, capstone"
    if ($LASTEXITCODE -ne 0) {
        throw "Python packages are missing. Run: python -m pip install pefile capstone"
    }

    & $Python.Source -c "import sys; sys.path.insert(0, 'tools'); import msvc; msvc.check()"
    if ($LASTEXITCODE -ne 0) {
        throw "The configured MSVC/Windows SDK paths are incomplete. Check the compiler and SDK parameters."
    }

    Require-Path (Join-Path $Root "refs\halflife\utils\vgui\lib\win32_vc6\vgui.lib") "Half-Life VGUI import library"
    Require-Path (Join-Path $Root "refs\irrklang-1.6.0\include") "irrKlang headers"
    Require-Path (Join-Path $Root "refs\irrklang-1.6.0\lib\Win32-visualStudio\irrKlang.lib") "irrKlang import library"
    Require-Path (Join-Path $Root "refs\id3lib-3.8.3\include") "id3lib headers"

    if (-not (Test-Path $Retail)) {
        Write-Host "Copying local retail game files into versions\1.6a (the Steam installation is left untouched)..."
        New-Item -ItemType Directory -Force -Path $Retail | Out-Null
        & robocopy.exe $GamePath $Retail /E /COPY:DAT /DCOPY:DAT /R:2 /W:2
        $copyCode = $LASTEXITCODE
        if ($copyCode -ge 8) {
            throw "Copying retail game files failed (robocopy exit code $copyCode)."
        }
    }

    foreach ($relative in @(
        "cof.exe",
        "steam_api.dll",
        "cg.dll",
        "cgGL.dll",
        "id3lib.dll",
        "devil.dll",
        "cryoffear\cl_dlls\client.dll",
        "cryoffear\cl_dlls\hl.dll"
    )) {
        Require-Path (Join-Path $Retail $relative) "retail game file $relative"
    }

    if ((Test-Path $Dist) -and -not $OverwriteDist) {
        throw "dist already exists. Move it away or pass -OverwriteDist to replace this generated folder."
    }

    $outputDll = Join-Path $Root "build\bin\client.dll"
    if (Test-Path $outputDll) {
        Remove-Item -Force $outputDll
    }

    Write-Host "Building modified client.dll with the configured 32-bit MSVC toolchain..."
    & $Python.Source "tools\build.py" link client
    if ($LASTEXITCODE -ne 0) {
        throw "The client.dll build failed. See the compiler/linker diagnostics above."
    }
    Require-Path $outputDll "newly built client.dll"

    # Use an isolated bin folder so stale builds of other DLLs can never
    # replace the matching retail binaries in the assembled game.
    if (Test-Path $DistBin) {
        Remove-Item -Recurse -Force $DistBin
    }
    New-Item -ItemType Directory -Force -Path $DistBin | Out-Null
    Copy-Item $outputDll (Join-Path $DistBin "client.dll") -Force

    $launcherObject = Join-Path $DistBin "graphics_launcher.obj"
    $launcherExecutable = Join-Path $DistBin "DeCoFGraphicsLauncher.exe"
    Write-Host "Building the native Windows game launcher..."
    & $Python.Source "tools\msvc.py" cl /nologo /O2 /MT /W4 /DUNICODE /D_UNICODE ("/Fo" + $launcherObject) ("/Fe" + $launcherExecutable) "tools\graphics_launcher.c" /link /SUBSYSTEM:WINDOWS /MACHINE:X86 user32.lib kernel32.lib
    if ($LASTEXITCODE -ne 0) {
        throw "The DeCoF Graphics Launcher executable failed to build."
    }
    Require-Path $launcherExecutable "newly built DeCoF Graphics Launcher executable"

    Write-Host "Assembling a separate local game folder in dist..."
    & $Python.Source "tools\make_dist.py" --bin "build\graphics_release_bin"
    if ($LASTEXITCODE -ne 0) {
        throw "Assembling dist failed."
    }

    $modFolder = Join-Path $Dist "cryoffear"
    Require-Path $modFolder "assembled Cry of Fear mod folder"
    Copy-Item (Join-Path $Root "cof_cinematic_graphics.cfg") (Join-Path $modFolder "cof_cinematic_graphics.cfg") -Force

    $autoexec = Join-Path $modFolder "autoexec.cfg"
    $presetCommand = "exec cof_cinematic_graphics.cfg"
    if (Test-Path $autoexec) {
        $current = Get-Content -Raw -Path $autoexec
        if ($current -notmatch '(?im)^\s*exec\s+cof_cinematic_graphics\.cfg\s*$') {
            [System.IO.File]::AppendAllText($autoexec, ([Environment]::NewLine + $presetCommand + [Environment]::NewLine), [System.Text.Encoding]::ASCII)
        }
    } else {
        [System.IO.File]::WriteAllText($autoexec, ($presetCommand + [Environment]::NewLine), [System.Text.Encoding]::ASCII)
    }

    Copy-Item $launcherExecutable (Join-Path $Dist "DeCoFGraphicsLauncher.exe") -Force

    $builtHash = (Get-FileHash $outputDll -Algorithm SHA256).Hash
    $distHash = (Get-FileHash (Join-Path $modFolder "cl_dlls\client.dll") -Algorithm SHA256).Hash
    if ($builtHash -ne $distHash) {
        throw "The client.dll in dist does not match the freshly built DLL."
    }

    Write-Host ""
    Write-Host "Graphics build assembled successfully:"
    Write-Host "  $Dist"
    Write-Host "Launch with:"
    Write-Host "  $(Join-Path $Dist 'DeCoFGraphicsLauncher.exe')"
    Write-Host "The Steam installation was not modified. The game still needs an in-game test."
} finally {
    Pop-Location
}
