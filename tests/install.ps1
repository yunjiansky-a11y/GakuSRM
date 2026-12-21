param([Parameter(Mandatory)][string]$Package,[string]$Previous)
$ErrorActionPreference='Stop'
$temp=Join-Path ([IO.Path]::GetTempPath()) ('srm-check-'+[guid]::NewGuid().ToString('N'))
$package=(Resolve-Path -LiteralPath $Package).Path
$setup=Join-Path $package 'install.ps1'
function Check-Srm([bool]$Condition,[string]$Message){if(!$Condition){throw $Message}}
try {
    $plugins=Join-Path $temp '学偶 test plugins'
    [IO.Directory]::CreateDirectory($plugins)|Out-Null
    $dict=Join-Path $plugins 'GakuSRM_naming.tsv'
    $dll=Join-Path $plugins 'GakuSRM.dll'
    $ui=Join-Path $plugins 'GakuSRM.UI'
    $other=Join-Path $plugins 'GakuStage.dll'
    [IO.File]::WriteAllText($other,'sentinel')
    & $setup -Plugins $plugins
    Check-Srm ((Get-FileHash -LiteralPath $dict).Hash -eq (Get-FileHash -LiteralPath (Join-Path $package 'base/GakuSRM_naming.tsv')).Hash) 'missing dictionary'
    Check-Srm (@(Get-ChildItem -LiteralPath (Join-Path $ui 'audio') -Filter '*.mp3').Count -eq 317) 'missing audio'
    $audio=(Get-ChildItem -LiteralPath (Join-Path $ui 'audio') -Filter '*.mp3')[0].FullName
    [IO.File]::WriteAllText($dict,'keep')
    [IO.File]::WriteAllText($audio,'custom')
    if($Previous){& (Join-Path $Previous 'install.ps1') -Plugins $plugins}
    $before=@{}
    foreach($path in $dll,(Join-Path $ui 'picker.js'),(Join-Path $ui 'index.html')){$before[$path]=(Get-FileHash -LiteralPath $path).Hash}
    & $setup -Plugins $plugins
    $backup=(Get-ChildItem -LiteralPath (Join-Path $temp 'GakuSRM-backups') -Directory|Sort-Object Name -Descending)[0].FullName
    Check-Srm (([regex]::Matches([IO.File]::ReadAllText((Join-Path $ui 'index.html')),'data-gakusrm-picker')).Count -eq 1) 'duplicate picker'
    & $setup -Plugins $plugins -RestoreFrom $backup
    foreach($path in $before.Keys){Check-Srm ((Get-FileHash -LiteralPath $path).Hash -eq $before[$path]) 'restore mismatch'}
    Check-Srm ([IO.File]::ReadAllText($other) -eq 'sentinel' -and [IO.File]::ReadAllText($dict) -eq 'keep' -and [IO.File]::ReadAllText($audio) -eq 'custom') 'non-target file changed'
    [IO.File]::Move($dll,$dll+'.orig')
    $blocked=$false
    try {& $setup -Plugins $plugins} catch {$blocked=$true}
    Check-Srm ($blocked -and !(Test-Path -LiteralPath $dll)) 'partial installation overwritten'
    Write-Host 'PASS clean install, upgrade, restore, incomplete install, audio and dictionary preservation'
    $drive='SRM'+[guid]::NewGuid().ToString('N').Substring(0,6)
    New-PSDrive -Name $drive -PSProvider FileSystem -Root $temp | Out-Null
    try {
        $game=Join-Path $temp '任意目录 [DMM] & Games'
        [IO.Directory]::CreateDirectory($game)|Out-Null
        $exe=Join-Path $game 'gakumas.exe'
        $loader=Join-Path $game 'GakuLoader'
        $pluginDir=Join-Path $loader 'plugins'
        $installed=Join-Path $pluginDir 'GakuSRM.dll'
        $blocked=$false
        try {& $setup -GameRoot $game} catch {$blocked=$true}
        Check-Srm ($blocked -and !(Test-Path -LiteralPath $loader)) 'accepted unrelated folder'
        [IO.File]::WriteAllText($exe,'mock')
        $blocked=$false
        try {& $setup -GameRoot $exe} catch {$blocked=$true}
        Check-Srm ($blocked -and !(Test-Path -LiteralPath $loader)) 'accepted missing loader'
        [IO.Directory]::CreateDirectory($loader)|Out-Null
        & $setup -GameRoot ($drive+':/任意目录 [DMM] & Games/gakumas.exe')
        Check-Srm ((Get-FileHash -LiteralPath $installed).Hash -eq (Get-FileHash -LiteralPath (Join-Path $package 'dist/GakuSRM.dll')).Hash) 'wrong target'
        $copy=Join-Path $game 'GakuSRM package'
        Copy-Item -LiteralPath $package -Destination $copy -Recurse
        & (Join-Path $copy 'install.ps1')
        Check-Srm (Test-Path -LiteralPath (Join-Path $loader 'GakuSRM-backups')) 'auto location failed'
        Check-Srm (!(Test-Path -LiteralPath (Join-Path $game 'GakuSRM.dll'))) 'wrote outside plugins'
        Write-Host 'PASS mapped drive, Unicode, spaces, brackets, missing game/loader, exe, automatic path and backup'
    } finally {Remove-PSDrive -Name $drive}
} finally {
    if(Test-Path -LiteralPath $temp){Remove-Item -LiteralPath $temp -Recurse -Force}
}
