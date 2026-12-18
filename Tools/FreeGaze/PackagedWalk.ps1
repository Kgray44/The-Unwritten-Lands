# Run through UnrealLease.py core against a published slot. No player profiles.
param(
    [Parameter(Mandatory)][int]$Slot,
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9]{1,24}$')][string]$Run,
    [switch]$PhotoReview
)
$ErrorActionPreference='Stop'
$root=$env:UNWRITTEN_REVIEW_ROOT
if(!$root -or !$env:UNWRITTEN_REVIEW_YIELD -or $Slot -lt 85){throw 'Requires a leased camera review'}
if($PhotoReview -and $Slot -lt 88){throw 'Requires the reworked field camera'}
$key='{0:000}' -f $Slot
$base="$root\Tests\$key-$Run"
$receipt=Get-Content -LiteralPath "$root\Slots\$Slot\receipt.json" -Raw | ConvertFrom-Json
foreach($file in 'latest.json',"Evidence\$key-verified.json","Evidence\$key-published.json"){
    $check=Get-Content -LiteralPath "$root\$file" -Raw | ConvertFrom-Json
    if(!$receipt.sha -or $receipt.id -ne $Slot -or $check.sha -ne $receipt.sha -or $check.id -ne $Slot){
        throw 'Revision changed'
    }
}
if(Test-Path -LiteralPath $base){throw 'Use a new run name'}
function Confirm-ReviewWindow {
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$env:LOCALAPPDATA\AeroStorageWatch\ReserveGuard.ps1" -EstimatedCBytes 4294967296 -EstimatedDBytes 1610612736
    if($LASTEXITCODE){throw 'Storage'}
    if((Get-Process -Name UnwrittenLands*,UnrealGame* -ErrorAction SilentlyContinue) -or
       (Test-Path -LiteralPath $env:UNWRITTEN_REVIEW_YIELD) -or
       (Get-ChildItem -LiteralPath $root -Filter 'lease-*')){throw 'Player priority'}
}
Confirm-ReviewWindow
$folder=New-Item -ItemType Directory -Path "$base\Saved\Preferences"
$keys=Join-Path $folder.FullName 'Keys-0.ini'
Set-Content -LiteralPath $keys -Value @('W=C','V=Q') -Encoding Ascii
$before=(Get-FileHash -LiteralPath $keys).Hash
foreach($mode in 'Walk','Restart','Stock'){
    Confirm-ReviewWindow
    $log="$root\Evidence\$key-$Run-$mode.log"
    if(Test-Path -LiteralPath $log){throw 'Evidence exists'}
    $flags="-unattended -NoSound -nosplash -RenderOffscreen -ResX=1280 -ResY=720 -Windowed -SaveToUserDir -benchmark -fps=30 -UserDir=$base -abslog=$log"
    if($mode -eq 'Stock'){$flags+=' -StockCamera'}
    if($mode -eq 'Restart'){
        # One deferred command per frame. Each press goes through controller InputKey.
        $sequence=@('17 Input.+key W','20 Input.-key W','38 Shot',
            '45 Input.+key RightMouseButton','48 Input.-key RightMouseButton','70 Shot',
            '76 Input.+key LeftMouseButton','79 Input.-key LeftMouseButton',
            '105 Input.+key RightMouseButton','108 Input.-key RightMouseButton',
            '132 Input.+key W','135 Input.-key W','156 Input.+key Q','159 Input.-key Q','188 Shot')
        $duration=7
        if($PhotoReview){
            # Keep the same inherited controls and shot. Use DebugShot to
            # capture the guide texture without pressing the shutter again.
            $sequence=$sequence[0..7]+@(
                '105 Input.+key PageUp','108 Input.-key PageUp','136 Shot',
                '141 Input.+key I','144 Input.-key I','171 Shot',
                '176 Input.+key PageUp','179 Input.-key PageUp',
                '187 Input.+key RightMouseButton','190 Input.-key RightMouseButton',
                '212 Input.+key W','215 Input.-key W','236 Input.+key Q','239 Input.-key Q','266 Shot')
            $duration=10
            # Retain elapsed time at 24 Hz so deferred commands fit the
            # 16,384 character UE command line, including bootstrap arguments.
            $flags=$flags.Replace('-fps=30','-fps=24')+' -FieldEvidence'
        }
        $commands=foreach($event in $sequence){
            $frame,$command=$event.Split(' ',2)
            if($PhotoReview){$frame=[Math]::Round([int]$frame*.8)}
            ('defer '*[int]$frame)+$command
        }
        $flags+=" -seconds=$duration"+' -FieldLatency -ExecCmds="'+($commands -join ',')+'"'
    }else{
        $flags+=' -seconds=3 -LogCmds="LogCharacterMovement VeryVerbose" -ExecCmds="Input.+key C"'
    }
    if($flags.Length -gt 15800){throw 'Review arguments too long'}
    $p=Start-Process -WindowStyle Hidden -FilePath "$root\Slots\$Slot\Windows\UnwrittenLands.exe" -ArgumentList $flags -PassThru
    $p.WaitForExit()
    if($p.ExitCode -ne 0){throw "Game exit $($p.ExitCode)"}
    $data=Get-Content -LiteralPath $log -Raw
    if($data -notmatch 'LogExit: Exiting\.' -or $data -match 'Fatal error|Ensure condition|Failed to compile Material'){throw "Inspect $mode log"}
    if(($data -match 'GENESIS_DISCOVERY gaze=active field=ready') -ne ($mode -ne 'Stock')){throw "Wrong camera mode $mode"}
    if((Get-FileHash -LiteralPath $keys).Hash -ne $before -or (Get-ChildItem -LiteralPath $folder.FullName -Filter 'Keys-0-*.ini')){
        throw 'Inherited profile changed'
    }
    if($mode -eq 'Restart'){
        $pictures=@(Get-ChildItem -LiteralPath "$base\Saved\Screenshots" -Recurse -Filter '*.png')
        $expected=if($PhotoReview){6}else{4}
        if([regex]::Matches($data,'FIELD_PRINT ok=1 ').Count -ne 1 -or $pictures.Count -ne $expected){throw 'Check shutter and shots'}
        if($PhotoReview){
            python -B "$PSScriptRoot/ReviewPrint.py" $pictures[0].DirectoryName
            if($LASTEXITCODE){throw 'Check packaged review images'}
        }
        Write-Output "$mode verified one print. Inspect equip, finder and post-stow images in $base."
    }else{
        $points=[regex]::Matches($data,'FindFloor: BP_ThirdPersonCharacter.*?X=([-\d.]+) Y=[-\d.]+ Z=([-\d.]+)')
        if($points.Count -lt 30){throw 'Missing floor samples'}
        $travel=[double]$points[-1].Groups[1].Value-[double]$points[0].Groups[1].Value
        if($travel -lt 150){throw "Insufficient forward travel in $mode"}
        Write-Output "$mode C moved $travel cm"
    }
}
