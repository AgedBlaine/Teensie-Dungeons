# Pack transparent masters for the additional heroes and their innate icons.
param([switch]$HeroesOnly,[string]$Only)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
. "$PSScriptRoot/SpriteBounds.ps1"
. "$PSScriptRoot/Pack-HeroRevision.ps1"
function New-RecruitAtlas($master,$output,$cols,$rows,$cell,$cuts,$inputName='recruits'){
    if($Only -and $Only -ne $output){return}
    if($HeroesOnly -and $master -ne 'Heroes'){return}
    $src=[Drawing.Bitmap]::FromFile("$PSScriptRoot/$master/$inputName.png")
    $pixels=Read-Rgba $src
    $dest=[Drawing.Bitmap]::new(($cols*$cell),($rows*$cell))
    $g=[Drawing.Graphics]::FromImage($dest)
    try {
        $g.InterpolationMode='HighQualityBicubic'
        $g.PixelOffsetMode='Half'
        for($j=0;$j -lt $rows;$j++){
            for($i=0;$i -lt $cols;$i++){
                $l,$t,$r,$b=[SpriteBounds]::Find($pixels,$src.Width,$cuts[$j][$i],($j*$src.Height/$rows),$cuts[$j][$i+1],(($j+1)*$src.Height/$rows))
                $w=$r-$l; $h=$b-$t
                $scale=($cell*.92)/[math]::Max($w,$h)
                $y=if($master -eq "Heroes"){$cell*.955-$h*$scale}else{($j+.5)*$cell-$h*$scale/2}
                $rect=[Drawing.RectangleF]::new((($i+.5)*$cell-$w*$scale/2),$y,($w*$scale),($h*$scale))
                $g.DrawImage($src,$rect,[Drawing.RectangleF]::new($l,$t,$w,$h),[Drawing.GraphicsUnit]::Pixel)
            }
        }
        if($output -eq 'party2'){
            Set-RevisedHero $g Combat/Mole-Neutral 0 0 398 398 366
            Set-RevisedHero $g fish 1592 0 398 398 366
        }
        if($output -eq 'party3'){ Set-RevisedHero $g snake 1194 0 398 398 366 }
        $g.Flush()
        $dest.Save("$PSScriptRoot/../data/Art/$output.png",[Drawing.Imaging.ImageFormat]::Png)
    } finally {$g.Dispose();$dest.Dispose();$src.Dispose()}
}
New-RecruitAtlas Heroes party2 5 1 398 (,@(0,454,851,1302,1701,2172))
New-RecruitAtlas Icons recruiticons 3 2 192 @(@(0,530,1024,1536),@(0,470,1024,1536))

New-RecruitAtlas Icons recruitgear 5 1 192 (,@(0,435,830,1320,1705,2172)) recruitgear
New-RecruitAtlas Heroes party3 5 1 398 (,@(0,413,844,1292,1674,2172)) tide
New-RecruitAtlas Icons tideicons 5 2 192 @(@(0,400,785,1185,1570,1983),@(0,380,775,1220,1570,1983)) tide
