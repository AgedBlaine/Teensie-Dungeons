# Pack selected character cells. Original sheets and generated inputs are preserved.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$source=Join-Path $PSScriptRoot 'Expressions'
$out=Join-Path $PSScriptRoot '../../.tools/expressions'
New-Item -ItemType Directory -Force $out|Out-Null
. "$PSScriptRoot/SpriteBounds.ps1"
$preview=[Drawing.Bitmap]::new(895,1074)
$pg=[Drawing.Graphics]::FromImage($preview)
$pg.Clear([Drawing.Color]::FromArgb(37,44,59))
$pg.InterpolationMode='HighQualityBicubic'
foreach($i in 1..3){
    $sheet=[Drawing.Bitmap]::new("$source/beasts$i.png")
    $old=Read-Rgba $sheet
    $g=[Drawing.Graphics]::FromImage($sheet)
    $g.CompositingMode='SourceCopy'
    $g.InterpolationMode='HighQualityBicubic'
    $g.PixelOffsetMode='HighQuality'
    $src=[Drawing.Bitmap]::new("$source/revision$i.png")
    $pixels=Read-Rgba $src
    $cols=if($i -eq 3){2}else{3}
    $map=switch($i){1{0,1,2,3,4,6,7,8,9} 2{0,1,2,4,6,7} 3{7,9}}
    $rows=$map.Count/$cols
    for($j=0;$j -lt $map.Count;$j++){
        $slot=$map[$j]
        $x=$j%$cols
        $y=[math]::Floor($j/$cols)
        $x0=[int]($x*$src.Width/$cols)
        $x1=[int](($x+1)*$src.Width/$cols)
        $y0=[int]($y*$src.Height/$rows)
        $y1=[int](($y+1)*$src.Height/$rows)
        if($i -eq 1){
            if($y -eq 1){$y1=810}
            if($y -eq 2){
                $y0=810
                $x0=@(0,397,824)[$x]
                $x1=@(397,824,1263)[$x]
            }
        }
        if($i -eq 2){
            if($y -eq 0){$y1=488}else{$y0=488}
        }
        $l,$t,$r,$b=[SpriteBounds]::Find($pixels,$src.Width,$x0,$y0,$x1,$y1)
        $edges=@(($l-$x0),($t-$y0),($x1-$r),($y1-$b))
        Write-Output "$i.$slot margins $edges"
        if(($edges|Measure-Object -Minimum).Minimum -lt 2){throw "Check sprite bounds"}
        $sw=$r-$l+4
        $sh=$b-$t+4
        $scale=350/[math]::Max($sw,$sh)
        $dw=[int]($sw*$scale)
        $dh=[int]($sh*$scale)
        $dx=($slot%5)*$sheet.Width/5
        $dy=[math]::Floor($slot/5)*$sheet.Height/2
        $cell=[Drawing.Rectangle]::FromLTRB([int]$dx,[int]$dy,[int]($dx+$sheet.Width/5),[int]($dy+$sheet.Height/2))
        $g.FillRectangle([Drawing.Brushes]::Transparent,$cell)
        $dest=[Drawing.Rectangle]::new([int]($dx+$sheet.Width/10-$dw/2),[int]($dy+370-$dh),$dw,$dh)
        $g.DrawImage($src,$dest,($l-2),($t-2),$sw,$sh,[Drawing.GraphicsUnit]::Pixel)
    }
    $g.Dispose()
    $src.Dispose()
    $sheet.Save("$out/beasts$i.png",[Drawing.Imaging.ImageFormat]::Png)
    $packed=[Drawing.Bitmap]::new("$out/beasts$i.png")
    $new=Read-Rgba $packed
    for($j=0;$j -lt 10;$j++){
        $x=$j%5
        $y=[math]::Floor($j/5)
        $left=[int]($x*$sheet.Width/5)
        $right=[int](($x+1)*$sheet.Width/5)
        $top=[int]($y*$sheet.Height/2)
        $bottom=[int](($y+1)*$sheet.Height/2)
        if($j -notin $map){[SpriteBounds]::Verify($old,$new,$sheet.Width,$left,$top,$right,$bottom)}
        if($i -eq 2 -and $j -eq 8){$right=[int](.784*$sheet.Width)}
        if($i -eq 2 -and $j -eq 9){$left=[int](.784*$sheet.Width)}
        $dest=[Drawing.Rectangle]::new(($x*179),((2*($i-1)+$y)*179),179,179)
        $pg.DrawImage($packed,$dest,$left,$top,($right-$left),($bottom-$top),[Drawing.GraphicsUnit]::Pixel)
    }
    $sheet.Dispose();$packed.Dispose()
}
$pg.Dispose()
$preview.Save("$out/review.png",[Drawing.Imaging.ImageFormat]::Png)
$preview.Dispose()
