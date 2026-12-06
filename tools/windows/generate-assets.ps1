#Requires -Version 7.0
[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $IsWindows) { throw '请在 Windows 主机生成应用图标资源。' }

Add-Type -AssemblyName System.Drawing.Common
$repository = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$sourcePath = Join-Path $repository 'docs/branding/cpeditor-native-winui3-badged.png'
$assetRoot = Join-Path $repository 'apps/windows/CPEditorNativeWindows/Assets'
$assets = @(
    @{ stem = 'StoreLogo'; width = 50; height = 50; scale = 1.0 }
    @{ stem = 'Square44x44Logo'; width = 44; height = 44; scales = @(100, 200); scale = 1.0 }
    @{ stem = 'Square150x150Logo'; width = 150; height = 150; scales = @(100, 200); scale = 0.68 }
    @{ stem = 'Wide310x150Logo'; width = 310; height = 150; scales = @(200); scale = 0.68 }
    @{ stem = 'SplashScreen'; width = 620; height = 300; scales = @(200); scale = 0.55 }
)
$iconSizes = @(16, 24, 32, 48, 256)
$targetForms = @('', '_altform-unplated', '_altform-lightunplated')

function New-LogoPng([Drawing.Image] $Source, [int] $Width, [int] $Height, [double] $Scale) {
    $canvas = [Drawing.Bitmap]::new($Width, $Height, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
    try {
        $graphics = [Drawing.Graphics]::FromImage($canvas)
        try {
            $graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $graphics.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
            $size = [int]([Math]::Min($Width, $Height) * $Scale)
            $rectangle = [Drawing.Rectangle]::new(($Width - $size) / 2, ($Height - $size) / 2, $size, $size)
            $graphics.DrawImage($Source, $rectangle)
        } finally {
            $graphics.Dispose()
        }
        $stream = [IO.MemoryStream]::new()
        try {
            $canvas.Save($stream, [Drawing.Imaging.ImageFormat]::Png)
            return ,$stream.ToArray()
        } finally {
            $stream.Dispose()
        }
    } finally {
        $canvas.Dispose()
    }
}

$source = [Drawing.Bitmap]::new($sourcePath)
try {
    foreach ($asset in $assets) {
        if ($asset.ContainsKey('scales')) {
            foreach ($scale in $asset.scales) {
                $png = New-LogoPng $source ($asset.width * $scale / 100) ($asset.height * $scale / 100) $asset.scale
                [IO.File]::WriteAllBytes((Join-Path $assetRoot "$($asset.stem).scale-$scale.png"), $png)
            }
        } else {
            $png = New-LogoPng $source $asset.width $asset.height $asset.scale
            [IO.File]::WriteAllBytes((Join-Path $assetRoot "$($asset.stem).png"), $png)
        }
    }

    $icons = foreach ($size in $iconSizes) {
        $png = New-LogoPng $source $size $size 1.0
        foreach ($form in $targetForms) {
            [IO.File]::WriteAllBytes((Join-Path $assetRoot "Square44x44Logo.targetsize-$size$form.png"), $png)
        }
        [pscustomobject]@{ Size = $size; Png = $png }
    }
} finally {
    $source.Dispose()
}

# ICO directory records and their PNG payloads use the same target-size images as the shell package.
$file = [IO.File]::Create((Join-Path $assetRoot 'AppIcon.ico'))
try {
    $writer = [IO.BinaryWriter]::new($file)
    try {
        $writer.Write([UInt16]0) # Reserved
        $writer.Write([UInt16]1) # Icon file
        $writer.Write([UInt16]$icons.Count)
        $offset = 6 + 16 * $icons.Count
        foreach ($icon in $icons) {
            $dimension = [byte]($icon.Size % 256) # A dimension byte of zero represents 256 pixels.
            $writer.Write($dimension)
            $writer.Write($dimension)
            $writer.Write([UInt16]0) # Palette size and reserved
            $writer.Write([UInt16]1) # Color planes
            $writer.Write([UInt16]32)
            $writer.Write([UInt32]$icon.Png.Length)
            $writer.Write([UInt32]$offset)
            $offset += $icon.Png.Length
        }
        foreach ($icon in $icons) {
            $writer.Write($icon.Png)
        }
    } finally {
        $writer.Dispose()
    }
} finally {
    $file.Dispose()
}
