<#
.SYNOPSIS
  一键生成「免编译」预编译插件包（Installed 插件）。

.DESCRIPTION
  前提：插件已在目标引擎版本下编译过一次（存在 Binaries/Win64/UnrealEditor-*.dll）。

  脚本会：
    1. 校验预编译 DLL / UnrealEditor.modules 与 .uplugin；
    2. 在 C:\Program Files\Epic Games\UE_* 中按 BuildId 匹配兼容引擎，读取
       Engine/Build/Build.version 生成精确 EngineVersion；
    3. 默认把补丁号 +1（整数 Version +1，FriendlyName 同步）；
    4. 复制源码/资源/描述文件 + Binaries（排除 .pdb 与构建目录）到临时目录；
    5. 在临时 .uplugin 中写入 "Installed": true 与精确 EngineVersion；
    6. 压缩为 zip 并清理临时目录。

.PARAMETER EngineRoot
  可选：引擎根目录（如 C:\Program Files\Epic Games\UE_5.6）。不填则按 BuildId 自动扫描匹配。

.PARAMETER OutputZip
  可选：输出 zip 路径；不填时输出到插件目录的上一级目录。

.PARAMETER NoBump
  保持当前 .uplugin 版本号不变（用于复打、纯文档或仓库工具改动）。

.EXAMPLE
  .\Tools\PackagePrecompiled.ps1 -OutputZip D:\Plugin_Develop\CGRenderManager_Precompiled_5.6.1.zip
#>
[CmdletBinding()]
param(
    [string]$EngineRoot = "",
    [string]$OutputZip = "",
    [switch]$NoBump
)

$ErrorActionPreference = 'Stop'

$PluginDir  = Split-Path -Parent $PSScriptRoot
$PluginName = Split-Path -Leaf $PluginDir
$upluginSrc = Join-Path $PluginDir ($PluginName + '.uplugin')
$binDir     = Join-Path $PluginDir 'Binaries\Win64'
$modulesPath = Join-Path $binDir 'UnrealEditor.modules'

function Get-CompatibleEngineVersion([string]$Root)
{
    $bv = Join-Path $Root 'Engine\Build\Build.version'
    if (-not (Test-Path -LiteralPath $bv)) { return $null }
    $j = Get-Content -LiteralPath $bv -Raw | ConvertFrom-Json
    $patch = 0
    if ([int]$j.IsLicenseeVersion -eq 1) { $patch = [int]$j.PatchVersion }
    $version = "{0}.{1}.{2}-{3}+{4}" -f $j.MajorVersion, $j.MinorVersion, $patch, $j.CompatibleChangelist, $j.BranchName
    return [PSCustomObject]@{
        Root = $Root
        Version = $version
        CompatibleChangelist = [string]$j.CompatibleChangelist
    }
}

# 0) 前置校验（全部通过后才写回源 .uplugin，避免打包失败却已升版）
if (-not (Test-Path -LiteralPath $upluginSrc -PathType Leaf)) { throw "未找到插件描述文件: $upluginSrc" }
if (-not (Test-Path -LiteralPath $binDir -PathType Container)) { throw "未找到预编译二进制目录: $binDir。请先在当前引擎下编译一次。" }
if (-not (Test-Path -LiteralPath $modulesPath -PathType Leaf)) { throw "未找到模块清单: $modulesPath" }

$dll = Get-ChildItem -LiteralPath $binDir -Filter 'UnrealEditor-*.dll' -File -ErrorAction SilentlyContinue | Sort-Object Name | Select-Object -First 1
if (-not $dll) { throw "未找到 $binDir\UnrealEditor-*.dll。请先在当前引擎下编译一次。" }

$modules = Get-Content -LiteralPath $modulesPath -Raw | ConvertFrom-Json
$buildId = [string]$modules.BuildId
if ([string]::IsNullOrWhiteSpace($buildId)) { throw "无法从 $modulesPath 读取 BuildId。" }

# 1) 定位引擎并计算精确 EngineVersion
if ($EngineRoot)
{
    if (-not (Test-Path -LiteralPath $EngineRoot)) { throw "EngineRoot 不存在: $EngineRoot" }
    $matched = Get-CompatibleEngineVersion $EngineRoot
    if (-not $matched) { throw "$EngineRoot 下未找到 Engine/Build/Build.version" }
    if ($matched.CompatibleChangelist -ne $buildId)
    {
        throw "EngineRoot 的 CompatibleChangelist=$($matched.CompatibleChangelist) 与二进制 BuildId=$buildId 不匹配。"
    }
}
else
{
    $roots = @(Get-ChildItem -LiteralPath 'C:\Program Files\Epic Games' -Directory -Filter 'UE_*' -ErrorAction SilentlyContinue)
    $candidates = @()
    foreach ($r in $roots)
    {
        $info = Get-CompatibleEngineVersion $r.FullName
        if ($info -and $info.CompatibleChangelist -eq $buildId) { $candidates += $info }
    }
    $candidates = @($candidates | Sort-Object Version -Descending)
    if ($candidates.Count -eq 0)
    {
        throw "未找到兼容 changelist=$buildId 的引擎（可手动指定 -EngineRoot）。"
    }
    $matched = $candidates[0]
    Write-Host ("匹配引擎 : " + $matched.Root)
}
$engineVersion = $matched.Version
Write-Host ("EngineVersion : " + $engineVersion)

if (-not $OutputZip)
{
    $safeEngineVersion = $engineVersion -replace '[^\w\.\-]', '_'
    $OutputZip = Join-Path (Split-Path -Parent $PluginDir) ("{0}_Precompiled_{1}.zip" -f $PluginName, $safeEngineVersion)
}
$OutputZip = [IO.Path]::GetFullPath($OutputZip)

# 2) 读取 / 自增版本号（整数 Version 单调 +1；FriendlyName 自动跟随简版与 UI 版前缀）
$upluginText = [IO.File]::ReadAllText($upluginSrc, [System.Text.Encoding]::UTF8)
if ($upluginText -notmatch '"VersionName"\s*:\s*"(\d+)\.(\d+)\.(\d+)"')
{
    throw "无法从 $upluginSrc 解析 VersionName（需要 主.次.修订 格式）。"
}
$major = [int]$Matches[1]
$minor = [int]$Matches[2]
$patch = [int]$Matches[3]
$oldVersionName = "$major.$minor.$patch"

$currentVersion = $null
if ($upluginText -match '"Version"\s*:\s*(\d+)') { $currentVersion = [int]$Matches[1] }

if (-not $NoBump)
{
    $newVersionName = "$major.$minor.$($patch + 1)"
    if ($null -ne $currentVersion) { $newVersion = $currentVersion + 1 }
    else { $newVersion = $major * 100 + $minor * 10 + ($patch + 1) }

    $upluginText = $upluginText -replace '("VersionName"\s*:\s*")\d+\.\d+\.\d+(")', ('${1}' + $newVersionName + '${2}')
    $upluginText = $upluginText -replace '("Version"\s*:\s*)\d+', ('${1}' + $newVersion)
    $upluginText = $upluginText -replace '("FriendlyName"\s*:\s*"CG Render Manager(?: UI)? )\d+\.\d+\.\d+(")', ('${1}' + $newVersionName + '${2}')

    $utf8Bom = New-Object System.Text.UTF8Encoding($true)
    [IO.File]::WriteAllText($upluginSrc, $upluginText, $utf8Bom)
    Write-Host ("版本号   : " + $oldVersionName + " -> " + $newVersionName + "（Version " + $currentVersion + " -> " + $newVersion + "）")
}
else
{
    Write-Host ("版本号   : " + $oldVersionName + "（-NoBump，保持不变）")
}

Write-Host ("二进制   : " + $dll.Name + " (" + $dll.Length + " B, " + $dll.LastWriteTime.ToString('yyyy-MM-dd HH:mm:ss') + ")")
Write-Host ("BuildId  : " + $buildId)

# 3) 暂存目录
$stage = Join-Path ([IO.Path]::GetTempPath()) ("CG_Precompiled_" + [guid]::NewGuid().ToString('N'))
$dst   = Join-Path $stage $PluginName
New-Item -ItemType Directory -Path $dst -Force | Out-Null

try
{
    $robocopyArgs = @($PluginDir, $dst, '/E', '/XD', 'Binaries', 'Intermediate', 'Saved', 'Backup', '.git', '.vs', '/NFL', '/NDL', '/NJH', '/NJS', '/NP')
    & robocopy @robocopyArgs | Out-Null
    if ($LASTEXITCODE -gt 7) { throw "复制插件源文件失败（robocopy 退出码 $LASTEXITCODE）。" }

    $binDst = Join-Path $dst 'Binaries\Win64'
    New-Item -ItemType Directory -Path $binDst -Force | Out-Null
    Get-ChildItem -LiteralPath $binDir -File | Where-Object { $_.Extension -ne '.pdb' } | ForEach-Object {
        Copy-Item -LiteralPath $_.FullName -Destination $binDst -Force
    }

    # 4) 只修改暂存目录里的 .uplugin（源插件保持 Installed:false / 无 EngineVersion）
    $upluginPath = Join-Path $dst ($PluginName + '.uplugin')
    if (-not (Test-Path -LiteralPath $upluginPath)) { throw "未找到暂存描述文件: $upluginPath" }

    $utf8 = New-Object System.Text.UTF8Encoding($false)
    $text = [IO.File]::ReadAllText($upluginPath, $utf8)

    if ($text -match '"Installed"\s*:\s*(true|false)')
    {
        $text = $text -replace '"Installed"\s*:\s*(true|false)', '"Installed": true'
    }
    else
    {
        $text = $text -replace '("FileVersion"\s*:\s*[0-9]+,)', ('$1' + "`r`n`t" + '"Installed": true,')
    }

    if ($text -match '"EngineVersion"\s*:\s*"[^"]*"')
    {
        $text = $text -replace '"EngineVersion"\s*:\s*"[^"]*"', ('"EngineVersion": "' + $engineVersion + '"')
    }
    elseif ($text -match '"VersionName"\s*:\s*"[^"]*",')
    {
        $text = $text -replace '("VersionName"\s*:\s*"[^"]*",)', ('$1' + "`r`n`t" + '"EngineVersion": "' + $engineVersion + '",')
    }
    else
    {
        $text = $text -replace '("FileVersion"\s*:\s*[0-9]+,)', ('$1' + "`r`n`t" + '"EngineVersion": "' + $engineVersion + '",')
    }
    [IO.File]::WriteAllText($upluginPath, $text, $utf8)

    # 5) 先写临时 zip，成功后再替换发布包
    $outDir = Split-Path -Parent $OutputZip
    if ($outDir -and -not (Test-Path -LiteralPath $outDir)) { New-Item -ItemType Directory -Path $outDir -Force | Out-Null }
    $tempZip = $OutputZip + '.tmp-' + [guid]::NewGuid().ToString('N') + '.zip'
    try
    {
        Compress-Archive -LiteralPath $dst -DestinationPath $tempZip -CompressionLevel Optimal -Force
        Move-Item -LiteralPath $tempZip -Destination $OutputZip -Force
    }
    finally
    {
        if (Test-Path -LiteralPath $tempZip) { Remove-Item -LiteralPath $tempZip -Force -ErrorAction SilentlyContinue }
    }

    $zipItem = Get-Item -LiteralPath $OutputZip
    $zipHash = (Get-FileHash -LiteralPath $OutputZip -Algorithm SHA256).Hash
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = [System.IO.Compression.ZipFile]::OpenRead($OutputZip)
    try { $entryCount = $archive.Entries.Count } finally { $archive.Dispose() }

    Write-Host ""
    Write-Host ("已生成: " + $OutputZip)
    Write-Host ("大小  : " + $zipItem.Length + " B (" + [math]::Round($zipItem.Length / 1KB) + " KB), " + $entryCount + " 个条目")
    Write-Host ("SHA256: " + $zipHash)
    Write-Host ""
    Write-Host "对方使用方式：解压到 <项目>/Plugins/ 下（或 <项目>/Plugins/Marketplace/），"
    Write-Host "引擎版本必须是 $engineVersion（同平台 Win64），打开项目后不再提示不兼容/编译。"
}
finally
{
    if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue }
}
