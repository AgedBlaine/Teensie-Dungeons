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
            Set-RevisedHero $g Combat/Weasel-Neutral 1577 0 398 398 366
            Set-RevisedHero $g Combat/Elk-Neutral 1197 398 380 398 366
            Set-RevisedHero $g Combat/Turtle-Neutral 1577 398 398 398 366
        }else{
            Set-HeroCell frog 1181 1594 0 398
            Set-RevisedHero $g bat-gray 0 398 397 398 370
            Set-RevisedHero $g rat 785 0 396 398 370
            Set-RevisedHero $g Combat/Kitty-Neutral 1594 0 380 398 366
        }
        $g.Flush()
        $sheet.Save("$art/party$i.png",[Drawing.Imaging.ImageFormat]::Png)
    }finally{$g.Dispose();$sheet.Dispose()}
}

& "$PSScriptRoot/Pack-Recruits.ps1" -HeroesOnly

# Combat sheets use ten square cells in sprite ID order, including the recruits.
$heroes=@(
    'Rabbit','Bear','Beetle','Crow','Weasel','Lizard','Monkey','Puppy','Elk','Turtle',
    'Birdy','Mouse','Rat','Frog','Kitty','Bat','Hawk','Cow','Gecko','Pig',
    'Mole','Moth','Porcupine','Octopus','Fish','Wolf','Skunk','Crab','Snake','Whale'
)
foreach($pose in 'Attacking','Damaged'){
    foreach($page in 0..2){
        $sheet=[Drawing.Bitmap]::new(1990,796)
        $g=[Drawing.Graphics]::FromImage($sheet)
        try{
            $g.InterpolationMode='HighQualityBicubic'
            $g.PixelOffsetMode='Half'
            foreach($cell in 0..9){
                $hero=$heroes[$page*10+$cell]
                $left=398*($cell%5)
                $top=398*[Math]::Floor($cell/5)
                Set-RevisedHero $g "Combat/$hero-$pose" $left $top 398 398 366
            }
            $g.Flush()
            $sheet.Save("$art/party$pose$page.png",[Drawing.Imaging.ImageFormat]::Png)
        }finally{$g.Dispose();$sheet.Dispose()}
    }
}
