# CircleChord Windows 打包脚本
#
# 用法（在工程根或任意目录）：
#   pwsh -File .\Releases\pack_win.ps1                 # 编译 VST3 + Standalone 后打包
#   pwsh -File .\Releases\pack_win.ps1 -SkipBuild      # 用现有产物直接打包
#   pwsh -File .\Releases\pack_win.ps1 -Version 0.7.3  # 临时指定版本号（不改 CMakeLists）
#
# 包内 README.txt（中文）/ README_EN.txt（英文）/ LICENSE.txt / FONTS-LICENSE.txt 全部取自
# Releases\pack\，改那些文件即可影响以后每一个包；README 里的 {{VERSION}} 会被自动替换。

param(
    [string]$Version = "",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"

$releasesDir = $PSScriptRoot
$repo        = Split-Path -Parent $releasesDir
$packDir     = Join-Path $releasesDir "pack"
$buildDir    = Join-Path $repo "build"
$artefacts   = Join-Path $buildDir "CircleChord_artefacts\Release"
$cmake       = "E:\VisualStudio\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

# ---- 1. 版本号：优先取参数，否则读 CMakeLists.txt 里 juce_add_plugin 的 VERSION ----
if ([string]::IsNullOrWhiteSpace($Version))
{
    $line = Select-String -LiteralPath (Join-Path $repo "CMakeLists.txt") `
                          -Pattern '^\s*VERSION\s+(\d+\.\d+\.\d+)' | Select-Object -First 1
    if ($null -eq $line) { throw "CMakeLists.txt 里找不到 VERSION x.y.z" }
    $Version = $line.Matches[0].Groups[1].Value
}
Write-Host "version: $Version"

# ---- 2. 模板检查 ----
foreach ($f in @("README_zh.txt", "README_en.txt", "LICENSE.txt", "FONTS-LICENSE.txt"))
{
    if (-not (Test-Path -LiteralPath (Join-Path $packDir $f)))
    { throw "缺少打包模板：Releases\pack\$f" }
}

# ---- 3. 编译 ----
if (-not $SkipBuild)
{
    if (Get-Process CircleChord -ErrorAction SilentlyContinue) { Stop-Process -Name CircleChord -Force }
    Start-Sleep -Milliseconds 800
    foreach ($target in @("CircleChord_VST3", "CircleChord_Standalone"))
    {
        Write-Host "building $target ..."
        & $cmake --build $buildDir --config Release --target $target
        if ($LASTEXITCODE -ne 0) { throw "编译失败：$target" }
    }
}

$vst3 = Join-Path $artefacts "VST3\CircleChord.vst3"
$exe  = Join-Path $artefacts "Standalone\CircleChord.exe"
foreach ($p in @($vst3, $exe))
{
    if (-not (Test-Path -LiteralPath $p)) { throw "找不到构建产物：$p" }
}

# ---- 4. 暂存 ----
$stage = Join-Path $buildDir "pack_v$Version"
if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
New-Item -ItemType Directory -Path $stage | Out-Null

Copy-Item -LiteralPath $vst3 -Destination (Join-Path $stage "CircleChord.vst3") -Recurse
Copy-Item -LiteralPath $exe  -Destination (Join-Path $stage "CircleChord_Standalone.exe")
Copy-Item -LiteralPath (Join-Path $packDir "LICENSE.txt")       -Destination $stage
Copy-Item -LiteralPath (Join-Path $packDir "FONTS-LICENSE.txt") -Destination $stage

$readme = Get-Content -LiteralPath (Join-Path $packDir "README_zh.txt") -Raw -Encoding UTF8
$readme = $readme.Replace("{{VERSION}}", $Version)
# 用无 BOM 的 UTF-8 写出，避免记事本以外的地方看到 BOM
[System.IO.File]::WriteAllText((Join-Path $stage "README.txt"), $readme,
                               (New-Object System.Text.UTF8Encoding($false)))

$readmeEn = Get-Content -LiteralPath (Join-Path $packDir "README_en.txt") -Raw -Encoding UTF8
$readmeEn = $readmeEn.Replace("{{VERSION}}", $Version)
[System.IO.File]::WriteAllText((Join-Path $stage "README_EN.txt"), $readmeEn,
                               (New-Object System.Text.UTF8Encoding($false)))

# ---- 5. 压缩 ----
$zipPath = Join-Path $releasesDir "CircleChord_vst3_win_msvc_v$Version.zip"
if (Test-Path -LiteralPath $zipPath) { Remove-Item -LiteralPath $zipPath -Force }
Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zipPath -CompressionLevel Optimal

Remove-Item -LiteralPath $stage -Recurse -Force

Get-Item -LiteralPath $zipPath | Select-Object Name, Length, LastWriteTime