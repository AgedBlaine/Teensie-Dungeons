param([ValidateSet('catalog','floors','combat','inventory','passives','replay','studio','render','lab','full')]$Suite='catalog',[switch]$AssetsOnly)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$target=if($AssetsOnly){'assets'}else{'dev'}
& ./Build.cmd $target
if($LASTEXITCODE){throw "Build failed"}
$mode=if($Suite -eq 'full'){'--verify'}elseif($Suite -eq 'studio'){'--verify-studio-ui'}else{"--verify-$Suite"}
$log=if($Suite -eq 'full'){'build/dev/verify.log'}else{'build/dev/quick.log'}
$test=Start-Process -WindowStyle Hidden -FilePath "$PSScriptRoot/build/dev/bin/Teensie Dungeons.exe" -ArgumentList $mode -Wait -PassThru
if($test.ExitCode -ne 0){
    Get-Content build/dev/verify.log -Tail 5 -ErrorAction SilentlyContinue
    throw "$Suite verification failed with exit code $($test.ExitCode)"
}
Get-Content $log -Tail 5
if((Get-Content $log -Tail 1) -ne 'OK'){throw "Incomplete $Suite verification"}
