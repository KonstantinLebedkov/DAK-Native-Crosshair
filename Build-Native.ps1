param(
    [ValidateSet('2.2.0','2.3.0','3.2.0','3.3.0')][string]$Version='3.3.0',
    [ValidateSet('1.6.1170','1.7.104')][string]$Runtime='1.7.104',
    [Parameter(Mandatory=$true)][string]$DependencyRoot,
    [string]$CommonLibSource,
    [string]$PrebuiltSDK,
    [string]$CMake='cmake',
    [string]$Generator='Visual Studio 18 2026',
    [string]$BuildDir
)
$ErrorActionPreference='Stop'
$relative=@{'2.2.0'='Working/Release-2.2.0/Native';'2.3.0'='Working/migration-1.7.104/Native';'3.2.0'='Working/Release-3.2.0/Native'}
if($Version -eq '3.3.0'){$relative['3.3.0']="Working/Publication330-$Runtime/Native"}
if(!$BuildDir){$BuildDir=Join-Path $PSScriptRoot "build/$Version-$Runtime"}
$options=@('-S',(Join-Path $PSScriptRoot $relative[$Version]),'-B',$BuildDir,'-G',$Generator,'-A','x64',"-DCMAKE_PREFIX_PATH=$DependencyRoot")
if($Version -eq '2.3.0' -and !$CommonLibSource){throw 'Pass -CommonLibSource for the 1.7.104-compatible SDK used by 2.3.0.'}
if($CommonLibSource){$options+="-DDAK_COMMONLIB_SOURCE=$CommonLibSource"}
if($PrebuiltSDK){
    if($Version -notin @('3.2.0','3.3.0')){throw '-PrebuiltSDK is supported by the 3.2.0 and 3.3.0 projects.'}
    $options+="-DDAK_PREBUILT_SDK=$PrebuiltSDK"
}
& $CMake @options
if($LASTEXITCODE){throw 'CMake configure failed'}
& $CMake --build $BuildDir --config Release --target DAKNativeCrosshair --parallel 1
if($LASTEXITCODE){throw 'Native build failed'}
Write-Output "Built $BuildDir/Release/DAKNativeCrosshair.dll"
