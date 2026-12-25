$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
. "$PSScriptRoot/SpriteBounds.ps1"
$atlas=[Drawing.Bitmap]::new(1536,1152)
$g=[Drawing.Graphics]::FromImage($atlas)
$g.InterpolationMode='HighQualityBicubic'
$g.PixelOffsetMode='HighQuality'
$index=0
foreach($i in 0..3){
    $file="$PSScriptRoot/Icons/$i.png"
    if(!(Test-Path $file)){ $index+=12;continue }
    $src=[Drawing.Bitmap]::new($file)
    $pixels=Read-Rgba $src
    $rows=if($i -eq 2){4}else{3}
    $cols=4
    if($i -eq 3){$cols=3;$rows=1}
    for($j=0;$j -lt $cols*$rows;$j++){
        $x=$j%$cols
        $y=[math]::Floor($j/$cols)
        $x0=[int]($x*$src.Width/$cols)
        $x1=[int](($x+1)*$src.Width/$cols)
        $y0=[int]($y*$src.Height/$rows)
        $y1=[int](($y+1)*$src.Height/$rows)
        if($i -eq 0 -and $j -eq 9){$x1=703}
        if($i -eq 0 -and $j -eq 10){$x0=703}
        $l,$t,$r,$b=[SpriteBounds]::Find($pixels,$src.Width,$x0,$y0,$x1,$y1)
        $edges=@(($l-$x0),($t-$y0),($x1-$r),($y1-$b))
        if(($edges|Measure-Object -Minimum).Minimum -lt 2){Write-Warning "$i.$j edges $edges"}
        $sw=$r-$l+4
        $sh=$b-$t+4
        $factor=180/[math]::Max($sw,$sh)
        $dw=[int]($sw*$factor)
        $dh=[int]($sh*$factor)
        $dest=[Drawing.Rectangle]::new([int](($index%8)*192+96-$dw/2),[int]([math]::Floor($index/8)*192+96-$dh/2),$dw,$dh)
        if($index -eq 34){
            $ring=[Drawing.Bitmap]::new("$PSScriptRoot/Icons/band.png")
            $g.DrawImage($ring,$dest,52,49,1057,1130,[Drawing.GraphicsUnit]::Pixel)
            $ring.Dispose()
        }else{
            $g.DrawImage($src,$dest,($l-2),($t-2),$sw,$sh,[Drawing.GraphicsUnit]::Pixel)
        }
        $index++
    }
    $src.Dispose()
}
# Additional icons follow the original abilities on the last row.
foreach($entry in @(@('mirage',43),@('bladework',44))){
$src=[Drawing.Bitmap]::new("$PSScriptRoot/Icons/$($entry[0]).png")
try {
    $l,$t,$r,$b=[SpriteBounds]::Find((Read-Rgba $src),$src.Width,0,0,$src.Width,$src.Height)
    $scale=176/[Math]::Max(($r-$l),($b-$t))
    $dw=($r-$l)*$scale
    $dh=($b-$t)*$scale
    $dest=[Drawing.RectangleF]::new((($entry[1]%8)*192+96-$dw/2),(1056-$dh/2),$dw,$dh)
    $g.DrawImage($src,$dest,[Drawing.RectangleF]::new($l,$t,($r-$l),($b-$t)),[Drawing.GraphicsUnit]::Pixel)
} finally {$src.Dispose()}
}
$g.Dispose()
$atlas.Save("$PSScriptRoot/../../.tools/abilities.png",[Drawing.Imaging.ImageFormat]::Png)
$atlas.Dispose()
