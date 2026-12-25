# Publish only the game, player data, required redistributable and licenses.
$ErrorActionPreference = 'Stop'
& "$PSScriptRoot/Build.cmd" release
if($LASTEXITCODE){throw "Release build failed"}
Add-Type -AssemblyName System.IO.Compression.FileSystem
$dist = Join-Path $PSScriptRoot 'dist'
$files = @('Teensie Dungeons.exe','steam_appid.txt','steam_api64.dll','Guide.txt',
    'licenses/imgui-license.txt','licenses/json-license.txt','licenses/raylib-license.txt','licenses/lilita-license.txt','licenses/nunito-license.txt')
$data = Join-Path $PSScriptRoot 'data'
$files += Get-ChildItem -LiteralPath $data -File -Recurse | ForEach-Object {
    if ($_.Name -match "\.(bak|tmp)$" -or $_.FullName -match "[\\/](Bank|Exports|\.tone-[0-9]+)[\\/]") { return }
    $_.FullName.Substring($PSScriptRoot.Length+1).Replace('\','/')
}
foreach ($relative in $files) {
    $target = Join-Path $dist $relative
    if (!(Test-Path -LiteralPath $target -PathType Leaf)) { throw "Build missing $relative" }
    if ($relative.StartsWith('data/') -or $relative -eq 'Guide.txt') {
        $source = Join-Path $PSScriptRoot $relative
        if ((Get-FileHash -LiteralPath $source).Hash -ne (Get-FileHash -LiteralPath $target).Hash) {
            throw "Run Build.cmd to refresh $relative"
        }
    }
}
$test = Start-Process -WindowStyle Hidden -FilePath (Join-Path $dist 'Teensie Dungeons.exe') -ArgumentList '--verify' -Wait -PassThru
if ($test.ExitCode -ne 0 -or (Get-Content (Join-Path $PSScriptRoot 'verify.log') -Tail 1) -ne 'OK') {
    throw 'Verification failed. Check verify.log.'
}
$zip = Join-Path $PSScriptRoot 'Teensie-Dungeons-Windows-x64.zip'
$tmp = "$zip.$([Guid]::NewGuid()).tmp"
$archive = [IO.Compression.ZipFile]::Open($tmp, [IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($relative in $files) {
        $source = Join-Path $dist $relative
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive, $source, $relative)
    }
} finally { $archive.Dispose() }
Move-Item -LiteralPath $tmp -Destination $zip -Force
Get-Item -LiteralPath $zip | Select-Object FullName, Length
