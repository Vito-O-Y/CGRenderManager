#Requires -Version 5.1
<#
.SYNOPSIS
    Build the standalone CGRenderManagerUpdate.exe used by the in-editor updater.

.DESCRIPTION
    The helper is a small Win32 GUI executable (static CRT, x64) placed next to
    UnrealEditor-CGRenderManager.dll in Binaries\Win64. PackagePrecompiled.ps1
    copies it into the precompiled zip together with the plugin DLL.
#>
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'

$pluginDir = Split-Path -Parent $PSScriptRoot
$sourcePath = Join-Path $pluginDir 'Source\ThirdParty\CGRenderUpdateHelper\CGRenderManagerUpdate.cpp'
$outputDir = Join-Path $pluginDir 'Binaries\Win64'
$outputPath = Join-Path $outputDir 'CGRenderManagerUpdate.exe'

if (-not (Test-Path -LiteralPath $sourcePath -PathType Leaf))
{
    throw "Update helper source not found: $sourcePath"
}
if (-not (Test-Path -LiteralPath $outputDir -PathType Container))
{
    New-Item -ItemType Directory -Path $outputDir -Force | Out-Null
}

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf))
{
    throw "vswhere.exe not found. Install Visual Studio 2022 with the Desktop development with C++ workload."
}
$installationPath = (& $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath | Select-Object -First 1)
if ([string]::IsNullOrWhiteSpace($installationPath))
{
    throw "No Visual Studio C++ toolchain found. Install the Desktop development with C++ workload."
}
$vcvars = Join-Path $installationPath 'VC\Auxiliary\Build\vcvars64.bat'
if (-not (Test-Path -LiteralPath $vcvars -PathType Leaf))
{
    throw "vcvars64.bat not found: $vcvars"
}

$tempDir = Join-Path ([IO.Path]::GetTempPath()) ('CG_UpdateHelper_' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $tempDir -Force | Out-Null
$batchPath = Join-Path $tempDir 'build.bat'
$objPath = Join-Path $tempDir 'CGRenderManagerUpdate.obj'

$batchLines = @(
    '@echo off',
    ('call "' + $vcvars + '" >nul'),
    'if errorlevel 1 exit /b 1',
    ('cl /nologo /std:c++17 /O2 /MT /EHsc /DUNICODE /D_UNICODE /utf-8 /Fo"' + $objPath + '" "' + $sourcePath + '" /Fe"' + $outputPath + '" /link /SUBSYSTEM:WINDOWS /OUT:"' + $outputPath + '" bcrypt.lib shell32.lib'),
    'exit /b %errorlevel%'
)
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
[IO.File]::WriteAllLines($batchPath, $batchLines, $utf8NoBom)

try
{
    & cmd.exe /d /c "`"$batchPath`""
    if ($LASTEXITCODE -ne 0)
    {
        throw "Update helper build failed (exit code $LASTEXITCODE)."
    }
}
finally
{
    if (Test-Path -LiteralPath $tempDir)
    {
        Remove-Item -LiteralPath $tempDir -Recurse -Force -ErrorAction SilentlyContinue
    }
}

$built = Get-Item -LiteralPath $outputPath
$hash = (Get-FileHash -LiteralPath $outputPath -Algorithm SHA256).Hash
Write-Host ("Update helper: " + $built.FullName)
Write-Host ("Size         : " + $built.Length + " B")
Write-Host ("SHA256       : " + $hash)
