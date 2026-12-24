$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
. "$PSScriptRoot/SpriteBounds.ps1"
# First five cells replace existing art. The next sixteen are Studio IDs 93..108.
$atlas=[Drawing.Bitmap]::new(1344,576)
$g=[Drawing.Graphics]::FromImage($atlas)
$g.InterpolationMode='HighQualityBicubic'
$g.PixelOffsetMode='Half'
$index=0
foreach($name in 'revisions','accessories'){
    $src=[Drawing.Bitmap]::new("$PSScriptRoot/Icons/$name.png")
    $pixels=Read-Rgba $src
    if($name -eq 'revisions'){
        $xs=0,437,872,1330,1730,2172
        $ys=0,724
    }else{
        $xs=0,317,624,946,1261
        $ys=0,300,621,920,1247
    }
    if($src.Width -ne $xs[-1] -or $src.Height -ne $ys[-1]){throw "Check $name boundaries"}
    for($y=0;$y -lt $ys.Length-1;$y++){
        for($x=0;$x -lt $xs.Length-1;$x++){
            $l,$t,$r,$b=[SpriteBounds]::Find($pixels,$src.Width,$xs[$x],$ys[$y],$xs[$x+1],$ys[$y+1])
            $w=$r-$l;$h=$b-$t
            $scale=178/[math]::Max($w,$h)
            $dw=[int]($w*$scale);$dh=[int]($h*$scale)
            $dest=[Drawing.Rectangle]::new([int](($index%7)*192+96-$dw/2),[int]([math]::Floor($index/7)*192+96-$dh/2),$dw,$dh)
            $g.DrawImage($src,$dest,$l,$t,$w,$h,[Drawing.GraphicsUnit]::Pixel)
            $index++
        }
    }
    $src.Dispose()
}
$g.Dispose()
$atlas.Save("$PSScriptRoot/../data/Art/accessories.png",[Drawing.Imaging.ImageFormat]::Png)
$atlas.Dispose()
