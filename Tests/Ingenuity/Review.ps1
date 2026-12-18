# From the isolated worktree. Use Core's current admission script for the
# entire operation. The named phases never chain a second lease or publish.
param(
    [Parameter(Mandatory=$true)][ValidateSet('Build','Review','Play','Field','Walk','Forge','Create','Restart')][string]$Phase,
    [string]$FromRun,
    [string]$Lease = (Join-Path $PSScriptRoot '..\..\Tools\UnrealLease.py'),
    [string]$Engine = "$HOME\Epic Games\UE_5.9",
    [ValidateRange(0,180)][int]$WaitSeconds=0,
    [switch]$Shots,
    [switch]$Motion
)
$ErrorActionPreference='Stop'
$root=(Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$project=Join-Path $root 'UnwrittenLands.uproject'
$base=Join-Path $Engine 'Engine'
$field=$Phase -in @('Field','Walk')
$forge=$Phase -in @('Forge','Create','Restart')
$tag='IGE02-'+$(if ($field) { 'Field' } else { $Phase })+'-'+(Get-Date -Format 'yyyyMMdd-HHmmss')
if ($forge) { $tag='IGE03-Forge-'+(Get-Date -Format 'yyyyMMdd-HHmmss') }
if ($Phase -eq 'Build') { $tag='IGE03-Build-'+(Get-Date -Format 'yyyyMMdd-HHmmss') }
$log=Join-Path $root "Local\$tag.log"
$userDir=Join-Path $root "Local\$tag"
$peak=if ($Phase -eq 'Build') { 24GB } else { 12GB }
$receipts=16MB
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$env:LOCALAPPDATA\AeroStorageWatch\ReserveGuard.ps1" -EstimatedCBytes $peak -EstimatedDBytes $receipts
if ($LASTEXITCODE) { exit $LASTEXITCODE }
Push-Location -LiteralPath $root
try {
    if (!(Test-Path -LiteralPath 'Local')) { New-Item -ItemType Directory -Path 'Local' | Out-Null }
    if ($Phase -eq 'Build') {
        $program=Join-Path $base 'Build\BatchFiles\Build.bat'
        $options=@('UnwrittenLandsEditor','Win64','Development',"-Project=$project",
            '-MaxParallelActions=3','-NoHotReloadFromIDE','-NoUBA',"-Log=$log")
    } else {
        if (Test-Path -LiteralPath $userDir) { throw 'Use a fresh private test profile' }
        if ($field -and !(Test-Path (Join-Path $root 'Source\UnwrittenLands\UI\WayfinderWorkshop.cpp'))) {
            throw 'Field mode needs the private Wayfinder workshop adapter before Build'
        }
        $program=Join-Path $base 'Binaries\Win64\UnrealEditor.exe'
        $map=if ($field) { '/Game/UnwrittenLands/Worlds/Maps/L_Windward' } else { '/Engine/Maps/Entry?game=/Script/UnwrittenLands.IngenuityMode' }
        $options=@($project,$map,
            '-game','-NoAutoRecompile','-NoLiveCoding','-NoP4','-NoSplash',
            '-SaveToUserDir',"-UserDir=$userDir","-ABSLOG=$log",'-NoSaveConfig','-NoIniChanges',
            '-windowed','-ResX=1280','-ResY=720')
        if ($forge) {
            $options+=@('-WaymarkTest','-IngenuityForge')
            if ($Phase -eq 'Create') {
                $options+='-ForgePlay'
            } else {
                $options+=@('-ForgeReview','-unattended','-RenderOffscreen','-UseFixedTimeStep','-FPS=60','-NoSound')
                if ($Phase -eq 'Restart') {
                    if ($FromRun -cnotmatch '^IGE03-Forge-[0-9]{8}-[0-9]{6}$' -or $FromRun -eq $tag) {
                        throw 'Specify the earlier private Forge run name'
                    }
                    $source=Join-Path $root "Local\$FromRun\Saved\Assembly.igf"
                    $before=Get-Item -LiteralPath $source
                    if ($before.Length -ne 585 -or ($before.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
                        throw 'Expected the original eight-part test assembly'
                    }
                    $hash=(Get-FileHash -LiteralPath $source).Hash
                    $saved=New-Item -ItemType Directory -Path (Join-Path $userDir 'Saved')
                    $copy=Join-Path $saved.FullName 'Assembly.igf'
                    [IO.File]::Copy($source,$copy,$false)
                    if ((Get-FileHash -LiteralPath $copy).Hash -ne $hash) { throw 'Copy changed' }
                    $options+='-ForgeRestart'
                } elseif ($Motion) { $options+='-IngenuityMotion' }
            }
        } elseif ($field) {
            $options+=@('-IngenuityField','-WaymarkTest','-WayfinderSkipFront')
            if ($Phase -eq 'Field') {
                $options+=@('-IngenuityFieldReview','-unattended','-RenderOffscreen','-NoSound')
            } else {
                $options+='-IngenuityFieldPlay'
            }
        } elseif ($Phase -eq 'Review') {
            $options+=@('-WaymarkTest','-unattended','-RenderOffscreen','-IngenuityReview',
                '-UseFixedTimeStep','-FPS=60','-NoSound')
            if ($Shots) { $options+='-IngenuityShots' }
            if ($Motion) { $options+='-IngenuityMotion' }
        }
    }
    Write-Output "$tag  $log"
    python -B $Lease --wait $WaitSeconds ingenuity $tag $peak $receipts $program @options
    $result=$LASTEXITCODE
    if ($result -eq 0 -and $Phase -in @('Forge','Restart')) {
        $events=Select-String -LiteralPath $log -Pattern 'INGENUITY FORGE '
        $events.Line
        if (!($events.Line -match 'INGENUITY FORGE route PASS')) { throw 'Forge route incomplete' }
        if ($Phase -eq 'Restart' -and ((Get-FileHash -LiteralPath $source).Hash -ne $hash -or
            (Get-FileHash -LiteralPath $copy).Hash -ne $hash)) { throw 'Restart changed a record' }
    } elseif ($result -eq 0 -and $Phase -eq 'Field') {
        python -B (Join-Path $PSScriptRoot 'FieldAudit.py') $log $userDir
        if ($LASTEXITCODE) { throw 'Windward workshop audit failed' }
    } elseif ($result -eq 0 -and $Phase -eq 'Review') {
        $events=Select-String -LiteralPath $log -Pattern 'INGENUITY '
        $events.Line
        if (!($events.Line -match 'INGENUITY route PASS') -or !($events.Line -match 'INGENUITY PortV1 mass_uL=1000000000')) {
            throw 'No successful route and store receipt in Unreal log'
        }
        $checks=@($log,$userDir)
        if ($Shots) { $checks+='stills' }
        if ($Motion) { $checks+='motion' }
        python -B (Join-Path $PSScriptRoot 'Audit.py') @checks
        if ($LASTEXITCODE) { throw 'Workshop audit failed' }
    }
    exit $result
} finally {
    Pop-Location
}
