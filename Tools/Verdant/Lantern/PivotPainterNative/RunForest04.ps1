# Run only under root's explicit exclusive native/source-author lease.
[CmdletBinding()]
param([ValidateSet('Build','Audit','Convert')][string]$Phase,[string]$ApprovedHash='')
$ErrorActionPreference='Stop'
$Root='D:\UnwrittenLands\Forest04PivotAuthor'
$GameRoot='D:\UnwrittenLands'
if(!(Test-Path -LiteralPath "$Root\Saved\Forest04Input.json") -or (Get-Item -LiteralPath $Root).FullName -ne $Root){throw 'Exact isolated Forest04 project required'}
if(Test-Path -LiteralPath "$GameRoot\active.json"){throw 'Canonical native worker owns slot'}
if(Test-Path -LiteralPath "$GameRoot\lantern-private-installed.json"){throw 'Canonical private install lease remains'}
if(Get-Process UnrealEditor*,UnwrittenLands* -ErrorAction SilentlyContinue){throw 'Owner/native process owns slot'}
if((Get-PSDrive D).Free -lt 50GB){throw 'D reserve plus bounded build allowance required'}
$env:TEMP="$GameRoot\BuildRuntime\Temp";$env:TMP=$env:TEMP;$env:DOTNET_CLI_HOME="$GameRoot\BuildRuntime\DotNet"
Set-Item Env:UE-LocalDataCachePath "$GameRoot\BuildRuntime\DDC"
Set-Item Env:UE-ZenDataPath "$GameRoot\BuildRuntime\Zen"
Set-Item Env:UE-SharedDataCachePath 'None'
$UE=Join-Path $HOME 'Epic Games\UE_5.9'
$Native="$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$Plugin="$Root\Plugins\LanternPivotAudit"
$Project="$Root\Forest04PivotAuthor.uproject"
$Stamp=Get-Date -Format 'yyyyMMdd-HHmmss'
if($Phase -eq 'Build'){
    $Out="$Root\PluginBuild-$Stamp"
    if(Test-Path -LiteralPath $Out){throw 'Fresh plugin package required'}
    & "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildPlugin "-Plugin=$Plugin\LanternPivotAudit.uplugin" "-Package=$Out" -TargetPlatforms=Win64 -Rocket -NoP4 -Unattended
    if($LASTEXITCODE){throw 'Private native plugin build failed'}
    $Bin="$Out\Binaries\Win64"
    if(!(Test-Path -LiteralPath "$Bin\UnrealEditor-LanternPivotAudit.dll")){throw 'Expected exact editor plugin binary absent'}
    if(Test-Path -LiteralPath "$Plugin\Binaries"){throw 'Existing plugin binaries preserved; inspect before replacement'}
    Copy-Item -LiteralPath "$Out\Binaries" -Destination "$Plugin\Binaries" -Recurse
    Get-FileHash -LiteralPath "$Plugin\Binaries\Win64\UnrealEditor-LanternPivotAudit.dll"
    exit
}
if(!(Test-Path -LiteralPath "$Plugin\Binaries\Win64\UnrealEditor-LanternPivotAudit.dll")){throw 'Exact editor plugin not built'}
$Audit="$Root\Saved\Forest04-preflight.txt"
$Report=$Audit
$Args=@($Project,'-run=LanternPivotAudit','-unattended','-nop4','-nosplash',"-ZenDataPath=$GameRoot\BuildRuntime\Zen","-LocalDataCachePath=$GameRoot\BuildRuntime\DDC","-abslog=$Root\Saved\Forest04-$Phase-$Stamp.log")
if($Phase -eq 'Audit'){$Args+=@('-nullrhi')}
else{
    if(!(Test-Path -LiteralPath $Audit) -or (Get-FileHash -LiteralPath $Audit).Hash.ToLower() -ne $ApprovedHash.ToLower()){throw 'Exact independently reviewed preflight hash required'}
    if(!(Select-String -LiteralPath $Audit -SimpleMatch 'LANTERN_PP_PREFLIGHT PASS')){throw 'Preflight did not pass'}
    $Report="$Root\Saved\Forest04-conversion-$Stamp.txt"
    $Args+=@('-Convert',"-ApprovedPreflight=$Audit",'-RenderOffscreen','-AllowCommandletRendering','-d3d12')
}
if(Test-Path -LiteralPath $Report){throw 'Existing evidence preserved'}
$Args+=@("-PivotReport=$Report")
& $Native @Args
if($LASTEXITCODE){throw "Native $Phase failed; preserve exact log and report"}
Get-Content -LiteralPath $Report
Get-FileHash -LiteralPath $Report
