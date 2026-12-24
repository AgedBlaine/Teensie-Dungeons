# Run on this host once to add a game-only handler to the Foundry Caddy site.
$ErrorActionPreference = 'Stop'
$root = 'E:\Games\Foundry VTT Portable'
$dir = Join-Path $root 'Config\https'
$caddy = Join-Path $dir 'caddy.exe'
$site = Join-Path $dir 'Caddyfile'
$fragment = Join-Path $dir 'Teensie.caddy'
$backup = Join-Path $dir 'Caddyfile.before-teensie'
$env:FOUNDRY_PUBLIC_IP = (Get-Content -Raw -LiteralPath (Join-Path $root 'Config\options.json') | ConvertFrom-Json).hostname
if ((Get-FileHash $site).Hash -ne 'B0F9220CCE5FF2EA8C8EB71E47A280982D7A551148AA0A2D5B65B55543B114B4') {
    throw 'The original site configuration has changed. Review it before installing.'
}
$live = Invoke-RestMethod 'http://127.0.0.1:2019/config/'
$routes = $live.apps.http.servers.srv0.routes
if ($routes.Count -ne 1 -or $routes[0].match[0].host[0] -ne $env:FOUNDRY_PUBLIC_IP -or
    $routes[0].handle[0].routes[0].handle[0].upstreams[0].dial -ne '127.0.0.1:30000') {
    throw 'Unexpected live Caddy site'
}
if ((Test-Path $fragment) -or (Test-Path $backup)) {throw 'Route files already exist'}
$bytes=New-Object byte[] 32
$rng=[System.Security.Cryptography.RandomNumberGenerator]::Create()
$rng.GetBytes($bytes)
$rng.Dispose()
$key=[BitConverter]::ToString($bytes).Replace('-','').ToLowerInvariant()
$source=[IO.File]::ReadAllText($site)
$template=[IO.File]::ReadAllText((Join-Path $PSScriptRoot 'Teensie.caddy'))
$updated=$source.Replace('reverse_proxy 127.0.0.1:30000',"import Teensie.caddy","Ordinal")
$updated=$updated.Replace('import Teensie.caddy',"import Teensie.caddy"+[Environment]::NewLine+"	handle {"+[Environment]::NewLine+"		reverse_proxy 127.0.0.1:30000"+[Environment]::NewLine+"	}")
[IO.File]::Copy($site,$backup)
[IO.File]::WriteAllText($fragment,$template.Replace('__PROXY_KEY__',$key))
try {
    [IO.File]::WriteAllText($site,$updated)
    & $caddy validate --config $site --adapter caddyfile
    if($LASTEXITCODE -ne 0){throw 'Validation failed'}
    & $caddy reload --config $site --adapter caddyfile
    if($LASTEXITCODE -ne 0){throw 'Reload failed'}
} catch {
    [IO.File]::Copy($backup,$site,$true)
    throw
}
