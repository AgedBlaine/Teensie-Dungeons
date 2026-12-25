# Cache input fingerprints per runtime sheet. Use -Index only for already packed art.
param([switch]$Index,[switch]$Plan)
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
$cache=Join-Path $PSScriptRoot '../build/pack'
New-Item -ItemType Directory -Path $cache -Force | Out-Null
function Get-InputDigest($path){
    $sha=[System.Security.Cryptography.SHA256]::Create()
    $stream=[IO.File]::OpenRead((Get-Item -LiteralPath $path).FullName)
    try{return [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','')}
    finally{$stream.Dispose();$sha.Dispose()}
}
function Update-Sheet($name,$packer,$sources){
    $files=@("Pack-$packer.ps1",'SpriteBounds.ps1')+@($sources)
    if($packer -in 'Heroes','Recruits'){$files+='Pack-HeroRevision.ps1'}
    $stamp=Join-Path $cache "$name.txt"
    $hash=($files|ForEach-Object {Get-InputDigest $_}) -join ','
    $target="../data/Art/$name.png"
    if((Test-Path $stamp) -and (Get-Content $stamp -First 1) -eq $hash -and (Test-Path $target)){return}
    Write-Host $name
    if($Plan){return}
    if(!$Index){
        if($packer -in 'Heroes','Recruits'){& "./Pack-$packer.ps1" -Only $name}
        else{& "./Pack-$packer.ps1"}
    }
    if(!(Test-Path $target)){throw "Missing $target"}
    Set-Content $stamp $hash -Encoding ascii
}
Update-Sheet party0 Heroes @('Heroes/party0.png','Heroes/bear.png','Heroes/beetle.png','../data/Art/fire.png','Heroes/Combat/Weasel-Neutral.png','Heroes/Combat/Elk-Neutral.png','Heroes/Combat/Turtle-Neutral.png')
Update-Sheet party1 Heroes @('Heroes/party1.png','Heroes/frog.png','Heroes/bat-gray.png','Heroes/rat.png','Heroes/Combat/Kitty-Neutral.png')
Update-Sheet party2 Recruits @('Heroes/recruits.png','Heroes/fish.png','Heroes/Combat/Mole-Neutral.png')
Update-Sheet party3 Recruits @('Heroes/tide.png','Heroes/snake.png')
$heroes=(Get-Content ../data/art-registry.json -Raw -Encoding UTF8 | ConvertFrom-Json).Heroes
foreach($pose in 'Attacking','Damaged'){
    foreach($page in 0..2){
        $paths=0..9|ForEach-Object {"Heroes/Combat/$($heroes[$page*10+$_].Name)-$pose.png"}
        Update-Sheet "party$pose$page" Heroes $paths
    }
}
Update-Sheet recruiticons Recruits 'Icons/recruits.png'
Update-Sheet recruitgear Recruits 'Icons/recruitgear.png'
Update-Sheet tideicons Recruits 'Icons/tide.png'
Update-Sheet accessories Accessories @('Icons/revisions.png','Icons/accessories.png')
Update-Sheet classgear ClassGear @('Icons/classes0.png','Icons/classes1.png')
Update-Sheet enemytech EnemyTech 'Icons/enemy-techniques.png'
Update-Sheet consumables Consumables 'Icons/consumables.png'
Update-Sheet frostfolk Frostfolk 'Expressions/frost.png'
$backgrounds=@('market','menu')
foreach($dungeon in Get-ChildItem ../Content/Dungeon/*.json){$backgrounds+=@((Get-Content $dungeon.FullName -Raw -Encoding UTF8|ConvertFrom-Json).Floors.Background)}
foreach($file in Get-ChildItem -File -Filter *.png){
    $target="../data/Art/$($file.Name)"
    if($file.BaseName -notin $backgrounds -or $file.BaseName -eq 'hall'){continue}
    if(!(Test-Path $target) -or (Get-InputDigest $target) -ne (Get-InputDigest $file.FullName)){
        Write-Host $file.Name
        if(!$Index -and !$Plan){Copy-Item -LiteralPath $file.FullName -Destination $target}
    }
}

} catch { Write-Error $_ -ErrorAction Continue; exit 1 } finally { Pop-Location }
