$ErrorActionPreference='Stop'
$art="$PSScriptRoot/../data/Art"
foreach($name in 'garden','crypt','market','menu'){
    Copy-Item -LiteralPath "$PSScriptRoot/$name.png" -Destination "$art/$name.png" -Force
}
& "$PSScriptRoot/Check-Assets.ps1"
