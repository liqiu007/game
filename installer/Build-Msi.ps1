# 由 build-release.ps1 在编译和自测通过后调用。WiX 只供打包使用，玩家无需安装。
param([Parameter(Mandatory)][ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version)
$ErrorActionPreference = 'Stop'
$work = Join-Path $PSScriptRoot '..\build\msi'
$feed = New-Item -ItemType Directory -Force "$work\feed"
Add-Type -AssemblyName System.IO.Compression.FileSystem

# 使用固定版本的 NuGet 包。解压之前先核对包内容，不修改全局工具或 NuGet 配置。
function Expand-WixPackage([string]$Name, [string]$Checksum) {
    $file = "$Name.5.0.2.nupkg"
    $package = Join-Path $feed.FullName $file
    if (!(Test-Path -LiteralPath $package)) {
        Invoke-WebRequest "https://api.nuget.org/v3-flatcontainer/$Name/5.0.2/$file" -OutFile $package -UseBasicParsing
    }
    if ((Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash -ne $Checksum) {
        throw "校验失败，请检查缓存文件 $package"
    }
    $folder = Join-Path $stage.FullName $Name
    [IO.Compression.ZipFile]::ExtractToDirectory($package, $folder)
    return $folder
}

# 临时目录和调试符号放在 build 中，dist 中只交付可直接安装的单个 MSI。
$stage = New-Item -ItemType Directory (Join-Path $work ([guid]::NewGuid().ToString('N')))
$oldTemp, $oldTmp, $oldRoll = $env:TEMP, $env:TMP, $env:DOTNET_ROLL_FORWARD
try {
    $env:TEMP = $env:TMP = $stage.FullName
    $env:DOTNET_ROLL_FORWARD = 'Major'
    $wix = Expand-WixPackage 'wix' 'F30EF0C74E2A986126539C5780BE93AC24E8136EAF723B1937B26272703AE173'
    $ui = Expand-WixPackage 'wixtoolset.ui.wixext' '5EF2C707614B9F70B6BBADD2D4ABCB4124EFEE215E9B16BFBC80113079A604C7'
    $msi = Join-Path $stage.FullName 'Game.msi'
    & "$wix\tools\net6.0\any\wix.exe" build installer/Game.wxs -arch x64 -culture zh-CN -ext "$ui\wixext5\WixToolset.UI.wixext.dll" -d "Version=$Version" -o $msi
    if ($LASTEXITCODE -ne 0) { throw '生成 MSI 失败，请检查 WiX 输出和 .NET 运行环境。' }
    $output = "dist\极限试炼-v$Version-x64.msi"
    Copy-Item -LiteralPath $msi -Destination $output -Force
    Get-FileHash -LiteralPath $output -Algorithm SHA256
    Write-Host "安装包已生成 $output"
} finally {
    $env:TEMP, $env:TMP, $env:DOTNET_ROLL_FORWARD = $oldTemp, $oldTmp, $oldRoll
}
