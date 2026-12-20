param(
    [string]$Plugins = 'E:\学偶\gakumas\GakuLoader\plugins',
    [string]$RestoreFrom,
    [string]$Dll = (Join-Path $PSScriptRoot 'dist/GakuSRM.dll')
)
$ErrorActionPreference='Stop'
$Plugins=(Resolve-Path -LiteralPath $Plugins).Path
$ui=Join-Path $Plugins 'GakuSRM.UI'
$index=Join-Path $ui 'index.html'
$target=Join-Path $Plugins 'GakuSRM.dll'
$script=Join-Path $ui 'picker.js'
$dict=Join-Path $Plugins 'GakuSRM_naming.tsv'
$js=Join-Path $PSScriptRoot 'ui/picker.js'
function Test-SrmPayload([string]$Part) {
    $manifest=Join-Path $PSScriptRoot 'SHA256SUMS.txt'
    if(!(Test-Path -LiteralPath $manifest -PathType Leaf)){return}
    $suffix='  '+$Part
    $entry=@([IO.File]::ReadAllLines($manifest) | Where-Object {$_.EndsWith($suffix,[StringComparison]::Ordinal)})
    if($entry.Count -ne 1 -or $entry[0].Length -ne 64+$suffix.Length -or
        (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot $Part) -Algorithm SHA256).Hash -ne $entry[0].Substring(0,64)){
        throw "安装包校验失败，请重新解压 $Part"
    }
}
if(!$RestoreFrom){
    if(!(Test-Path -LiteralPath $Dll -PathType Leaf) -or !(Test-Path -LiteralPath $js -PathType Leaf)){throw '缺少构建产物'}
    if(!$PSBoundParameters.ContainsKey('Dll')){Test-SrmPayload 'dist/GakuSRM.dll'}
    Test-SrmPayload 'ui/picker.js'
}
if(!(Test-Path -LiteralPath $target) -and !(Test-Path -LiteralPath $ui) -and !$RestoreFrom){
    $base=Join-Path $PSScriptRoot 'base/GakuSRM.UI'
    if(!(Test-Path -LiteralPath (Join-Path $PSScriptRoot 'SHA256SUMS.txt') -PathType Leaf)){throw '首次安装需要完整压缩包'}
    foreach($part in 'index.html','assets/index.js','assets/index.css','audio/manifest.json'){
        Test-SrmPayload ('base/GakuSRM.UI/'+$part)
    }
    $audio=@(Get-ChildItem -LiteralPath (Join-Path $base 'audio') -File -Filter '*.mp3')
    if($audio.Count -ne 317){throw '音效资源不完整，请重新解压'}
    foreach($f in $audio){Test-SrmPayload ('base/GakuSRM.UI/audio/'+$f.Name)}
    Test-SrmPayload 'base/GakuSRM_naming.tsv'
    $temp=Join-Path (Split-Path $Plugins -Parent) ('GakuSRM-stage-'+[guid]::NewGuid().ToString('N'))
    $stage=Join-Path $temp 'GakuSRM.UI'
    $addedUI=$false
    $addedDict=$false
    [IO.Directory]::CreateDirectory($temp) | Out-Null
    try {
        [IO.Directory]::CreateDirectory((Join-Path $stage 'assets')) | Out-Null
        [IO.Directory]::CreateDirectory((Join-Path $stage 'audio')) | Out-Null
        foreach($part in 'index.html','assets/index.js','assets/index.css','audio/manifest.json'){
            [IO.File]::Copy((Join-Path $base $part),(Join-Path $stage $part))
        }
        foreach($f in $audio){[IO.File]::Copy($f.FullName,(Join-Path $stage ('audio/'+$f.Name)))}
        [IO.File]::Copy($js,(Join-Path $stage 'picker.js'))
        $entry=Join-Path $stage 'index.html'
        $html=[IO.File]::ReadAllText($entry)
        if($html -notmatch '</body>'){throw 'UI 入口无效'}
        $html=$html -replace '</body>','<script data-gakusrm-picker src="./picker.js?v=04000" defer></script></body>'
        [IO.File]::WriteAllText($entry,$html,[Text.UTF8Encoding]::new($false))
        $binary=Join-Path $temp 'GakuSRM.dll'
        [IO.File]::Copy($Dll,$binary)
        if((Get-FileHash -LiteralPath $binary).Hash -ne (Get-FileHash -LiteralPath $Dll).Hash){throw 'DLL 校验失败'}
        [IO.Directory]::Move($stage,$ui)
        $addedUI=$true
        if(!(Test-Path -LiteralPath $dict)){
            [IO.File]::Copy((Join-Path $PSScriptRoot 'base/GakuSRM_naming.tsv'),$dict)
            $addedDict=$true
        }
        [IO.File]::Move($binary,$target)
    } catch {
        if($addedUI){[IO.Directory]::Move($ui,$stage)}
        if($addedDict){[IO.File]::Delete($dict)}
        throw
    } finally {
        Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue
    }
    Write-Host 'GakuSRM 首次安装完成'
    return
}
if (!(Test-Path -LiteralPath $target -PathType Leaf) -or !(Test-Path -LiteralPath $index -PathType Leaf)) {
    throw '安装不完整或无法回滚。为保护现有文件，未写入。请检查 GakuSRM.dll 和 GakuSRM.UI/index.html。'
}
if ($RestoreFrom) {
    $RestoreFrom=(Resolve-Path -LiteralPath $RestoreFrom).Path
    foreach ($part in 'GakuSRM.dll','GakuSRM.UI/index.html','picker-backup.txt') {
        if (!(Test-Path -LiteralPath (Join-Path $RestoreFrom $part) -PathType Leaf)) {throw "缺少备份文件 $part"}
    }
} else {
    foreach($part in 'assets/index.js','assets/index.css','audio/manifest.json'){
        if(!(Test-Path -LiteralPath (Join-Path $ui $part) -PathType Leaf)){throw "现有 UI 不完整，未覆盖 $part"}
    }
    $html=[IO.File]::ReadAllText($index)
    if ($html -notmatch '(?i)</body>') {throw '无法识别 UI 入口，已停止'}
    if ($html -notmatch 'data-gakusrm-picker') {
        if(Test-Path -LiteralPath $script){throw '已有其他 picker.js，已停止以保护文件'}
        $html=$html -replace '(?i)</body>','<script data-gakusrm-picker src="./picker.js?v=04000" defer></script></body>'
    } else {
        $html=$html -replace 'data-gakusrm-picker src="\./picker\.js\?v=[0-9]+"','data-gakusrm-picker src="./picker.js?v=04000"'
    }
}
$lock=[IO.File]::Open($target,'Open','ReadWrite','None')
$lock.Dispose()
$backup=Join-Path (Split-Path $Plugins -Parent) ('GakuSRM-backups/'+(Get-Date -Format 'yyyyMMdd-HHmmss-fffffff'))
New-Item -ItemType Directory -Path $backup -Force | Out-Null
foreach ($part in 'GakuSRM.dll','GakuSRM.UI','GakuSRM_naming.tsv','GakuSRM.log') {
    $path=Join-Path $Plugins $part
    if(Test-Path -LiteralPath $path){Copy-Item -LiteralPath $path -Destination $backup -Recurse -Force}
}
foreach ($part in 'GakuSRM.dll','GakuSRM.UI/index.html','GakuSRM.UI/picker.js') {
    $path=Join-Path $Plugins $part
    if((Test-Path -LiteralPath $path) -and (Get-FileHash -LiteralPath $path).Hash -ne (Get-FileHash -LiteralPath (Join-Path $backup $part)).Hash){throw '备份校验失败'}
}
Set-Content -LiteralPath (Join-Path $backup 'picker-backup.txt') -Value $Plugins
Write-Host "备份 $backup"
function Restore-PickerFiles([string]$Source) {
    Copy-Item -LiteralPath (Join-Path $Source 'GakuSRM.dll') -Destination $target -Force
    Copy-Item -LiteralPath (Join-Path $Source 'GakuSRM.UI/index.html') -Destination $index -Force
    $saved=Join-Path $Source 'GakuSRM.UI/picker.js'
    if(Test-Path -LiteralPath $saved){Copy-Item -LiteralPath $saved -Destination $script -Force}
    elseif(Test-Path -LiteralPath $script){Remove-Item -LiteralPath $script}
}
try {
    if($RestoreFrom){Restore-PickerFiles $RestoreFrom}
    else {
        Copy-Item -LiteralPath $Dll -Destination $target -Force
        Copy-Item -LiteralPath $js -Destination $script -Force
        [IO.File]::WriteAllText($index,$html,[Text.UTF8Encoding]::new($false))
        if((Get-FileHash -LiteralPath $script).Hash -ne (Get-FileHash -LiteralPath $js).Hash -or [IO.File]::ReadAllText($index) -cne $html){throw 'UI 校验失败'}
        if((Get-FileHash -LiteralPath $target).Hash -ne (Get-FileHash -LiteralPath $Dll).Hash){throw 'DLL 校验失败'}
    }
    Write-Host 'GakuSRM 文件更新完成'
} catch {
    Restore-PickerFiles $backup
    throw
}
