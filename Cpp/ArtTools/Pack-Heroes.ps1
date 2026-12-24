# Rebuild from the original sheets and full-resolution approved revisions.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
. "$PSScriptRoot/SpriteBounds.ps1"
. "$PSScriptRoot/Pack-HeroRevision.ps1"
$art=Join-Path $PSScriptRoot '../data/Art'
$masters=Join-Path $PSScriptRoot 'Heroes'
function Add-Sprite($name,$x,$y,$width,$height){
    $sprite=[Drawing.Bitmap]::FromFile($name)
    try{
        $g.DrawImage($sprite,[Drawing.RectangleF]::new($x,$y,$width,$height))
    }finally{$sprite.Dispose()}
}
function Set-HeroCell($name,$left,$right,$top,$height){
    $w=$right-$left
    $g.SetClip([Drawing.Rectangle]::new($left,$top,$w,$height))
    $g.CompositingMode='SourceCopy'
    $g.FillRectangle([Drawing.Brushes]::Transparent,$left,$top,$w,$height)
    $g.CompositingMode='SourceOver'
    if($name -eq 'bear'){
        # Fit the upright pose to the full-height hero baseline, compensating for the narrower atlas cell.
        Add-Sprite "$masters/$name.png" ($left+7) ($top-5) ($w-14) ($height-4)
    }else{
        Add-Sprite "$masters/$name.png" ($left+2) ($top+2) ($w-4) ($height-4)
    }
    if($name -eq 'beetle'){
        # Same normalized hand placement as the old separate draw call.
        Add-Sprite "$art/fire.png" ($left+2+.623*($w-4)) ($top+2+.123*($height-4)) (.34*($w-4)) (.414*($height-4))
    }
    $g.ResetClip()
}
foreach($i in 0,1){
    $sheet=[Drawing.Bitmap]::FromFile("$masters/party$i.png")
    $g=[Drawing.Graphics]::FromImage($sheet)
    $g.InterpolationMode='HighQualityBicubic'
    $g.PixelOffsetMode='Half'
    try{
        if($i -eq 0){
            Set-HeroCell bear 411 796 0 398
            Set-HeroCell beetle 796 1197 0 398
            Set-HeroCell weasel 1577 1975 0 398
        }else{
            Set-HeroCell frog 1181 1594 0 398
            Set-RevisedHero $g bat-gray 0 398 397 398 370
            Set-RevisedHero $g rat 785 0 396 398 370
        }
        $g.Flush()
        $sheet.Save("$art/party$i.png",[Drawing.Imaging.ImageFormat]::Png)
    }finally{$g.Dispose();$sheet.Dispose()}
}
