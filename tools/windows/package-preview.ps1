#Requires -Version 7.0
[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (!$IsWindows) { throw '请在 Windows 主机打包此预览。' }

$repository = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$windows = Join-Path $repository 'apps/windows'
$project = Join-Path $windows 'CPEditorNativeWindows'
$build = Join-Path $repository 'out/windows/x64/Release'
$report = Get-Content -LiteralPath (Join-Path $build 'verification-report.json') -Raw | ConvertFrom-Json
if (!$report.automatedPassed -or $report.configuration -ne 'Release' -or $report.platform -ne 'x64') {
    throw '请先通过 Release x64 的 tools/windows/verify.ps1。'
}

[xml]$projectManifest = Get-Content -LiteralPath (Join-Path $project 'Package.appxmanifest') -Raw
$packageVersion = [version]$projectManifest.Package.Identity.Version
$tag = "v$($packageVersion.ToString(3))"
[xml]$strings = Get-Content -LiteralPath (Join-Path $project 'Strings/en-US/Resources.resw') -Raw
$productName = $strings.SelectSingleNode("/root/data[@name='PackageDisplayName']/value").InnerText
$fileStem = $productName.Replace('+', 'p')
$name = "$fileStem-$tag-windows-x64.zip"
$output = Join-Path $repository "out/releases/$tag"
$staging = Join-Path $output "staging-$([guid]::NewGuid().ToString('N'))"
$layout = Join-Path $staging 'App'
$dependencies = Join-Path $staging 'Dependencies'
New-Item -ItemType Directory -Path $layout, $dependencies | Out-Null

[xml]$recipe = Get-Content -LiteralPath (Join-Path $build 'CPEditorNativeWindows.build.appxrecipe') -Raw
$ns = [Xml.XmlNamespaceManager]::new($recipe.NameTable)
$ns.AddNamespace('m', $recipe.DocumentElement.NamespaceURI)
$layoutPrefix = $layout + [IO.Path]::DirectorySeparatorChar
foreach ($node in $recipe.SelectNodes('//m:AppXManifest | //m:AppxPackagedFile', $ns)) {
    $relative = $node.SelectSingleNode('m:PackagePath', $ns)
    if (!$relative -or [string]::IsNullOrWhiteSpace($relative.InnerText)) { continue }
    $destination = [IO.Path]::GetFullPath([Uri]::UnescapeDataString($relative.InnerText.Trim()), $layout)
    if (!$destination.StartsWith($layoutPrefix, [StringComparison]::OrdinalIgnoreCase)) { throw "无效的打包路径：$relative" }
    $source = [Uri]::UnescapeDataString($node.GetAttribute('Include'))
    if ($destination -eq (Join-Path $layout 'Toolchains/cpp-msvc.json')) {
        # The build profile contains local compiler paths. Runtime discovery starts from the checked-in defaults.
        $source = Join-Path $PSScriptRoot 'profiles/cpp-msvc.json'
    }
    New-Item -ItemType Directory -Path (Split-Path -Parent $destination) -Force | Out-Null
    Copy-Item -LiteralPath $source -Destination $destination
}

[xml]$manifest = Get-Content -LiteralPath (Join-Path $layout 'AppxManifest.xml') -Raw
if ($manifest.Package.Identity.Version -ne $packageVersion.ToString() -or $manifest.Package.Identity.ProcessorArchitecture -ne 'x64') {
    throw '构建清单的版本或架构与发布目标不符。'
}
$resolved = $recipe.SelectNodes('//m:ResolvedSDKReference[m:Architecture="x64"]', $ns)
foreach ($dependency in $manifest.Package.Dependencies.PackageDependency) {
    $matches = @($resolved | Where-Object { $_.SelectSingleNode('m:Name', $ns).InnerText -eq $dependency.Name })
    if ($matches.Count -ne 1) { throw "无法唯一确定框架包：$($dependency.Name)" }
    $source = [Uri]::UnescapeDataString($matches[0].SelectSingleNode('m:AppxLocation', $ns).InnerText)
    $signature = Get-AuthenticodeSignature -LiteralPath $source
    if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -ne $dependency.Publisher) {
        throw "框架包签名校验失败：$($dependency.Name)（$($signature.Status)）"
    }
    Copy-Item -LiteralPath $source -Destination (Join-Path $dependencies ($dependency.Name + [IO.Path]::GetExtension($source)))
}

[xml]$packages = Get-Content -LiteralPath (Join-Path $project 'packages.config') -Raw
$licenses = Join-Path $staging 'Licenses'
New-Item -ItemType Directory -Path $licenses | Out-Null
foreach ($package in ($packages.packages.package | Where-Object id -in 'Microsoft.WindowsAppSDK', 'Microsoft.Web.WebView2')) {
    $folder = Join-Path $windows "packages/$($package.id).$($package.version)"
    foreach ($file in 'LICENSE.txt', 'NOTICE.txt') {
        Copy-Item -LiteralPath (Join-Path $folder $file) -Destination (Join-Path $licenses "$($package.id)-$file")
    }
}
Copy-Item -LiteralPath (Join-Path $repository 'third_party/json/LICENSE.MIT') -Destination (Join-Path $licenses 'nlohmann-json.MIT.txt')
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'install-preview.ps1') -Destination (Join-Path $staging 'Install.ps1')
Copy-Item -LiteralPath (Join-Path $repository 'LICENSE'), (Join-Path $repository 'THIRD_PARTY_NOTICES.md') -Destination $staging
Copy-Item -LiteralPath (Join-Path $repository "docs/releases/$tag.md") -Destination (Join-Path $staging 'README.md')
Copy-Item -Path (Join-Path $repository 'third_party/licenses/*.txt') -Destination $licenses
$archive = Join-Path $output $name
$temporaryArchive = "$staging.zip"
[IO.Compression.ZipFile]::CreateFromDirectory($staging, $temporaryArchive, [IO.Compression.CompressionLevel]::Optimal, $false)
Move-Item -LiteralPath $temporaryArchive -Destination $archive -Force
$hash = (Get-FileHash -Algorithm SHA256 -LiteralPath $archive).Hash.ToLowerInvariant()
"$hash  $name" | Set-Content -LiteralPath (Join-Path $output 'SHA256SUMS.txt') -Encoding ascii
Write-Host "已生成 $archive"
