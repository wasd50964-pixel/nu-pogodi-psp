# Generates src/font_data.h: a 512x512 RGBA glyph atlas + metrics.
# Requires Windows PowerShell 5.1+ (System.Drawing). Run from repo root:
#   powershell -ExecutionPolicy Bypass -File tools/gen_font.ps1
# The script is pure ASCII: the charset is assembled from code points.
#
# Each glyph is rendered into its own bitmap, cropped to its exact ink box and
# packed into the atlas with a small gap. This keeps metrics tight (no giant
# advances from neighbouring cells) and avoids ink bleeding between glyphs.

$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Drawing

$root = Split-Path -Parent $PSScriptRoot
$outPath = Join-Path $root "src\font_data.h"

$texW = 512
$texH = 512
$fontPx = 36
$pad = 2
$measureSize = 96

# ---- charset ---------------------------------------------------------------
$chars = New-Object System.Collections.Generic.List[char]
for ($c = 0x30; $c -le 0x39; $c++) { $chars.Add([char]$c) }   # 0-9
for ($c = 0x41; $c -le 0x5A; $c++) { $chars.Add([char]$c) }   # A-Z
for ($c = 0x410; $c -le 0x42F; $c++) { $chars.Add([char]$c) } # Cyrillic upper
$chars.Add([char]0x401)                                        # Yo upper
for ($c = 0x430; $c -le 0x44F; $c++) { $chars.Add([char]$c) } # Cyrillic lower
$chars.Add([char]0x451)                                        # yo lower
$punct = @(0x21, 0x2C, 0x2E, 0x2D, 0x3A, 0x3B, 0x3F, 0x28, 0x29, 0x2B, 0x2F, 0x25, 0xAB, 0xBB, 0x2014, 0x2026, 0x2116)
foreach ($p in $punct) { $chars.Add([char]$p) }

# ---- shared drawing objects ------------------------------------------------
$font = New-Object System.Drawing.Font("Arial", [single]$fontPx, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::White)
$fmt = [System.Drawing.StringFormat]::GenericTypographic
$fmt.FormatFlags = $fmt.FormatFlags -bor [System.Drawing.StringFormatFlags]::NoClip

function Get-InkBox([System.Drawing.Bitmap]$bmp) {
    $rect = New-Object System.Drawing.Rectangle(0, 0, $bmp.Width, $bmp.Height)
    $data = $bmp.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $stride = $data.Stride
    $bytes = New-Object byte[] ($stride * $bmp.Height)
    [System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $bytes, 0, $bytes.Length)
    $bmp.UnlockBits($data)

    $minX = 9999; $minY = 9999; $maxX = -1; $maxY = -1
    for ($yy = 0; $yy -lt $bmp.Height; $yy++) {
        $rowBase = $yy * $stride
        for ($xx = 0; $xx -lt $bmp.Width; $xx++) {
            if ($bytes[$rowBase + $xx * 4 + 3] -gt 8) {
                if ($xx -lt $minX) { $minX = $xx }
                if ($xx -gt $maxX) { $maxX = $xx }
                if ($yy -lt $minY) { $minY = $yy }
                if ($yy -gt $maxY) { $maxY = $yy }
            }
        }
    }
    return @($minX, $minY, $maxX, $maxY)
}

# ---- pass 1: measure every glyph -------------------------------------------
$glyphs = New-Object System.Collections.Generic.List[object]

for ($i = 0; $i -lt $chars.Count; $i++) {
    $ch = $chars[$i]
    $tmp = New-Object System.Drawing.Bitmap($measureSize, $measureSize, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [System.Drawing.Graphics]::FromImage($tmp)
    $g.Clear([System.Drawing.Color]::Transparent)
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAlias
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.DrawString([string]$ch, $font, $brush, 8.0, 8.0, $fmt)
    $g.Dispose()

    $box = Get-InkBox $tmp
    if ($box[2] -lt 0) {
        $tmp.Dispose()
        continue
    }

    $inkX0 = $box[0]; $inkY0 = $box[1]; $inkX1 = $box[2]; $inkY1 = $box[3]
    $cw = $inkX1 - $inkX0 + 1
    $chh = $inkY1 - $inkY0 + 1

    $cropRect = New-Object System.Drawing.Rectangle($inkX0, $inkY0, $cw, $chh)
    $crop = $tmp.Clone($cropRect, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $tmp.Dispose()

    $glyphs.Add([pscustomobject]@{
        Cp    = [int]$ch
        W     = $cw
        H     = $chh
        InkY0 = $inkY0
        InkY1 = $inkY1
        Bitmap = $crop
        Px    = 0
        Py    = 0
    })
}

# ---- baseline from Cyrillic capital "Н" ------------------------------------
$nGlyph = $glyphs | Where-Object { $_.Cp -eq 0x41D } | Select-Object -First 1
if ($null -eq $nGlyph) { throw "baseline glyph not found" }
$baseline = $nGlyph.InkY1
Write-Host "baseline (ink bottom of U+041D) = $baseline"

# ---- pass 2: shelf packing --------------------------------------------------
$shelfX = 1
$shelfY = 1
$shelfH = 0

foreach ($gl in $glyphs) {
    if ($shelfX + $gl.W + 1 -gt $texW) {
        $shelfX = 1
        $shelfY = $shelfY + $shelfH + $pad
        $shelfH = 0
    }
    if ($shelfY + $gl.H + 1 -gt $texH) {
        throw "font atlas is full"
    }
    $gl.Px = $shelfX
    $gl.Py = $shelfY
    $shelfX = $shelfX + $gl.W + $pad
    if ($gl.H -gt $shelfH) { $shelfH = $gl.H }
}

$atlas = New-Object System.Drawing.Bitmap($texW, $texH, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$ag = [System.Drawing.Graphics]::FromImage($atlas)
$ag.Clear([System.Drawing.Color]::Transparent)
foreach ($gl in $glyphs) {
    $ag.DrawImageUnscaled($gl.Bitmap, $gl.Px, $gl.Py)
}
$ag.Dispose()

# Preview for quick visual checks (not used by the build).
$preview = New-Object System.Drawing.Bitmap(($texW * 2), ($texH * 2))
$pg = [System.Drawing.Graphics]::FromImage($preview)
$pg.Clear([System.Drawing.Color]::FromArgb(24, 24, 32))
$pg.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
$pg.DrawImage($atlas, 0, 0, $texW * 2, $texH * 2)
$pg.Dispose()
$preview.Save((Join-Path $root "tools\font_atlas_preview.png"), [System.Drawing.Imaging.ImageFormat]::Png)
$preview.Dispose()

# ---- read atlas pixels ------------------------------------------------------
$rect = New-Object System.Drawing.Rectangle(0, 0, $texW, $texH)
$data = $atlas.LockBits($rect, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$stride = $data.Stride
$bytes = New-Object byte[] ($stride * $texH)
[System.Runtime.InteropServices.Marshal]::Copy($data.Scan0, $bytes, 0, $bytes.Length)
$atlas.UnlockBits($data)
$atlas.Dispose()

# ---- write header -----------------------------------------------------------
$sw = New-Object System.IO.StreamWriter($outPath, $false, [System.Text.Encoding]::ASCII)

$sw.WriteLine("/* Generated by tools/gen_font.ps1 - do not edit by hand. */")
$sw.WriteLine("#ifndef FONT_DATA_H")
$sw.WriteLine("#define FONT_DATA_H")
$sw.WriteLine("")
$sw.WriteLine("#include <psptypes.h>")
$sw.WriteLine("")
$sw.WriteLine("#define FONT_ATLAS_W $texW")
$sw.WriteLine("#define FONT_ATLAS_H $texH")
$sw.WriteLine("#define FONT_BASELINE $baseline")
$sw.WriteLine("#define FONT_SPACE_ADV 10")
$sw.WriteLine("#define FONT_GLYPH_COUNT $($glyphs.Count)")
$sw.WriteLine("")
$sw.WriteLine("typedef struct {")
$sw.WriteLine("    u16 cp;")
$sw.WriteLine("    u8 w, h;")
$sw.WriteLine("    s8 dy;")
$sw.WriteLine("    u8 adv;")
$sw.WriteLine("    u16 u0, v0, u1, v1;")
$sw.WriteLine("} FontGlyph;")
$sw.WriteLine("")
$sw.WriteLine("static const FontGlyph font_glyphs[FONT_GLYPH_COUNT] = {")
foreach ($gl in $glyphs) {
    $w = [int]$gl.W
    $h = [int]$gl.H
    $dy = [int]$gl.InkY0 - $baseline
    if ($dy -lt -128) { $dy = -128 }
    if ($dy -gt 127) { $dy = 127 }
    $adv = $w + 2
    if ($adv -gt 255) { $adv = 255 }
    $cp = [int]$gl.Cp
    $u0 = [int]$gl.Px
    $v0 = [int]$gl.Py
    $u1 = [int]$gl.Px + $w
    $v1 = [int]$gl.Py + $h
    $sw.WriteLine(("    {{ 0x{0:X4}, {1}, {2}, {3}, {4}, {5}, {6}, {7}, {8} }}," -f $cp, $w, $h, $dy, $adv, $u0, $v0, $u1, $v1))
}
$sw.WriteLine("};")
$sw.WriteLine("")
$sw.WriteLine("static const unsigned int __attribute__((aligned(16))) font_atlas[FONT_ATLAS_W * FONT_ATLAS_H] = {")

$sb = New-Object System.Text.StringBuilder(256)
$colIdx = 0
for ($y = 0; $y -lt $texH; $y++) {
    $rowBase = $y * $stride
    for ($x = 0; $x -lt $texW; $x++) {
        $a = $bytes[$rowBase + $x * 4 + 3]
        if ($a -gt 0) {
            $v = [uint64]$a * 16777216 + 16777215
            [void]$sb.Append("0x")
            [void]$sb.Append($v.ToString("X8"))
        } else {
            [void]$sb.Append("0x00000000")
        }
        $colIdx++
        if ($colIdx -eq 8) {
            $sw.WriteLine($sb.ToString() + ",")
            [void]$sb.Clear()
            $colIdx = 0
        } else {
            [void]$sb.Append(", ")
        }
    }
}

$sw.WriteLine("};")
$sw.WriteLine("")
$sw.WriteLine("#endif")
$sw.Close()

foreach ($gl in $glyphs) { $gl.Bitmap.Dispose() }

Write-Host "font_data.h written: $($glyphs.Count) glyphs, baseline=$baseline, out=$outPath"
$probe = @(0x413, 0x422, 0x41E, 0x420, 0x410, 0x416)
foreach ($cp in $probe) {
    $gl = $glyphs | Where-Object { $_.Cp -eq $cp } | Select-Object -First 1
    if ($gl) {
        Write-Host ("  U+{0:X4}: w={1} h={2} adv={3} dy={4}" -f $cp, $gl.W, $gl.H, ($gl.W + 2), ($gl.InkY0 - $baseline))
    }
}
