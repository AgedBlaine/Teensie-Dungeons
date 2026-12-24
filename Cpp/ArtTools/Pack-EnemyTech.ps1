$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$src=[Drawing.Bitmap]::new("$PSScriptRoot/Icons/enemy-techniques.png")
$dst=[Drawing.Bitmap]::new(1344,1344)
$g=[Drawing.Graphics]::FromImage($dst)
try{
    $xs=@(0,315,627,946,1254)
    $ys=@(0,317,633,936,1254)
    for($j=0;$j -lt 4;$j++){
        for($i=0;$i -lt 4;$i++){
            $r=[Drawing.Rectangle]::new($xs[$i],$ys[$j],($xs[$i+1]-$xs[$i]),($ys[$j+1]-$ys[$j]))
            $cell=$src.Clone($r,$src.PixelFormat)
            $g.DrawImageUnscaled($cell,[int](336*$i+(336-$r.Width)/2),[int](336*$j+(336-$r.Height)/2))
            $cell.Dispose()
        }
    }
    $dst.Save("$PSScriptRoot/../data/Art/enemytech.png",[Drawing.Imaging.ImageFormat]::Png)
} finally {$g.Dispose();$dst.Dispose();$src.Dispose()}
