# Use Tools/UnrealLease.py core. A timing capture is inappropriate on this visual route.
param(
    [Parameter(Mandatory)][ValidateRange(93,9999)][int]$Slot,
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9]{1,20}$')][string]$Run,
    [switch]$Motion,
    [switch]$FromArrival
)
$ErrorActionPreference='Stop'
$root=$env:UNWRITTEN_REVIEW_ROOT
$signal=$env:UNWRITTEN_REVIEW_YIELD
if(!$root -or !$signal -or !(Test-Path -LiteralPath ([IO.Path]::ChangeExtension($signal,'json')))){throw 'Require review lease'}
$id='{0:000}' -f $Slot
$folder="$root\Tests\$id-$Run"
$log="$root\Evidence\$id-$Run.log"
$receipt=Get-Content -LiteralPath "$root\Slots\$Slot\receipt.json" -Raw|ConvertFrom-Json
foreach($file in "Evidence\$id-verified.json","Evidence\$id-published.json"){
    $record=Get-Content -LiteralPath "$root\$file" -Raw|ConvertFrom-Json
    if(!$receipt.sha -or $record.sha -ne $receipt.sha -or $record.id -ne $Slot -or $receipt.id -ne $Slot){
        throw 'Unverified slot or changed revision'
    }
}
if((Test-Path -LiteralPath $folder) -or (Test-Path -LiteralPath $log)){throw 'Use a fresh name'}
if((Get-Process UnwrittenLands*,UnrealGame* -ErrorAction SilentlyContinue) -or
   (Test-Path -LiteralPath $signal) -or (Get-ChildItem -LiteralPath $root -Filter 'lease-*')){throw 'Player priority'}
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$env:LOCALAPPDATA\AeroStorageWatch\ReserveGuard.ps1" -EstimatedCBytes 4294967296 -EstimatedDBytes 2147483648
if($LASTEXITCODE){throw 'Storage'}
$null=New-Item -ItemType Directory -Path $folder
# Same ordinary third-person camera in each release. Drop to the bank, restore walking,
# walk across the thread, stop and let it flow around the stationary boots.
$events=@('6:BugItGo -638 -1340 1060 -33 -90 0','6:Walk','48:Input.+key W','72:Input.-key W')
$shots=if($Motion){36..131}else{36,53,66,84,110,131}
if($FromArrival){
    # Grounded route from the actual spawn, default keys and follow camera.
    # Walk back-left for about two seconds, then left for another 2.6 s.
    $events=@('5:Input.+key S','5:Input.+key A','53:Input.-key S','116:Input.-key A')
    $shots=if($Motion){48..143}else{2,40,80,100,120,143}
}
foreach($frame in $shots){$events+="$frame"+':Shot'}
$flags="-unattended -DeterministicAudio -CoastAudio -nosplash -RenderOffscreen -ResX=1440 -ResY=900 -Windowed -SaveToUserDir -Deterministic -fps=24 -seconds=8 -UserDir=$folder -abslog=$log"
$flags+=' -LogCmds="LogCharacterMovement VeryVerbose" -ExecCmds="defer defer CsvProfile FRAMES=148" -csvExecCmds="'+($events -join ',')+'"'
$p=Start-Process -WindowStyle Hidden -FilePath "$root\Slots\$Slot\Windows\UnwrittenLands.exe" -ArgumentList $flags -PassThru
$p.WaitForExit()
$data=Get-Content -LiteralPath $log -Raw
if($p.ExitCode -or $data -notmatch 'LogExit: Exiting\.' -or
   $data -match 'Fatal error|Ensure condition|Failed to compile Material|GENESIS_REVIEW YIELD' -or
   $data -notmatch 'GENESIS_ISLAND digest=84a44bd3 vertices=66049' -or
   $data -notmatch 'GENESIS_DISCOVERY gaze=active field=ready' -or
   (($data -match 'LogCheatManager: BugItGo to:') -eq [bool]$FromArrival)){throw 'Check route'}
$points=[regex]::Matches($data,'FindFloor: BP_ThirdPersonCharacter.*?X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)')
$images=@(Get-ChildItem -LiteralPath "$folder\Saved\Screenshots" -Recurse -Filter '*.png')
if($images.Count -ne $shots.Count -or $points.Count -lt 40){throw 'Incomplete route'}
# Windows PowerShell 5.1 forwards negative indices to MatchCollection.
$end=[double]$points[$points.Count-1].Groups[2].Value
if($end -gt -1520 -or $end -lt -2040){throw "No crossing $end"}
if($FromArrival -and ([Math]::Abs([double]$points[0].Groups[1].Value) -gt 1 -or
   [Math]::Abs([double]$points[0].Groups[2].Value) -gt 1)){throw 'Wrong arrival'}
if($Slot -ge 94 -and $data -notmatch 'GENESIS_CREEK_AUDIO .*voices=1/'){throw 'No runnel voice'}
Write-Output "$id $($receipt.sha) $($images.Count) images, $($points.Count) floor samples, final Y $end cm"
