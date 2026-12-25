param(
    [Parameter(Mandatory,Position=0)][ValidateSet('hero','floor','enemy')][string]$Kind,
    [Parameter(Mandatory,Position=1)][ValidateRange(0,9999)][int]$ID
)
$ErrorActionPreference='Stop'
$Kind=$Kind.ToLowerInvariant()
& "$PSScriptRoot/Build.cmd" assets
if($LASTEXITCODE){throw "Content sync failed"}
$bin="$PSScriptRoot/build/dev/bin"
$p=Start-Process -FilePath "$bin/Teensie Dungeons.exe" -ArgumentList "--preview $Kind $ID" -WindowStyle Hidden -Wait -PassThru
if($p.ExitCode){Get-Content "$PSScriptRoot/build/dev/verify.log" -Tail 1;throw "Could not render $Kind $ID"}
Get-Item -LiteralPath "$bin/preview-$Kind-$ID.png" | Select-Object -ExpandProperty FullName
