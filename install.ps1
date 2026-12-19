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
if (!(Test-Path -LiteralPath $target -PathType Leaf) -or !(Test-Path -LiteralPath $index -PathType Leaf)) {
    throw '仅支持升级已安装 GakuSRM 的目录。请检查 DLL 和 GakuSRM.UI/index.html。'
}
if ($RestoreFrom) {
    $RestoreFrom=(Resolve-Path -LiteralPath $RestoreFrom).Path
    foreach ($part in 'GakuSRM.dll','GakuSRM.UI/index.html','picker-backup.txt') {
        if (!(Test-Path -LiteralPath (Join-Path $RestoreFrom $part) -PathType Leaf)) {throw "缺少备份文件 $part"}
    }
} else {
    $js=Join-Path $PSScriptRoot 'ui/picker.js'
    if (!(Test-Path -LiteralPath $Dll -PathType Leaf) -or !(Test-Path -LiteralPath $js -PathType Leaf)) {throw '缺少构建产物'}
    $html=[IO.File]::ReadAllText($index)
    if ($html -notmatch '(?i)</body>') {throw '无法识别 UI 入口，已停止'}
    if ($html -notmatch 'data-gakusrm-picker') {
        if(Test-Path -LiteralPath $script){throw '已有其他 picker.js，已停止以保护文件'}
        $html=$html -replace '(?i)</body>','<script data-gakusrm-picker src="./picker.js?v=03427" defer></script></body>'
    } else {
        $html=$html -replace 'data-gakusrm-picker src="\./picker\.js\?v=[0-9]+"','data-gakusrm-picker src="./picker.js?v=03427"'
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
        if((Get-FileHash -LiteralPath $target).Hash -ne (Get-FileHash -LiteralPath $Dll).Hash){throw 'DLL 校验失败'}
    }
    Write-Host 'GakuSRM 文件更新完成'
} catch {
    Restore-PickerFiles $backup
    throw
}
