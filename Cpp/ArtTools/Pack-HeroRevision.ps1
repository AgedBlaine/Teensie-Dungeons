function Set-RevisedHero($g,$name,$left,$top,$width,$height,$maxSize){
    $src=[Drawing.Bitmap]::FromFile("$PSScriptRoot/Heroes/$name.png")
    $state=$g.Save()
    try{
        $pixels=Read-Rgba $src
        $l,$t,$r,$b=[SpriteBounds]::Find($pixels,$src.Width,0,0,$src.Width,$src.Height)
        $sw=$r - $l
        $sh=$b - $t
        $scale=$maxSize/[Math]::Max($sw,$sh)
        $dw=$sw*$scale
        $dh=$sh*$scale
        $cell=[Drawing.Rectangle]::new($left,$top,$width,$height)
        $g.SetClip($cell)
        $g.CompositingMode='SourceCopy'
        $g.FillRectangle([Drawing.Brushes]::Transparent,$cell)
        $g.CompositingMode='SourceOver'
        $dest=[Drawing.RectangleF]::new(($left+($width-$dw)/2),($top+$height-17-$dh),$dw,$dh)
        $g.DrawImage($src,$dest,[Drawing.RectangleF]::new($l,$t,$sw,$sh),[Drawing.GraphicsUnit]::Pixel)
    }finally{$g.Restore($state);$src.Dispose()}
}
