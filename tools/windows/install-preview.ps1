#Requires -Version 7.0
[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$IsWindows) { throw '此预览包适用于 Windows。' }
Import-Module Appx -UseWindowsPowerShell -WarningAction SilentlyContinue

$manifestPath = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot 'App/AppxManifest.xml')).Path
[xml]$manifest = Get-Content -LiteralPath $manifestPath -Raw
$ns = [Xml.XmlNamespaceManager]::new($manifest.NameTable)
$ns.AddNamespace('p', $manifest.DocumentElement.NamespaceURI)
$identity = $manifest.SelectSingleNode('/p:Package/p:Identity', $ns)
$architecture = $identity.GetAttribute('ProcessorArchitecture')
if ([Runtime.InteropServices.RuntimeInformation]::OSArchitecture.ToString() -ne $architecture) {
    throw "此预览包适用于 Windows $architecture。"
}

$dependencies = @($manifest.SelectNodes('/p:Package/p:Dependencies/p:PackageDependency', $ns))
foreach ($dependency in ($dependencies | Sort-Object { $_.GetAttribute('Name') })) {
    $name = $dependency.GetAttribute('Name')
    $publisher = $dependency.GetAttribute('Publisher')
    $minimumVersion = [version]$dependency.GetAttribute('MinVersion')
    $installed = Get-AppxPackage -Name $name | Where-Object {
        $_.Architecture -eq $architecture -and $_.Publisher -eq $publisher -and [version]$_.Version -ge $minimumVersion
    }
    if ($installed) { continue }
    $file = @(Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'Dependencies') -File | Where-Object BaseName -eq $name)
    if ($file.Count -ne 1) { throw "缺少框架包：$name。请重新解压完整预览包。" }
    Add-AppxPackage -Path $file[0].FullName
}

Add-AppxPackage -Register $manifestPath
Write-Host '注册完成。请从开始菜单打开 CP Editor Native，并保留此解压目录。'
