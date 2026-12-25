$ErrorActionPreference='Stop'
$art="$PSScriptRoot/../data/Art"
$catalog=Get-Content "$PSScriptRoot/../data/catalog.json" -Raw -Encoding UTF8 | ConvertFrom-Json
foreach($name in @('market','menu') + @($catalog.Dungeon[0].Floors.Background | Where-Object {$_ -ne 'hall'} | Select-Object -Unique)){
    if(!(Test-Path -LiteralPath "$PSScriptRoot/$name.png")){continue}
    Copy-Item -LiteralPath "$PSScriptRoot/$name.png" -Destination "$art/$name.png" -Force
}
& "$PSScriptRoot/Pack-Frostfolk.ps1"
& "$PSScriptRoot/Check-Assets.ps1"
