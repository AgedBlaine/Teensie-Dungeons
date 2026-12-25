$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
. "$PSScriptRoot/SpriteBounds.ps1"
$src=[Drawing.Bitmap]::new("$PSScriptRoot/Expressions/frost.png")
$sheet=[Drawing.Bitmap]::new(1200,800)
$g=[Drawing.Graphics]::FromImage($sheet)
try {
    $pixels=Read-Rgba $src
    $g.InterpolationMode='HighQualityBicubic'
    $g.PixelOffsetMode='Half'
    # The greatsword extends left of the nominal last column.
    $cuts=@(@(0,475,1023,1536),@(0,475,961,1536))
    $rows=0,505,1024
    $extent=313,370,372,333,361,382
    foreach($row in 0..1){
        foreach($col in 0..2){
            $id=$row*3+$col
            $l,$t,$r,$b=[SpriteBounds]::Find($pixels,$src.Width,$cuts[$row][$col],$rows[$row],$cuts[$row][$col+1],$rows[$row+1])
            $w=$r-$l+6
            $h=$b-$t+6
            $scale=$extent[$id]/[Math]::Max($w,$h)
            $bottom=if($id -in 1,3){345}else{386}
            $dest=[Drawing.RectangleF]::new((400*$col+200-$w*$scale/2),(400*$row+$bottom-$h*$scale),($w*$scale),($h*$scale))
            $g.DrawImage($src,$dest,[Drawing.RectangleF]::new(($l-3),($t-3),$w,$h),[Drawing.GraphicsUnit]::Pixel)
        }
    }
    $sheet.Save("$PSScriptRoot/../data/Art/frostfolk.png",[Drawing.Imaging.ImageFormat]::Png)
} finally {$g.Dispose();$sheet.Dispose();$src.Dispose()}
