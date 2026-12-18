# Run through the primary UnrealLease against a published slot. No player profiles.
param(
    [Parameter(Mandatory)][int]$Slot,
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9]{1,24}$')][string]$Run,
    [switch]$Eye
)
$ErrorActionPreference='Stop'
$root=$env:UNWRITTEN_REVIEW_ROOT
if(!$root -or !$env:UNWRITTEN_REVIEW_YIELD -or $Slot -lt 85){throw 'Requires a leased camera review'}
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
if($Eye -and $Slot -lt 88){throw 'Needs the 088 first-person controls'}
$folder=New-Item -ItemType Directory -Path "$base\Saved\Preferences"
$keys=Join-Path $folder.FullName 'Keys-0.ini'
Set-Content -LiteralPath $keys -Value @('W=C','V=Q') -Encoding Ascii
$before=(Get-FileHash -LiteralPath $keys).Hash
$modes=if($Eye){'DefaultEye','SavedEye'}else{'Walk','Restart','Stock'}
foreach($mode in $modes){
    Confirm-ReviewWindow
    $log="$root\Evidence\$key-$Run-$mode.log"
    if(Test-Path -LiteralPath $log){throw 'Evidence exists'}
    $flags="-unattended -NoSound -nosplash -RenderOffscreen -ResX=1280 -ResY=720 -Windowed -SaveToUserDir -benchmark -fps=30 -UserDir=$base -abslog=$log"
    if($mode -eq 'Stock'){$flags+=' -StockCamera'}
    if($Eye){
        # A real legacy binding makes Q the perspective switch. Start with
        # no preference file. The second process consumes the exact v7
        # record exercised by the isolated Wayfinder Apply review.
        $profile="$base\Saved\Wayfinder\Player0\Interface.v7.txt"
        if(Test-Path -LiteralPath $profile){throw 'Unexpected prior camera settings'}
        $expected=90
        if($mode -eq 'SavedEye'){
            $expected=65
            [IO.Directory]::CreateDirectory((Split-Path -Parent $profile)) | Out-Null
            $record='Wayfinder/7 0 130 0 0 0 -1 0 -1 -7 100 100 100 100 100 100 0 0 0 100 44 500 1 75 0 0 65 75 75 38 0 2 1'
            [IO.File]::WriteAllText($profile,$record,[Text.UTF8Encoding]::new($false))
        }
        $cache='getall PlayerCameraManager CameraCachePrivate'
        $sequence=@("18 $cache",'22 Input.+key Q','24 Input.-key Q',
            '48 getall FreeGazeCamera EyeFov','49 getall FreeGazeCamera HeadMotion',
            '50 getall FreeGazeCamera Breathing','51 getall FreeGazeCamera Landing',
            "54 $cache",'55 Shot',"76 $cache",'80 Input.+key Q','82 Input.-key Q',"111 $cache")
        $commands=foreach($event in $sequence){
            $frame,$command=$event.Split(' ',2)
            ('defer '*[int]$frame)+$command
        }
        $flags+=' -seconds=4 -ExecCmds="'+($commands -join ',')+'"'
    }elseif($mode -eq 'Restart'){
        # One deferred command per frame. Each press goes through controller InputKey.
        $sequence=@('17 Input.+key W','20 Input.-key W','38 Shot',
            '45 Input.+key RightMouseButton','48 Input.-key RightMouseButton','70 Shot',
            '76 Input.+key LeftMouseButton','79 Input.-key LeftMouseButton',
            '105 Input.+key RightMouseButton','108 Input.-key RightMouseButton',
            '132 Input.+key W','135 Input.-key W','156 Input.+key Q','159 Input.-key Q','188 Shot')
        $commands=foreach($event in $sequence){
            $frame,$command=$event.Split(' ',2)
            ('defer '*[int]$frame)+$command
        }
        $flags+=' -seconds=7 -FieldLatency -ExecCmds="'+($commands -join ',')+'"'
    }else{
        $flags+=' -seconds=3 -LogCmds="LogCharacterMovement VeryVerbose" -ExecCmds="Input.+key C"'
    }
    $p=Start-Process -WindowStyle Hidden -FilePath "$root\Slots\$Slot\Windows\UnwrittenLands.exe" -ArgumentList $flags -PassThru
    $p.WaitForExit()
    if($p.ExitCode -ne 0){throw "Game exit $($p.ExitCode)"}
    $data=Get-Content -LiteralPath $log -Raw
    if($data -notmatch 'LogExit: Exiting\.' -or $data -match 'Fatal error|Ensure condition|Failed to compile Material'){throw "Inspect $mode log"}
    if(($data -match 'GENESIS_DISCOVERY gaze=active field=ready') -ne ($mode -ne 'Stock')){throw "Wrong camera mode $mode"}
    if((Get-FileHash -LiteralPath $keys).Hash -ne $before -or (Get-ChildItem -LiteralPath $folder.FullName -Filter 'Keys-0-*.ini')){
        throw 'Inherited profile changed'
    }
    if($Eye){
        $launch=[regex]::Matches($data,'LogInit: Command Line: ([^\r\n]+)')
        if($launch.Count -ne 1 -or
           $launch[0].Groups[1].Value -match '(?:^|\s)-(FreeGaze|FieldCamera|StockCamera|FiveFaces|Embodiment)\b' -or
           $data -notmatch 'Log file closed,' -or $data -match 'GENESIS_DISCOVERY .*disabled|: Error:'){
            throw "Unexpected launch in $mode"
        }
        $events=[regex]::Matches($data,'GENESIS_VIEW first=([01]) ')
        if($events.Count -ne 2 -or $events[0].Groups[1].Value -ne '1' -or $events[1].Groups[1].Value -ne '0'){
            throw "Missing perspective switch or return in $mode"
        }
        $views=[regex]::Matches($data,'\.CameraCachePrivate = .*?\bFOV=([0-9.]+)')
        $angles=@(90,$expected,$expected,90)
        if($views.Count -ne $angles.Count){throw "Check effective views in $mode"}
        if($views[0].Index -ge $events[0].Index -or $events[0].Index -ge $views[1].Index -or
           $views[2].Index -ge $events[1].Index -or $events[1].Index -ge $views[3].Index){
            throw "Out of order camera samples in $mode"
        }
        for($i=0;$i -lt $angles.Count;$i++){
            if([math]::Abs([double]$views[$i].Groups[1].Value-$angles[$i]) -gt 0.01){
                throw "Wrong FOV in $mode at sample $i"
            }
        }
        if($mode -eq 'SavedEye'){
            if([IO.File]::ReadAllText($profile) -cne $record){throw 'Changed saved preferences'}
            $settings=@{EyeFov=65;HeadMotion=.75;Breathing=.75;Landing=.75}
        }else{
            $settings=@{EyeFov=0;HeadMotion=.75;Breathing=.5;Landing=.75}
        }
        foreach($setting in $settings.Keys){
            $values=[regex]::Matches($data,"\.${setting} = ([0-9.]+)")
            if($values.Count -ne 1 -or [math]::Abs([double]$values[0].Groups[1].Value-$settings[$setting]) -gt .001){
                throw "Check $setting in $mode"
            }
        }
        Write-Output "$mode PASS FOV 90, $expected, $expected, 90 with Q in both directions"
    }elseif($mode -eq 'Restart'){
        $pictures=@(Get-ChildItem -LiteralPath "$base\Saved\Screenshots" -Recurse -Filter '*.png')
        if([regex]::Matches($data,'FIELD_PRINT ok=1 ').Count -ne 1 -or $pictures.Count -ne 4){throw 'Check shutter and shots'}
        Write-Output "$mode verified one print. Inspect equip, finder and post-stow images in $base."
    }else{
        $points=[regex]::Matches($data,'FindFloor: BP_ThirdPersonCharacter.*?X=([-\d.]+) Y=[-\d.]+ Z=([-\d.]+)')
        if($points.Count -lt 30){throw 'Missing floor samples'}
        $travel=[double]$points[-1].Groups[1].Value-[double]$points[0].Groups[1].Value
        if($travel -lt 150){throw "Insufficient forward travel in $mode"}
        Write-Output "$mode C moved $travel cm"
    }
}
