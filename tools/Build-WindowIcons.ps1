param(
    [Parameter(Mandatory)][string]$Source,
    [Parameter(Mandatory)][string]$Logo,
    [Parameter(Mandatory)][string]$OutputDirectory
)

# Preserve the original ICO entries for Explorer. Small uncompressed DIBs let
# USER32 load window icons without decoding the largest PNG at startup.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
function Write-CaptionPixels([Drawing.Bitmap]$Image, [string]$FileName) {
    # FLTK can draw directly from read-only RGBA resource data.
    $pixels = [byte[]]::new(4 * $Image.Width * $Image.Height)
    $i = 0
    for ($y = 0; $y -lt $Image.Height; $y++) {
        for ($x = 0; $x -lt $Image.Width; $x++) {
            $color = $Image.GetPixel($x, $y)
            $pixels[$i++] = $color.R
            $pixels[$i++] = $color.G
            $pixels[$i++] = $color.B
            $pixels[$i++] = $color.A
        }
    }
    [IO.File]::WriteAllBytes((Join-Path $OutputDirectory $FileName), $pixels)
}

$brand = [Drawing.Bitmap]::new($Logo)
$width = [Math]::Max(1, [Math]::Min(260, [int]($brand.Width * 26 / $brand.Height)))
$thumbnail = [Drawing.Bitmap]::new($width, 26)
$g = [Drawing.Graphics]::FromImage($thumbnail)
try {
    $g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::Half
    $g.DrawImage($brand, 0, 0, $width, 26)
    Write-CaptionPixels $thumbnail 'KSwordLogo.rgba'
} finally {
    $g.Dispose()
    $thumbnail.Dispose()
    $brand.Dispose()
}

$bytes = [IO.File]::ReadAllBytes($Source)
$count = [BitConverter]::ToUInt16($bytes, 4)
$sizes = @(16, 32, 48)
for ($i = 0; $i -lt $count; $i++) {
    $width = $bytes[6 + 16 * $i]
    $sizes = @($sizes | Where-Object { $_ -ne $width })
}

$icon = [Drawing.Icon]::new($Source, 256, 256)
# Windows PowerShell's Icon.ToBitmap misreads PNG entries when it uses
# the source stream. Convert from the decoded icon handle instead.
$original = [Drawing.Icon]::FromHandle($icon.Handle).ToBitmap()
$stream = [IO.MemoryStream]::new()
$writer = [IO.BinaryWriter]::new($stream)
try {
    $writer.Write([int]65536)  # reserved = 0, type = 1
    $writer.Write([uint16]($count + $sizes.Count))
    $shift = 16 * $sizes.Count
    for ($i = 0; $i -lt $count; $i++) {
        $entry = 6 + 16 * $i
        $writer.Write($bytes, $entry, 12)
        $writer.Write([uint32]([BitConverter]::ToUInt32($bytes, $entry + 12) + $shift))
    }
    $directory = $stream.Position
    $stream.Position += $shift
    $start = 6 + 16 * $count
    $writer.Write($bytes, $start, $bytes.Length - $start)

    foreach ($size in @($sizes) + @(24)) {
        $image = [Drawing.Bitmap]::new($size, $size)
        $graphics = [Drawing.Graphics]::FromImage($image)
        try {
            $graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $graphics.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::Half
            $graphics.DrawImage($original, 0, 0, $size, $size)
            if ($size -eq 24) {
                Write-CaptionPixels $image 'KSwordCaption.rgba'
                continue
            }
            $offset = $stream.Position
            # BITMAPINFOHEADER, bottom-up BGRA pixels and a DWORD-aligned AND mask.
            foreach ($field in @(40, $size, (2 * $size), 0x00200001, 0, 0, 0, 0, 0, 0)) {
                $writer.Write([int]$field)
            }
            $stride = 4 * [int][Math]::Ceiling($size / 32.0)
            $mask = [byte[]]::new($stride * $size)
            for ($y = 0; $y -lt $size; $y++) {
                for ($x = 0; $x -lt $size; $x++) {
                    $pixel = $image.GetPixel($x, $size - 1 - $y)
                    $writer.Write($pixel.ToArgb())
                    if (!$pixel.A) {
                        $mask[$y * $stride + ($x -shr 3)] = $mask[$y * $stride + ($x -shr 3)] -bor (128 -shr ($x % 8))
                    }
                }
            }
            $writer.Write($mask)
            $end = $stream.Position
            $stream.Position = $directory
            $writer.Write([int]($size * 257))
            $writer.Write([int]0x00200001)
            $writer.Write([int]($end - $offset))
            $writer.Write([int]$offset)
            $directory = $stream.Position
            $stream.Position = $end
        } finally {
            $graphics.Dispose()
            $image.Dispose()
        }
    }
    [IO.File]::WriteAllBytes((Join-Path $OutputDirectory 'KSwordWindow.ico'), $stream.ToArray())
} finally {
    $writer.Dispose()
    $original.Dispose()
    $icon.Dispose()
}
