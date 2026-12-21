param([Parameter(Mandatory)][string]$Plugins)
$ErrorActionPreference = 'Stop'
foreach ($name in @('GakuSRM.dll','GakuSRM_naming.tsv','GakuSRM.log','GakuSRM.UI')) {
    $path = Join-Path $plugins $name
    if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Recurse -Force; Write-Host "[-] removed $name" }
}
Write-Host '[+] GakuSRM removed'
