$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$root=Split-Path $PSScriptRoot
$art=Join-Path $root 'data/Art'
# New paintings are checked by default. Only sprite assets may use other dimensions.
$sprites='abilities','accessories','actors','beasts1','beasts2','beasts3','enemytech','classgear','cryptfolk','fire','gear','icons','party0','party1','party2','party3','recruitgear','recruiticons','status','tideicons'
$sprites+='consumables'
foreach($sheet in (Get-Content "$root/data/enemy-sheets.json" -Raw | ConvertFrom-Json)){
    $sprites+=$sheet.Name
    if(!(Test-Path -LiteralPath "$art/$($sheet.Name).png")){throw "Missing enemy sheet $($sheet.Name)"}
}
$registry=Get-Content "$root/data/art-registry.json" -Raw -Encoding UTF8 | ConvertFrom-Json
foreach($sheet in $registry.Sheets){$sprites+=$sheet.Name}
foreach($pose in 'Attacking','Damaged'){
    foreach($page in 0..2){
        $sprites+="party$pose$page"
        if(!(Test-Path "$art/party$pose$page.png")){throw "Missing $pose sheet $page"}
    }
}
$catalog=Get-Content "$root/data/catalog.json" -Raw -Encoding UTF8 | ConvertFrom-Json
foreach($name in @('hall','market','menu') + @($catalog.Dungeon[0].Floors.Background)){
    if(!(Test-Path -LiteralPath "$art/$name.png")){throw "Missing background $name.png"}
}
foreach($file in Get-ChildItem -LiteralPath $art -File){
    if($file.Extension -notin '.png','.jpg','.jpeg','.bmp' -or $file.BaseName -in $sprites){continue}
    $img=[Drawing.Image]::FromFile($file.FullName)
    try {
        if($img.Width -ne 2172 -or $img.Height -ne 724){
            throw "$($file.Name) is $($img.Width)x$($img.Height). Backgrounds must be 2172x724."
        }
    } finally {$img.Dispose()}
}
$utf8=[Text.UTF8Encoding]::new($false,$true)
foreach($file in Get-ChildItem -Path "$root/*.hpp","$root/*.cpp","$root/data/*.json" -File){
    $content=[IO.File]::ReadAllText($file.FullName,$utf8)
    if($content -match '\uFFFD|\u00E2\u20AC|[\u00C2\u00C3][\u0080-\u00BF\u2014]'){
        throw "Possible double-encoded UTF-8 punctuation in $($file.Name)"
    }
}
