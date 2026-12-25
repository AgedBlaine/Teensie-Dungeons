$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
. "$PSScriptRoot/SpriteBounds.ps1"
$src=[Drawing.Bitmap]::new("$PSScriptRoot/Icons/consumables.png")
$sheet=[Drawing.Bitmap]::new(960,384)
$g=[Drawing.Graphics]::FromImage($sheet)
try {
    $pixels=Read-Rgba $src
    $g.InterpolationMode='HighQualityBicubic'
    $g.PixelOffsetMode='Half'
    foreach($row in 0..1){
        foreach($col in 0..4){
            $l,$t,$r,$b=[SpriteBounds]::Find($pixels,$src.Width,
                [int]($src.Width*$col/5),[int]($src.Height*$row/2),
                [int]($src.Width*($col+1)/5),[int]($src.Height*($row+1)/2))
            $w=$r-$l+4
            $h=$b-$t+4
            $scale=180/[Math]::Max($w,$h)
            $dest=[Drawing.RectangleF]::new((192*$col+96-$w*$scale/2),(192*$row+96-$h*$scale/2),($w*$scale),($h*$scale))
            $g.DrawImage($src,$dest,[Drawing.RectangleF]::new(($l-2),($t-2),$w,$h),[Drawing.GraphicsUnit]::Pixel)
        }
    }
    $sheet.Save("$PSScriptRoot/../data/Art/consumables.png",[Drawing.Imaging.ImageFormat]::Png)
} finally {$g.Dispose();$sheet.Dispose();$src.Dispose()}
