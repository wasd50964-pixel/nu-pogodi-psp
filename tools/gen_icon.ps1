# Generates assets/icon0.png (144x80) for the PSP XMB icon.
# Pure ASCII script: Cyrillic title is assembled from code points.
# Run: powershell -ExecutionPolicy Bypass -File tools/gen_icon.ps1

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$root = Split-Path -Parent $PSScriptRoot
$assets = Join-Path $root "assets"
if (-not (Test-Path $assets)) { New-Item -ItemType Directory -Path $assets | Out-Null }
$out = Join-Path $assets "icon0.png"

$W = 144
$H = 80

$bmp = New-Object System.Drawing.Bitmap($W, $H, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::HighQuality

function Col([int]$r, [int]$gg, [int]$b, [int]$a = 255) {
    return [System.Drawing.Color]::FromArgb($a, $r, $gg, $b)
}
function Br($c) { return New-Object System.Drawing.SolidBrush($c) }

# sky
$skyRect = New-Object System.Drawing.Rectangle(0, 0, $W, 63)
$sky = New-Object System.Drawing.Drawing2D.LinearGradientBrush($skyRect, (Col 79 195 247), (Col 224 247 250), 90)
$g.FillRectangle($sky, $skyRect)

# sun
$g.FillEllipse((Br (Col 255 213 79)), 121, 5, 15, 15)
$g.FillEllipse((Br (Col 255 241 118)), 124, 8, 8, 8)

# hills
$g.FillEllipse((Br (Col 165 214 167)), 62, 42, 96, 42)
$g.FillEllipse((Br (Col 129 199 132)), -24, 48, 86, 38)

# grass
$grassRect = New-Object System.Drawing.Rectangle(0, 62, $W, 18)
$grass = New-Object System.Drawing.Drawing2D.LinearGradientBrush($grassRect, (Col 139 195 74), (Col 85 139 47), 90)
$g.FillRectangle($grass, $grassRect)
$g.FillRectangle((Br (Col 174 213 129)), 0, 61, $W, 1)

# ---- wolf (left) -----------------------------------------------------------
$fur = Br (Col 144 164 174)
$furDark = Br (Col 120 144 156)
$furLight = Br (Col 207 216 220)
$ink = Br (Col 38 50 56)
$white = Br (Col 255 255 255)

# ears
$ptsL = [System.Drawing.Point[]]@(
    (New-Object System.Drawing.Point(16, 44)),
    (New-Object System.Drawing.Point(15, 22)),
    (New-Object System.Drawing.Point(29, 37)))
$ptsR = [System.Drawing.Point[]]@(
    (New-Object System.Drawing.Point(40, 44)),
    (New-Object System.Drawing.Point(41, 22)),
    (New-Object System.Drawing.Point(27, 37)))
$g.FillPolygon($fur, $ptsL)
$g.FillPolygon($fur, $ptsR)
$ptsLIn = [System.Drawing.Point[]]@(
    (New-Object System.Drawing.Point(18, 41)),
    (New-Object System.Drawing.Point(17, 27)),
    (New-Object System.Drawing.Point(26, 37)))
$ptsRIn = [System.Drawing.Point[]]@(
    (New-Object System.Drawing.Point(38, 41)),
    (New-Object System.Drawing.Point(39, 27)),
    (New-Object System.Drawing.Point(30, 37)))
$g.FillPolygon($furDark, $ptsLIn)
$g.FillPolygon($furDark, $ptsRIn)

# head
$g.FillEllipse($fur, 13, 35, 30, 30)
# muzzle
$g.FillEllipse($furLight, 19, 49, 18, 13)
# nose
$g.FillEllipse($ink, 24, 51, 8, 6)
# eyes
$g.FillEllipse($white, 18, 43, 8, 10)
$g.FillEllipse($white, 30, 43, 8, 10)
$g.FillEllipse($ink, 21, 45, 4, 5)
$g.FillEllipse($ink, 34, 45, 4, 5)
# eyebrows
$penBrow = New-Object System.Drawing.Pen((Col 96 125 139), 1.6)
$g.DrawLine($penBrow, 17, 42, 25, 40)
$g.DrawLine($penBrow, 39, 42, 31, 40)

# ---- egg (center) ----------------------------------------------------------
$eggShade = Br (Col 255 224 130)
$eggBase = Br (Col 255 253 231)
$g.FillEllipse($eggShade, 60, 45, 20, 25)
$g.FillEllipse($eggBase, 62, 44, 20, 25)
$g.FillEllipse($eggShade, 68, 56, 11, 11)
$g.FillEllipse((Br (Col 255 255 255)), 66, 48, 6, 8)

# ---- chicken (right) -------------------------------------------------------
$orange = New-Object System.Drawing.Pen((Col 251 140 0), 2)
$g.DrawLine($orange, 115, 56, 115, 66)
$g.DrawLine($orange, 121, 56, 121, 66)
$g.DrawLine($orange, 115, 66, 112, 68)
$g.DrawLine($orange, 115, 66, 118, 68)
$g.DrawLine($orange, 121, 66, 118, 68)
$g.DrawLine($orange, 121, 66, 124, 68)

$penBody = New-Object System.Drawing.Pen((Col 207 216 220), 1.2)
$g.FillEllipse($white, 106, 39, 24, 20)
$g.DrawEllipse($penBody, 106, 39, 24, 20)
$g.FillEllipse((Br (Col 238 238 238)), 108, 43, 8, 11)

$g.FillEllipse($white, 111, 30, 14, 14)
$g.DrawEllipse($penBody, 111, 30, 14, 14)

$red = Br (Col 229 57 53)
$g.FillEllipse($red, 111, 26, 4.5, 4.5)
$g.FillEllipse($red, 115, 24, 5, 5)
$g.FillEllipse($red, 119, 26, 4.5, 4.5)

$ptsBeak = [System.Drawing.Point[]]@(
    (New-Object System.Drawing.Point(114, 37)),
    (New-Object System.Drawing.Point(122, 37)),
    (New-Object System.Drawing.Point(118, 42)))
$g.FillPolygon((Br (Col 251 140 0)), $ptsBeak)
$g.FillEllipse($red, 116, 40, 4, 5)
$g.FillEllipse($ink, 113.5, 33.5, 3, 3)
$g.FillEllipse($ink, 119.5, 33.5, 3, 3)

# ---- title -----------------------------------------------------------------
$title = -join ([char[]](0x41D, 0x423, 0x2C, 0x20, 0x41F, 0x41E, 0x413, 0x41E, 0x414, 0x418, 0x21))
$font = New-Object System.Drawing.Font("Arial", [single]15, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$outline = Br (Col 62 39 35)
$main = Br (Col 255 213 79)
$fmt = New-Object System.Drawing.StringFormat
$fmt.Alignment = [System.Drawing.StringAlignment]::Center
$fmt.LineAlignment = [System.Drawing.StringAlignment]::Center
$fmt.FormatFlags = $fmt.FormatFlags -bor [System.Drawing.StringFormatFlags]::NoClip

$rectBase = New-Object System.Drawing.RectangleF(0, 2, $W, 18)
foreach ($off in @(@(-1, 0), @(1, 0), @(0, -1), @(0, 1), @(-1, -1), @(1, -1), @(-1, 1), @(1, 1))) {
    $r = New-Object System.Drawing.RectangleF([single]($off[0]), [single](2 + $off[1]), [single]$W, [single]18)
    $g.DrawString($title, $font, $outline, $r, $fmt)
}
$g.DrawString($title, $font, $main, $rectBase, $fmt)

$g.Dispose()
$bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()

Write-Host "icon written: $out"
