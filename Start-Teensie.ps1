param([switch]$CheckOnly)
$ErrorActionPreference='Stop'
$root='E:\Games\Foundry VTT Portable'
$dir=Join-Path $root 'Config\https'
$ip=(Get-Content -Raw -LiteralPath (Join-Path $root 'Config\options.json') | ConvertFrom-Json).hostname
if ([ipaddress]::Parse($ip).AddressFamily -ne 'InterNetwork' -or [ipaddress]::Parse($ip).ToString() -ne $ip) {throw 'Expected the public IPv4 address from the Foundry proxy configuration.'}
$env:FOUNDRY_PUBLIC_IP=$ip
$url="https://$ip/teensie/"
function Test-TeensieListener([int]$Port){
    $socket=[Net.Sockets.TcpClient]::new()
    try {return ($socket.ConnectAsync('127.0.0.1',$Port).Wait(500) -and $socket.Connected)}
    catch {return $false}
    finally {$socket.Dispose()}
}
if (!(Test-TeensieListener 443)){
    $proxy=Start-Process -FilePath (Join-Path $dir 'caddy.exe') -ArgumentList 'run --config Config/https/Caddyfile --adapter caddyfile' -WorkingDirectory $root -WindowStyle Hidden -PassThru
    for($i=0;$i -lt 20 -and !(Test-TeensieListener 443);$i++){
        if($proxy.HasExited){throw 'Caddy failed to start.'}
        Start-Sleep -Milliseconds 250
    }
}
if (!(Test-TeensieListener 34173)){
    $node=Join-Path $env:USERPROFILE '.cache\codex-runtimes\codex-primary-runtime\dependencies\node\bin\node.exe'
    if (!(Test-Path $node)){$node=(Get-Command node.exe -CommandType Application).Source}
    $fragment=[IO.File]::ReadAllText((Join-Path $dir 'Teensie.caddy'))
    $env:TEENSIE_PROXY_KEY=[regex]::Match($fragment,'Bearer ([a-f0-9]{64})"').Groups[1].Value
    if(!$env:TEENSIE_PROXY_KEY){throw 'The Caddy game route is missing its proxy key.'}
    try {
        $server=Start-Process -FilePath $node -ArgumentList 'server.mjs' -WorkingDirectory $PSScriptRoot -WindowStyle Hidden -PassThru
    }finally{$env:TEENSIE_PROXY_KEY=$null}
    for($i=0;$i -lt 20 -and !(Test-TeensieListener 34173);$i++){
        if($server.HasExited){throw 'The game backend did not start.'}
        Start-Sleep -Milliseconds 250
    }
}
$body=& curl.exe -fsS --connect-to "$($ip):443:127.0.0.1:443" --max-time 8 $url
if ($LASTEXITCODE -ne 0 -or !($body -match '<title>Teensie Dungeons</title>')) {throw 'The HTTPS check failed. Check the Caddy route and backend.'}
$choice='HKCU:\Software\Microsoft\Windows\Shell\Associations\UrlAssociations\https\UserChoice'
$app=(Get-ItemProperty -LiteralPath $choice -ErrorAction SilentlyContinue).ProgId
$browser=$null
if($app -match '^[\w.-]+$'){
    $handler=Get-Item -LiteralPath "Registry::HKEY_CLASSES_ROOT\$app\shell\open\command" -ErrorAction SilentlyContinue
    if($handler -and $handler.GetValue('') -match '^\s*"([^"]+\.exe)"'){
        $browser=$Matches[1]
    }
}
if(!$browser -or !(Test-Path -LiteralPath $browser) -or
   [IO.Path]::GetFileName($browser) -notin @('brave.exe','msedge.exe','chrome.exe','vivaldi.exe','chromium.exe')){
    if($CheckOnly){Write-Output 'HTTPS ready. Windows will open the URL without a local routing override.';return}
    Start-Process -FilePath $url
    return
}
if($CheckOnly){Write-Output "HTTPS ready. Default browser with local routing: $browser";return}
$profile=Join-Path $env:LOCALAPPDATA "Teensie Dungeons\HostBrowser-$app"
# Resolve only our public IP to the local Caddy in this dedicated browser profile.
Start-Process -FilePath $browser -ArgumentList @(
    ('--user-data-dir="'+$profile+'"'), '--no-first-run', '--no-default-browser-check',
    ('--host-resolver-rules="MAP '+$ip+' 127.0.0.1"'), $url
)
