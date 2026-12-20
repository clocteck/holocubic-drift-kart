param(
    [string]$Zig = 'zig',
    [string]$EngineRoot = "$PSScriptRoot/../../holocubic-softgpu",
    [string]$Scratch = "$env:TEMP/drift-kart-host",
    [ValidateSet(224,256)][int]$RenderWidth=256
)
$ErrorActionPreference='Stop'
$cc=(Get-Command $Zig).Source
$EngineRoot=(Resolve-Path -LiteralPath $EngineRoot).Path
$core=(Resolve-Path "$EngineRoot/src").Path
$root=(Resolve-Path "$PSScriptRoot/..").Path
$src="$root/src"
$dir=(New-Item -ItemType Directory -Force -Path $Scratch).FullName
$flags=@('cc','-std=gnu11','-O2','-fno-fast-math','-ffp-contract=off','-fno-strict-aliasing',
    '-fno-sanitize=undefined','-march=x86_64',"-DKART_WIDTH=$RenderWidth","-I$src","-I$EngineRoot/include")
$engine=Get-ChildItem "$core/*.c" | Select-Object -ExpandProperty FullName
$track=@('circuit','scenery','tunnel','roadside','daylight')
function Build-HostTest([string]$name,[string[]]$files,[string]$entry="$PSScriptRoot/$name.c"){
    $inputs=@($files | ForEach-Object { "$src/$_.c" })
    & $cc @flags @engine @inputs $entry -o "$name.exe"
    if($LASTEXITCODE){throw "Compile failed for $name"}
}
function Invoke-HostTest([string]$name,[string[]]$params,[string]$log=$name){
    & "./$name.exe" @params | Tee-Object -FilePath "$log.log"
    if($LASTEXITCODE){throw "Check failed for $name"}
}
Push-Location $dir
try {
    Build-HostTest 'speed' @('game','karts')
    Invoke-HostTest 'speed'
    Build-HostTest 'handling' @('game','karts')
    Invoke-HostTest 'handling' @('handling.csv')
    Build-HostTest 'coast' @('game','karts')
    Invoke-HostTest 'coast'
    Build-HostTest 'hit' @('game','karts')
    Invoke-HostTest 'hit'
    Build-HostTest 'sound' @('sfx')
    Invoke-HostTest 'sound' @("$root/package/sfx.pcm")
    Build-HostTest 'models' @()
    Invoke-HostTest 'models'
    Build-HostTest 'roads' $track
    Invoke-HostTest 'roads'
    Build-HostTest 'landmarks' $track
    Invoke-HostTest 'landmarks'
    $track+=@('vista','vista_models')
    Build-HostTest 'count' $track
    Invoke-HostTest 'count'
    Build-HostTest 'detailprobe' $track
    Invoke-HostTest 'detailprobe'
    # Trace each draw using its original plot address, including alternate LOD.
    $exposure=@($track | Where-Object { $_ -ne 'vista' })+@('details')
    Build-HostTest 'exposure' $exposure
    Invoke-HostTest 'exposure' @('30000')
    $play=$track+@('game','details','karts','fx')
    # league.c includes game.c to observe individual finish times.
    Build-HostTest 'league' ($track+@('details','karts','fx'))
    foreach ($id in 0..4){
        Invoke-HostTest 'league' @("$id",'42') "league-$id"
    }
    Build-HostTest 'uturn' $play
    Invoke-HostTest 'uturn'
    Build-HostTest 'drive' $play
    Invoke-HostTest 'drive' @('1','0','1','2','0') 'drive-2-0-1'
    Invoke-HostTest 'drive' @('8','4','3','2','0') 'drive-2-4-3'
    Build-HostTest 'preview' ($play+@('hud','showroom')) "$root/tools/preview.c"
    Invoke-HostTest 'preview' @('preview.raw')
    Invoke-HostTest 'preview' @('preview-en.raw','en') 'preview-en'
    Write-Host "Host tests passed. Output saved in $dir"
}finally{
    Pop-Location
}
