$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
. "$PSScriptRoot/SpriteBounds.ps1"
$atlas=[Drawing.Bitmap]::new(1344,576)
$g=[Drawing.Graphics]::FromImage($atlas)
$g.InterpolationMode='HighQualityBicubic'
$g.PixelOffsetMode='HighQuality'
$index=0
foreach($i in 0,1){
    $src=[Drawing.Bitmap]::new("$PSScriptRoot/Icons/classes$i.png")
    $pixels=Read-Rgba $src
    $cols=4-$i
    for($j=0;$j -lt $cols*3;$j++){
        $x=$j%$cols
        $y=[math]::Floor($j/$cols)
        $x0=[int]($x*$src.Width/$cols)
        $x1=[int](($x+1)*$src.Width/$cols)
        $y0=[int]($y*$src.Height/3)
        $y1=[int](($y+1)*$src.Height/3)
        if($i -eq 1){
            if($y -eq 0){$y1=421}
            if($y -eq 1){$y0=421;$y1=815;if($x -eq 0){$x1=405};if($x -eq 1){$x0=405;$x1=850};if($x -eq 2){$x0=850}}
            if($y -eq 2){$y0=815}
        }
        $l,$t,$r,$b=[SpriteBounds]::Find($pixels,$src.Width,$x0,$y0,$x1,$y1)
        Write-Output "$index $l $t $r $b"
        $sw=$r-$l
        $sh=$b-$t
        $factor=180/[math]::Max($sw,$sh)
        $dw=[int]($sw*$factor)
        $dh=[int]($sh*$factor)
        $dest=[Drawing.Rectangle]::new([int](($index%7)*192+96-$dw/2),[int]([math]::Floor($index/7)*192+96-$dh/2),$dw,$dh)
        $g.DrawImage($src,$dest,$l,$t,$sw,$sh,[Drawing.GraphicsUnit]::Pixel)
        $index++
    }
    $src.Dispose()
}
$g.Dispose()
$atlas.Save("$PSScriptRoot/../data/Art/classgear.png",[Drawing.Imaging.ImageFormat]::Png)
$atlas.Dispose()
