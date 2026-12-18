<#
.SYNOPSIS
  一键生成「免编译」预编译插件包（Installed 插件）。

.DESCRIPTION
  前提：插件已在目标引擎版本下编译过一次（存在 Binaries/Win64/UnrealEditor-*.dll）。

  脚本会：
    1. 校验 Binaries 是否存在，并读取 UnrealEditor.modules 里的 BuildId（兼容 changelist）；
    2. 在 C:\Program Files\Epic Games\UE_* 中找到兼容 changelist 对应的引擎，
       读取 Engine/Build/Build.version，拼出 UE 要求的精确 EngineVersion 字符串
       （规则：非授权版 = 主.次.0-兼容CL+分支名，例如 5.6.0-43139311+++UE5+Release-5.6）；
    3. 复制源码/资源/描述文件 + Binaries（排除 .pdb）到临时目录；
    4. 把 .uplugin 改为 "Installed": true、写入精确 EngineVersion；
    5. 压缩成 zip。

.PARAMETER EngineRoot
  可选：引擎根目录（如 C:\Program Files\Epic Games\UE_5.6）。不填则自动扫描匹配。

.PARAMETER OutputZip
  可选：输出 zip 路径。

.EXAMPLE
  .\Tools\PackagePrecompiled.ps1
#>
param(
    [string]$EngineRoot = "",
    [string]$OutputZip = "",
    [switch]$NoBump = $false
)

$ErrorActionPreference = 'Stop'

$PluginDir  = Split-Path -Parent $PSScriptRoot
$PluginName = Split-Path -Leaf $PluginDir
$binDir     = Join-Path $PluginDir 'Binaries\Win64'

# 0) 自动迭代版本号：每次打包默认把 .uplugin 的补丁号 +1（同时同步整数 Version），面板读取的就是它。
#    首次把版本设成 1.0.1 时用 -NoBump 打包，避免刚设定就被 +1。
if (-not $NoBump)
{
    $upluginSrc = Join-Path $PluginDir ($PluginName + '.uplugin')
    if (-not (Test-Path $upluginSrc)) { throw "未找到插件描述文件: $upluginSrc" }

    $upluginText = [IO.File]::ReadAllText($upluginSrc, [System.Text.Encoding]::UTF8)
    if ($upluginText -match '"VersionName"\s*:\s*"(\d+)\.(\d+)\.(\d+)"')
    {
        $oldVersionName = "$([int]$Matches[1]).$([int]$Matches[2]).$([int]$Matches[3])"
        $major = [int]$Matches[1]
        $minor = [int]$Matches[2]
        $patch = [int]$Matches[3] + 1
        $newVersionName = "$major.$minor.$patch"

        $upluginText = $upluginText -replace '("VersionName"\s*:\s*)"\d+\.\d+\.\d+"', ('${1}"' + $newVersionName + '"')
        $upluginText = $upluginText -replace '("Version"\s*:\s*)\d+', ('${1}' + ($major * 100 + $minor * 10 + $patch))

        $utf8Bom = New-Object System.Text.UTF8Encoding($true)
        [IO.File]::WriteAllText($upluginSrc, $upluginText, $utf8Bom)
        Write-Host ("版本号   : " + $oldVersionName + " -> " + $newVersionName)
    }
    else
    {
        Write-Host "版本号   : .uplugin 里没找到 VersionName，跳过自动 +1"
    }
}


# 1) 校验 Binaries
$dll = Get-ChildItem $binDir -Filter 'UnrealEditor-*.dll' -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $dll)
{
    throw "未找到 $binDir\UnrealEditor-*.dll。请先在当前引擎下编译一次。"
}

# 读取 .modules 里的 BuildId（兼容 changelist）
$buildId = ""
$modulesPath = Join-Path $binDir 'UnrealEditor.modules'
if (Test-Path $modulesPath)
{
    try { $buildId = [string](Get-Content $modulesPath -Raw | ConvertFrom-Json).BuildId } catch { $buildId = "" }
}
Write-Host ("二进制   : " + $dll.Name + " (" + [math]::Round($dll.Length / 1KB) + " KB, " + $dll.LastWriteTime + ")")
Write-Host ("BuildId  : " + ($(if ($buildId) { $buildId } else { "(未找到)" })))

# 2) 定位引擎并计算精确 EngineVersion
function Get-CompatibleEngineVersion([string]$Root)
{
    $bv = Join-Path $Root 'Engine\Build\Build.version'
    if (-not (Test-Path $bv)) { return $null }
    $j = Get-Content $bv -Raw | ConvertFrom-Json
    $patch = 0
    if ($j.IsLicenseeVersion -eq 1) { $patch = [int]$j.PatchVersion }
    return ("{0}.{1}.{2}-{3}+{4}" -f $j.MajorVersion, $j.MinorVersion, $patch, $j.CompatibleChangelist, $j.BranchName)
}

$engineVersion = $null

if ($EngineRoot)
{
    if (-not (Test-Path $EngineRoot)) { throw "EngineRoot 不存在: $EngineRoot" }
    $engineVersion = Get-CompatibleEngineVersion $EngineRoot
    if (-not $engineVersion) { throw "$EngineRoot 下未找到 Engine/Build/Build.version" }
}
else
{
    $roots = @(Get-ChildItem 'C:\Program Files\Epic Games' -Directory -Filter 'UE_*' -ErrorAction SilentlyContinue)
    $matched = @()
    foreach ($r in $roots)
    {
        $bv = Join-Path $r.FullName 'Engine\Build\Build.version'
        if (-not (Test-Path $bv)) { continue }
        $j = Get-Content $bv -Raw | ConvertFrom-Json
        if (-not $buildId -or "$($j.CompatibleChangelist)" -eq $buildId)
        {
            $matched += [PSCustomObject]@{ Root = $r.FullName; Version = ("{0}.{1}.{2}-{3}+{4}" -f $j.MajorVersion, $j.MinorVersion, $(if ($j.IsLicenseeVersion -eq 1) { [int]$j.PatchVersion } else { 0 }), $j.CompatibleChangelist, $j.BranchName) }
        }
    }
    $matched = $matched | Sort-Object Version -Descending
    if ($matched.Count -eq 0)
    {
        throw "未找到兼容 changelist=$buildId 的引擎（可手动指定 -EngineRoot）。"
    }
    $engineVersion = $matched[0].Version
    Write-Host ("匹配引擎 : " + $matched[0].Root)
}

Write-Host ("EngineVersion : " + $engineVersion)

if (-not $OutputZip)
{
    $OutputZip = Join-Path (Split-Path -Parent $PluginDir) ("{0}_Precompiled_{1}.zip" -f $PluginName, ($engineVersion -replace '[^\w\.\-]', '_'))
}

# 3) 暂存目录
$stage = Join-Path $env:TEMP ("CG_Precompiled_" + [guid]::NewGuid().ToString('N'))
$dst   = Join-Path $stage $PluginName
New-Item -ItemType Directory -Path $dst -Force | Out-Null

try
{
    robocopy $PluginDir $dst /E /XD Binaries Intermediate Saved Backup .git .vs /NFL /NDL /NJH /NJS /NP | Out-Null

    $binDst = Join-Path $dst 'Binaries\Win64'
    New-Item -ItemType Directory -Path $binDst -Force | Out-Null
    Get-ChildItem $binDir -File | Where-Object { $_.Extension -ne '.pdb' } | ForEach-Object { Copy-Item $_.FullName $binDst -Force }

    # 4) 修改 .uplugin
    $upluginPath = Join-Path $dst ($PluginName + '.uplugin')
    if (-not (Test-Path $upluginPath)) { throw "未找到描述文件: $upluginPath" }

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

    # 5) 打包
    if (Test-Path $OutputZip) { Remove-Item $OutputZip -Force }
    Compress-Archive -Path $dst -DestinationPath $OutputZip -Force

    Write-Host ""
    Write-Host ("已生成: " + $OutputZip)
    Write-Host ("大小  : " + [math]::Round((Get-Item $OutputZip).Length / 1KB) + " KB")
    Write-Host ""
    Write-Host "对方使用方式：解压到 <项目>/Plugins/ 下（或 <项目>/Plugins/Marketplace/），"
    Write-Host "引擎版本必须是 $engineVersion（同平台 Win64），打开项目后不再提示不兼容/编译。"
}
finally
{
    if (Test-Path $stage) { Remove-Item $stage -Recurse -Force -ErrorAction SilentlyContinue }
}
