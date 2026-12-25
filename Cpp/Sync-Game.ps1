param([ValidateSet('dev','release')]$Profile='dev')
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
& node ./Build-Content.cjs
if($LASTEXITCODE){throw "Content assembly failed"}
$bin="build/$Profile/bin"
if(!(Test-Path "$bin/Teensie Dungeons.exe")){throw "Run Build.cmd $Profile first"}
$dest=if($Profile -eq 'release'){'dist'}else{$bin}
if(!$env:STEAM_SDK){$env:STEAM_SDK='../.tools/sdk'}
if(!$env:RAY_SRC){$env:RAY_SRC='vendor/raylib/src'}
function Copy-ChangedFile($from,$to){
    $src=Get-Item -LiteralPath $from
    $dst=Get-Item -LiteralPath $to -ErrorAction SilentlyContinue
    if(!$dst -or $src.Length -ne $dst.Length -or $src.LastWriteTimeUtc -ne $dst.LastWriteTimeUtc){
        Copy-Item -LiteralPath $from -Destination $to -Force
    }
}
New-Item -ItemType Directory -Path "$dest/licenses" -Force | Out-Null
if($Profile -eq 'release'){
    & ./ArtTools/Check-Assets.ps1
    Copy-ChangedFile "$bin/Teensie Dungeons.exe" "$dest/Teensie Dungeons.exe"
}
Copy-ChangedFile "build/$Profile/launcher.exe" '../Teensie Dungeons.exe'
Copy-ChangedFile "$env:STEAM_SDK/redistributable_bin/win64/steam_api64.dll" "$dest/steam_api64.dll"
if(!(Test-Path "$dest/steam_appid.txt")){Set-Content "$dest/steam_appid.txt" 480 -Encoding ascii}
Copy-ChangedFile 'Guide.txt' "$dest/Guide.txt"
Copy-ChangedFile 'vendor/imgui/LICENSE.txt' "$dest/licenses/imgui-license.txt"
Copy-ChangedFile "$env:RAY_SRC/../LICENSE" "$dest/licenses/raylib-license.txt"
Get-ChildItem licenses/*-license.txt | ForEach-Object {Copy-ChangedFile $_.FullName "$dest/licenses/$($_.Name)"}
robocopy data "$dest/data" /E /R:1 /W:1 /NDL /NFL /NJH /NJS /NP
if($LASTEXITCODE -ge 8){throw "Data sync failed ($LASTEXITCODE)"}
# Retire only previously synced art. Preserve changed copies and unrelated files.
$index="build/$Profile/synced-art.json"
$files=@(Get-ChildItem -LiteralPath 'data/Art' -File -Filter '*.png' | Select-Object Name,Length,@{n='Stamp';e={$_.LastWriteTimeUtc.Ticks.ToString()}})
if(Test-Path $index){
    foreach($old in (Get-Content $index -Raw -Encoding UTF8 | ConvertFrom-Json)){
        if($old.Name -notmatch '^[\w -]+\.png$' -or $old.Name -in $files.Name){continue}
        $file=Get-Item -LiteralPath "$dest/data/Art/$($old.Name)" -ErrorAction SilentlyContinue
        if($file -and $file.Length -eq $old.Length -and $file.LastWriteTimeUtc.Ticks.ToString() -eq $old.Stamp){
            $archive=New-Item -ItemType Directory -Force -Path "build/$Profile/retired-art"
            Move-Item -LiteralPath $file.FullName -Destination (Join-Path $archive.FullName "$($old.Stamp)-$($old.Name)") -Force
        }
    }
}
$files | ConvertTo-Json | Set-Content $index -Encoding UTF8
exit 0
