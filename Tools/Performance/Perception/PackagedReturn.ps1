# Private packaged camera reversal. Use UnrealLease.py core on a verified Windward slot.
param(
    [Parameter(Mandatory)][ValidateRange(90,9999)][int]$Slot,
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9]{1,20}$')][string]$Run,
    [switch]$Bank,
    [switch]$BankPressure
)
$ErrorActionPreference='Stop'
if($BankPressure -and !$Bank){throw 'Use -Bank with -BankPressure'}
$root=$env:UNWRITTEN_REVIEW_ROOT
$signal=$env:UNWRITTEN_REVIEW_YIELD
if(!$root -or !$signal -or !(Test-Path -LiteralPath ([IO.Path]::ChangeExtension($signal,'json')))){throw 'Require review lease'}
$id='{0:000}' -f $Slot
$base="$root\Tests\$id-$Run"
$receipt=Get-Content -LiteralPath "$root\Slots\$Slot\receipt.json" -Raw|ConvertFrom-Json
foreach($file in 'latest.json',"Evidence\$id-verified.json","Evidence\$id-published.json"){
    $record=Get-Content -LiteralPath "$root\$file" -Raw|ConvertFrom-Json
    if(!$receipt.sha -or $record.sha -ne $receipt.sha -or $record.id -ne $Slot -or $receipt.id -ne $Slot){
        throw 'Unverified slot or changed revision'
    }
}
if(Test-Path -LiteralPath $base){throw 'Use a fresh run name'}
function Confirm-MeadowWindow {
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$env:LOCALAPPDATA\AeroStorageWatch\ReserveGuard.ps1" -EstimatedCBytes 4294967296 -EstimatedDBytes 1610612736
    if($LASTEXITCODE){throw 'Storage'}
    if((Get-Process UnwrittenLands*,UnrealGame* -ErrorAction SilentlyContinue) -or
       (Test-Path -LiteralPath $signal) -or (Get-ChildItem -LiteralPath $root -Filter 'lease-*')){throw 'Player priority'}
}
# Sprint for four seconds. Turn at the measured Windward elevation.
# BugItGo switches to ghost mode. Restore walking within the same frame.
$events=@('0 Input.+key W','0 Input.+key LeftShift','116 Shot','120 BugItGo 2916 0 782.45 0 180 0','120 Walk',
          '121 Shot','123 Shot','126 Shot','135 Shot','150 Shot','180 Shot','220 Shot','232 Input.-key W')
$clock='-fps=30 -seconds=9'
if($Bank){
    # Approach tile -3/-5 at eye level, leave it behind the camera, then
    # return from exactly the same launch position. No writes to a waymark.
    $clock='-fps=20 -seconds=13 -RootAudit -StoneAudit'
    $pose='BugItGo -2940 -4680 4800 -16 -94 0'
    $seeds='getall HierarchicalInstancedStaticMeshComponent InstancingRandomSeed'
    $events=@('12 Input.+key V','14 Input.-key V',"22 $pose",'22 Walk',
        '85 Shot','93 Shot','99 Shot',"100 $seeds",'104 Shot')
    if($BankPressure){
        # Extend the excursion far enough to force the 48-key ceiling.
        $events+=@('108 BugItGo -1850 -600 2200 0 72 0','138 Shot',"141 $seeds",
            "145 $pose",'145 Walk','208 Shot','222 Shot',"223 $seeds",'227 Shot')
    }else{
        $events+=@('108 BugItGo -2900 -1500 2200 0 90 0','113 Shot',"114 $seeds",
            "116 $pose",'116 Walk','179 Shot','193 Shot',"194 $seeds",'198 Shot')
    }
}
$commands=foreach($event in $events){
    $frame,$cmd=$event.Split(' ',2)
    ('defer '*[int]$frame)+$cmd
}
foreach($arm in 'Stock','Normal'){
    Confirm-MeadowWindow
    $folder="$base-$arm"
    $log="$root\Evidence\$id-$Run-$arm.log"
    if((Test-Path -LiteralPath $folder) -or (Test-Path -LiteralPath $log)){throw 'Preserve previous evidence'}
    $null=New-Item -ItemType Directory -Path $folder
    $flags="-unattended -NoSound -nosplash -RenderOffscreen -MeadowAudit -ResX=1280 -ResY=720 -Windowed -SaveToUserDir -benchmark $clock -UserDir=$folder -abslog=$log"
    if($arm -eq 'Stock'){$flags+=' -MeadowStock'}
    $flags+=' -LogCmds="LogCharacterMovement VeryVerbose" -ExecCmds="'+($commands -join ',')+'"'
    if($flags.Length -gt 15600){throw 'Too many deferred commands'}
    $p=Start-Process -WindowStyle Hidden -FilePath "$root\Slots\$Slot\Windows\UnwrittenLands.exe" -ArgumentList $flags -PassThru
    $p.WaitForExit()
    $data=Get-Content -LiteralPath $log -Raw
    if($p.ExitCode -or $data -notmatch 'LogExit: Exiting\.' -or
       $data -match 'Fatal error|Ensure condition|Failed to compile Material|GENESIS_REVIEW YIELD' -or
       $data -notmatch 'GENESIS_ISLAND digest=84a44bd3 vertices=66049' -or
       $data -notmatch 'GENESIS_DISCOVERY gaze=active field=ready'){throw "Check $arm"}
    $points=[regex]::Matches($data,'FindFloor: BP_ThirdPersonCharacter.*?X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)')
    if($Bank){
        # Coast::Unit(1166,-3,-5,133) mapped to the HISM seed. Check
        # residency before, during and after looking away, independent of fit logs.
        $phases=$data -split 'LogCheatManager: BugItGo to:'
        $target='\.InstancingRandomSeed = 780200064\b'
        for($phase=1;$phase -le 3;$phase++){
            if($phases[$phase] -notmatch '\.InstancingRandomSeed = \d+' -or
               ($phases[$phase] -match $target) -ne ($phase -ne 2)){throw "Check $arm bank phase $phase"}
        }
        $roots=[regex]::Matches($data,'GENESIS_ROOTS tile=-3/-5 kept=153 seated=15 narrowed=7 initial_cm=29\.474 residual_cm=0\.00000')
        $fits=[regex]::Matches($data,'GENESIS_GRASS_FIT tile=-3/-5 .*?placement_us=([\d.]+)')
        $expected=if($arm -eq 'Stock' -or $BankPressure){2}else{1}
        if($BankPressure -and $arm -eq 'Normal' -and $data -notmatch 'GENESIS_REUSE .* retired=48\b'){
            throw 'Retirement pressure not exercised'
        }
        if($data -notmatch 'GENESIS_VIEW first=1 ' -or $roots.Count -ne $expected -or $fits.Count -ne $expected -or
           [regex]::Matches($data,'LogCheatManager: BugItGo to:').Count -ne 3 -or
           $points.Count -lt 50 -or [double]$points[-1].Groups[2].Value -gt -4500){throw "Check bank $arm"}
        Write-Output "$arm first fit $($fits[0].Groups[1].Value) us, $expected placements"
    }elseif($points.Count -lt 150 -or $data -notmatch 'LogCheatManager: BugItGo to:' -or
       !($points | Where-Object {[double]$_.Groups[1].Value -gt 2900}) -or
       [double]$points[-1].Groups[1].Value -gt 1320){throw "Missing return $arm"}
    $samples=@($points | ForEach-Object { $_.Groups[1..3].Value -join ',' })
    $images=@(Get-ChildItem -LiteralPath "$folder\Saved\Screenshots" -Recurse -Filter '*.png')
    if($images.Count -ne 8){throw "Incomplete image sequence $arm"}
    if($arm -eq 'Stock'){
        if($data -match 'GENESIS_REUSE '){throw 'Unexpected reuse'}
        $reference=$samples
    }else{
        if($data -notmatch 'GENESIS_REUSE hits=[1-9]'){throw 'No reuse observed'}
        if(Compare-Object $reference $samples -SyncWindow 0){throw 'Different floor samples'}
    }
    Write-Output "$arm completed $($points.Count) floor samples and eight frames"
}
