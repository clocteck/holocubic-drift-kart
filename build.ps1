param(
    [string]$Compiler="$env:USERPROFILE\.platformio\packages\toolchain-xtensa-esp-elf\bin\xtensa-esp32s3-elf-gcc.exe",
    [string]$HostRoot='',
    [string]$EngineInclude="$PSScriptRoot\engine\include",
    [string]$Scratch="$env:TEMP\drift-kart",
    [string]$OutputDir="$PSScriptRoot\package\modules",
    [ValidateSet(224,256)][int]$RenderWidth=256
)
$ErrorActionPreference='Stop'
$EngineInclude=(Resolve-Path -LiteralPath $EngineInclude).Path
foreach($file in 'softgpu.h','engine.h','raster.h','s3r.h','s3r_types.h','s3r_model.h'){
    if(!(Test-Path -LiteralPath (Join-Path $EngineInclude $file))){throw "Missing SoftGPU header: $file"}
}
if(!(Select-String -LiteralPath (Join-Path $EngineInclude 'raster.h') -SimpleMatch 'S3R_SPLIT_MESH' -Quiet)){
    throw 'Use the SoftGPU 1.3.2 headers with split mesh support.'
}
$cc=(Resolve-Path -LiteralPath $Compiler).Path
$prefix=$cc -replace 'gcc.exe$',''
$abi=if($HostRoot){Join-Path $HostRoot 'src\dynmod'}else{Join-Path $PSScriptRoot 'firmware\include'}
if(!(Test-Path "$abi\module_abi.h")){throw 'Missing firmware ABI. Restore firmware/include or specify -HostRoot.'}
$dir=(New-Item -ItemType Directory -Force $Scratch).FullName
$dest=(New-Item -ItemType Directory -Force $OutputDir).FullName
$lib=Join-Path $PSScriptRoot 'engine\lib\libsoftgpu_split.a'
$flags=@('-std=gnu11','-DS3R_SPLIT_MESH','-DS3R_RENDER_ONLY',"-DKART_WIDTH=$RenderWidth",'-fno-strict-aliasing','-Wall','-Wextra','-Werror=implicit-function-declaration',
    "-I$PSScriptRoot\src","-I$EngineInclude",'-O3','-ffast-math','-ffp-contract=fast',
    '-ffunction-sections','-fdata-sections','-fvisibility=hidden','-mlongcalls','-fPIC','-fno-builtin',
    '-fno-jump-tables','-fno-tree-switch-conversion','-fno-tree-loop-distribute-patterns',"-I$abi")
$files=@(Get-ChildItem -LiteralPath "$PSScriptRoot\src" -Filter '*.c' | Sort-Object Name | Select-Object -ExpandProperty FullName)
$elf=Join-Path $dir 's3kart.elf'
$so=Join-Path $dest 's3kart.so'
& $cc @flags @files $lib -shared -nostdlib -nostartfiles '-Wl,--no-relax,-z,nocombreloc,--gc-sections,--strip-discarded,--no-undefined' -lgcc -o $elf
if($LASTEXITCODE){throw 'Link failed'}
$syms=& ($prefix+'readelf.exe') -W --dyn-syms $elf
if($LASTEXITCODE -or ($syms -match 'UND\s+\S+')){throw 'Unresolved symbols'}
foreach($symbol in 'module_create_v2','module_query_v1','module_luaopen_v1','module_destroy_v1'){
    if(!($syms -match "GLOBAL.* $symbol$")){throw "Missing $symbol"}
}
& ($prefix+'strip.exe') --strip-unneeded --remove-section=.comment --remove-section=.got.loc --remove-section=.dynamic --remove-section=.xt.lit --remove-section=.xt.prop --remove-section=.xtensa.info -o $so $elf
if($LASTEXITCODE){throw 'Strip failed'}
Get-FileHash $so -Algorithm SHA256 | Format-List
