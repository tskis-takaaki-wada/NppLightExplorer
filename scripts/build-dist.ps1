# Builds Release for Win32 and x64 and copies the DLLs to dist\win32 and dist\x64.
# Usage: powershell -ExecutionPolicy Bypass -File scripts\build-dist.ps1

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

# Locate MSBuild (latest Visual Studio installation)
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path $vswhere)) { throw "vswhere.exe not found: $vswhere" }
$msbuild = & $vswhere -latest -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild) { throw 'MSBuild.exe not found.' }

function Get-PEMachine([string]$path) {
    $b = [IO.File]::ReadAllBytes($path)
    $offset = [BitConverter]::ToInt32($b, 0x3C)
    [BitConverter]::ToUInt16($b, $offset + 4)
}

$targets = @(
    @{ Platform = 'Win32'; Dir = 'dist\win32'; Machine = 0x014C },
    @{ Platform = 'x64';   Dir = 'dist\x64';   Machine = 0x8664 }
)

foreach ($t in $targets) {
    Write-Host "=== Release|$($t.Platform)"
    # Log goes to tmp\ (git-ignored). The MSBuild file logger overwrites it on each run.
    New-Item -ItemType Directory -Force (Join-Path $root 'tmp') | Out-Null
    $log = Join-Path $root "tmp\build-dist-$($t.Platform).log"

    & $msbuild NppLightExplorer.sln /t:Rebuild /p:Configuration=Release /p:Platform=$($t.Platform) `
        /nologo /v:q "/flp:errorsonly;logfile=$log" | Out-Null
    $exit = $LASTEXITCODE
    if ($exit -ne 0) {
        if (Test-Path $log) { Get-Content $log | Select-Object -First 10 }
        throw "Build failed: Release|$($t.Platform) (exit code $exit)"
    }

    $src = Join-Path $root 'plugins\LightExplorer.dll'
    $machine = Get-PEMachine $src
    if ($machine -ne $t.Machine) {
        throw ("Unexpected architecture for {0}: 0x{1:X4}" -f $t.Platform, $machine)
    }

    New-Item -ItemType Directory -Force (Join-Path $root $t.Dir) | Out-Null
    $dst = Join-Path $root "$($t.Dir)\LightExplorer.dll"
    Copy-Item $src $dst -Force
    $item = Get-Item $dst
    Write-Host ("OK  {0}  {1} bytes  version {2}" -f $t.Dir, $item.Length, $item.VersionInfo.FileVersion)
}

Write-Host 'Done. Review with "git status" and commit dist\ if needed.'
