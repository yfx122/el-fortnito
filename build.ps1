#requires -Version 5.1
# Builds both halves of the Fortnite external:
#   FnDrvier\nigctl.sln              -> nigctl.sys (kernel driver, map with kdmapper)
#   new source\Fortnite Private      -> blehh.exe  (external cheat)
# Needs Visual Studio 2022+ (Desktop C++) and the WDK on the build machine.
$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $MyInvocation.MyCommand.Path

function Find-MSBuild {
    $vswhere = @(
        "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe",
        "$env:ProgramFiles\Microsoft Visual Studio\Installer\vswhere.exe"
    ) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1

    if ($vswhere) {
        $found = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
        if ($found) { return $found }
    }

    $cmd = Get-Command msbuild -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }

    throw 'MSBuild not found. Install Visual Studio 2022 (Desktop C++ workload) and the WDK.'
}

$msbuild = Find-MSBuild
Write-Host "[*] MSBuild: $msbuild"

Write-Host '[*] driver: FnDrvier\nigctl.sln (Release x64)'
& $msbuild (Join-Path $root 'FnDrvier\nigctl.sln') /p:Configuration=Release /p:Platform=x64 /m /v:minimal /nologo
if ($LASTEXITCODE -ne 0) { throw "driver build failed ($LASTEXITCODE)" }

Write-Host '[*] cheat: Fortnite Private.vcxproj (Release x64)'
& $msbuild (Join-Path $root 'new source\Fortnite Private\Fortnite Private.vcxproj') /p:Configuration=Release /p:Platform=x64 /m /v:minimal /nologo
if ($LASTEXITCODE -ne 0) { throw "cheat build failed ($LASTEXITCODE)" }

$sys = Get-ChildItem (Join-Path $root 'FnDrvier') -Recurse -Filter 'nigctl.sys' -ErrorAction SilentlyContinue |
       Sort-Object LastWriteTime -Descending | Select-Object -First 1
$exe = Get-ChildItem (Join-Path $root 'new source') -Recurse -Filter 'blehh.exe' -ErrorAction SilentlyContinue |
       Sort-Object LastWriteTime -Descending | Select-Object -First 1

Write-Host '[+] done'
if ($sys) { Write-Host "    driver: $($sys.FullName)" } else { Write-Host '    driver: nigctl.sys not found (did the WDK build run?)' }
if ($exe) { Write-Host "    cheat : $($exe.FullName)" } else { Write-Host '    cheat : blehh.exe not found' }
