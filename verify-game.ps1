param(
  [Parameter(Mandatory)][string]$GameRoot,
  [string]$Shortcut,
  [int]$TimeoutSeconds=120
)
$ErrorActionPreference='Stop'
$base=(Resolve-Path -LiteralPath $GameRoot).Path.TrimEnd('\')+'\'
$plugins=Join-Path $base 'GakuLoader\plugins'
$log=Join-Path $plugins 'GakuSRM.log'
if ((Get-FileHash -LiteralPath (Join-Path $plugins 'GakuSRM.dll')).Hash -ne
    (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot 'dist\GakuSRM.dll')).Hash) {
    throw '当前安装的 DLL 与包内版本不同'
}
$ws=New-Object -ComObject WScript.Shell
if (!$Shortcut) {
    $desktop=@([Environment]::GetFolderPath('DesktopDirectory'),[Environment]::GetFolderPath('CommonDesktopDirectory')) | Select-Object -Unique
    $matchesFound=@(foreach ($folder in $desktop) {
        if(!$folder -or !(Test-Path -LiteralPath $folder)){continue}
        foreach ($link in Get-ChildItem -LiteralPath $folder -File -Filter '*.lnk') {
            $path=$ws.CreateShortcut($link.FullName).TargetPath
            if($path -and $path.StartsWith($base,[StringComparison]::OrdinalIgnoreCase) -and
                [IO.Path]::GetFileName($path) -match '^(gakumas|gakumaslauncher|gakuloader)\.exe$'){$link.FullName}
        }
    })
    if ($matchesFound.Count -ne 1){throw '无法唯一匹配游戏快捷方式。请用 -Shortcut 指定桌面 .lnk 文件。'}
    $Shortcut=$matchesFound[0]
}
if ([IO.Path]::GetExtension($Shortcut) -ne '.lnk' -or !(Test-Path -LiteralPath $Shortcut -PathType Leaf)){throw '无效的快捷方式'}
if(Get-Process -Name gakumas -ErrorAction SilentlyContinue){throw '游戏已运行，请先退出'}
$offset=0
if(Test-Path -LiteralPath $log){$offset=(Get-Item -LiteralPath $log).Length}
Start-Process -FilePath $Shortcut
$end=(Get-Date).AddSeconds($TimeoutSeconds)
while((Get-Date) -lt $end) {
    Start-Sleep -Seconds 2
    if(!(Test-Path -LiteralPath $log)){continue}
    $stream=[IO.File]::Open($log,'Open','Read','ReadWrite')
    try {
        if($stream.Length -lt $offset){$offset=0}
        $stream.Position=$offset
        $reader=[IO.StreamReader]::new($stream)
        $fresh=$reader.ReadToEnd()
    } finally {$stream.Dispose()}
    if($fresh -match '\[SRM\] api ready=1' -and $fresh -match '\[SRM\] tick alive 15s 0\.4\.1-preview\.11') {
        $fresh -split '\r?\n' | Where-Object {$_ -match '\[Pick\]|api ready=|invoke|scene scan|scene array|tick alive|items=|exception'}
        Write-Host '本次启动已连续进入 Tick 至少 15 秒。请在游戏里验证场景列表、点选和恢复。'
        return
    }
}
throw '未检测到本次启动 15 秒存活标记。请检查 GakuLoader 和 GakuSRM 的日志。'
