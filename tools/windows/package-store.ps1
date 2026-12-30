#Requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)][ValidatePattern('^[a-zA-Z0-9.-]{3,50}$')][string]$IdentityName,
    [Parameter(Mandatory)][ValidatePattern('^CN=.+')][string]$Publisher,
    [Parameter(Mandatory)][ValidateNotNullOrEmpty()][string]$PublisherDisplayName,
    [Parameter(Mandatory)][version]$StoreVersion
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$IsWindows -or $StoreVersion.Major -lt 1 -or $StoreVersion.Revision -ne 0 -or
    [Math]::Max($StoreVersion.Build, [Math]::Max($StoreVersion.Major,$StoreVersion.Minor)) -gt 65535) {
    throw '请在 Windows 上指定四段商店版本，首段非零、末段为零，每段不超过 65535。'
}
$root = [IO.Path]::GetFullPath("$PSScriptRoot/../..")
$build = "$root/out/windows/x64/Release"
[xml]$source = Get-Content "$root/apps/windows/CPEditorNativeWindows/Package.appxmanifest" -Raw
$tag = 'v' + ([version]$source.Package.Identity.Version).ToString(3)
$release = "$root/out/releases/$tag"
$work = "$root/out/store/$tag/$([guid]::NewGuid().ToString('N'))"
New-Item -ItemType Directory -Path $work | Out-Null
$layout = "$work/App"
$line = Get-Content "$release/SHA256SUMS.txt" | Where-Object { $_.EndsWith("-$tag-windows-x64.zip") }
if ($line -notmatch '^([0-9a-f]{64})  ([\w.-]+\.zip)$') { throw '找不到 Windows 预览包记录。' }
$archive = "$release/$($Matches[2])"
if ((Get-FileHash $archive).Hash -ne $Matches[1]) { throw '预览包校验失败。' }
[IO.Compression.ZipFile]::ExtractToDirectory($archive, $work)
Copy-Item "$work/Licenses/*", "$work/LICENSE", "$work/THIRD_PARTY_NOTICES.md", "$root/docs/privacy-windows.md" "$layout/Licenses/"
[xml]$doc = Get-Content "$layout/AppxManifest.xml" -Raw
$id = $doc.Package.Identity
if ($id.Version -ne $source.Package.Identity.Version -or $id.ProcessorArchitecture -ne 'x64') { throw '源包版本或架构不匹配。' }
$id.SetAttribute('Name',$IdentityName)
$id.SetAttribute('Publisher',$Publisher)
$id.SetAttribute('Version',$StoreVersion.ToString())
$doc.Package.Properties.PublisherDisplayName = $PublisherDisplayName
$doc.Save("$layout/AppxManifest.xml")
$sdk = (Get-ChildItem "${env:ProgramFiles(x86)}/Windows Kits/10/bin/*/x64/makeappx.exe" |
    Sort-Object { [version]$_.Directory.Parent.Name } -Descending | Select-Object -First 1).DirectoryName
$PSNativeCommandUseErrorActionPreference = $true
# 商店的资源映射名必须与商店身份一致，保留原始预览布局供旁加载。
$config = "$build/obj/CPEditorNativeWindows/priconfig.xml"
& "$sdk/makepri.exe" new /pr $layout /cf $config /in $IdentityName /of "$layout/resources.pri" /o
& "$sdk/makepri.exe" dump /if "$layout/resources.pri" /of "$work/pri.xml" /dt detailed
[xml]$pri = Get-Content "$work/pri.xml" -Raw
if (!$pri.SelectSingleNode("//ResourceMap[@name='$IdentityName']//NamedResource[@name='PackageDisplayName']//Value[text()='AC++']")) {
    throw '商店资源索引或产品名称不匹配。'
}
$package = "$work/ACpp-$StoreVersion-x64.msix"
& "$sdk/makeappx.exe" pack /d $layout /p $package /o
& "$sdk/makeappx.exe" unpack /p $package /d "$work/check"
Get-FileHash $package
