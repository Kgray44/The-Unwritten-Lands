# Run through the primary UnrealLease against a published slot. No player profiles.
param(
    [Parameter(Mandatory)][int]$Slot,
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9]{1,24}$')][string]$Run,
    [switch]$MotionPair
)
$ErrorActionPreference='Stop'
$root=$env:UNWRITTEN_REVIEW_ROOT
if(!$root -or !$env:UNWRITTEN_REVIEW_YIELD -or $Slot -lt 88){throw 'Requires a leased camera review'}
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
$modes=@('DefaultEye','SavedEye')
if($MotionPair){
    if($Slot -lt 91){throw 'The revised eye motion requires build 091 or later'}
    $modes=@('StillEye','FullEye')
}
$viewsByMode=@{}
$folder=New-Item -ItemType Directory -Path "$base\Saved\Preferences"
$keys=Join-Path $folder.FullName 'Keys-0.ini'
Set-Content -LiteralPath $keys -Value @('W=C','V=Q') -Encoding Ascii
$before=(Get-FileHash -LiteralPath $keys).Hash
foreach($mode in $modes){
    Confirm-ReviewWindow
    $log="$root\Evidence\$key-$Run-$mode.log"
    if(Test-Path -LiteralPath $log){throw 'Evidence exists'}
    $userDir=$base
    if($mode -eq 'FullEye'){
        # The shared lease recognizes private launch directories directly under Tests.
        $userDir="$base-$mode"
        if(Test-Path -LiteralPath $userDir){throw 'Use a new full-strength review directory'}
        $folder=New-Item -ItemType Directory -Path "$userDir\Saved\Preferences"
        $keys=Join-Path $folder.FullName 'Keys-0.ini'
        Copy-Item -LiteralPath "$base\Saved\Preferences\Keys-0.ini" -Destination $keys
    }
    $flags="-unattended -NoSound -nosplash -RenderOffscreen -ResX=1280 -ResY=720 -Windowed -SaveToUserDir -benchmark -fps=30 -UserDir=$userDir -abslog=$log"
    # A real legacy binding makes Q the perspective switch. Start with
    # no preference file. The second process consumes the exact v7
    # record exercised by the isolated Wayfinder Apply review.
    $profile="$userDir\Saved\Wayfinder\Player0\Interface.v7.txt"
    if(Test-Path -LiteralPath $profile){throw 'Unexpected prior camera settings'}
    $expected=90
    if($mode -eq 'SavedEye'){
        $expected=65
        [IO.Directory]::CreateDirectory((Split-Path -Parent $profile)) | Out-Null
        $record='Wayfinder/7 0 130 0 0 0 -1 0 -1 -7 100 100 100 100 100 100 0 0 0 100 44 500 1 75 0 0 65 75 75 38 0 2 1'
        [IO.File]::WriteAllText($profile,$record,[Text.UTF8Encoding]::new($false))
    }
    if($MotionPair){
        $strength=if($mode -eq 'FullEye'){100}else{0}
        [IO.Directory]::CreateDirectory((Split-Path -Parent $profile)) | Out-Null
        $record="Wayfinder/7 0 100 0 0 0 -1 0 -1 -7 100 100 100 100 100 100 0 0 0 100 22 400 1 $strength 0 0 0 $strength $strength 38 1 1 1"
        [IO.File]::WriteAllText($profile,$record,[Text.UTF8Encoding]::new($false))
    }
    $cache='getall PlayerCameraManager CameraCachePrivate'
    $sequence=@("18 $cache",'22 Input.+key Q','24 Input.-key Q',
        '48 getall FreeGazeCamera EyeFov','49 getall FreeGazeCamera HeadMotion',
        '50 getall FreeGazeCamera Breathing','51 getall FreeGazeCamera Landing',
        "54 $cache",'55 Shot',"76 $cache",'80 Input.+key Q','82 Input.-key Q',"111 $cache")
    $seconds=4
    if($MotionPair){
        # Follow the ordinary 90 degree lens in both views. A stationary
        # jump isolates landing and breathing from gait and uneven terrain.
        $seconds=7
        $sequence=@("18 $cache",'22 Input.+key Q','24 Input.-key Q',
            '33 getall FreeGazeCamera EyeFov','34 getall FreeGazeCamera HeadMotion',
            '35 getall FreeGazeCamera Breathing','36 getall FreeGazeCamera Landing',
            "48 $cache","85 $cache",'87 Input.+key SpaceBar','89 Input.-key SpaceBar',
            "105 $cache","120 $cache","122 $cache","124 $cache","126 $cache","128 $cache",
            "130 $cache","132 $cache","153 $cache",'158 Input.+key Q','160 Input.-key Q',"187 $cache")
    }
    $commands=foreach($event in $sequence){
        $frame,$command=$event.Split(' ',2)
        ('defer '*[int]$frame)+$command
    }
    $flags+=" -seconds=$seconds"+' -ExecCmds="'+($commands -join ',')+'"'
    if($flags.Length -gt 15800){throw 'Review arguments too long'}
    $p=Start-Process -WindowStyle Hidden -FilePath "$root\Slots\$Slot\Windows\UnwrittenLands.exe" -ArgumentList $flags -PassThru
    $p.WaitForExit()
    if($p.ExitCode -ne 0){throw "Game exit $($p.ExitCode)"}
    $data=Get-Content -LiteralPath $log -Raw
    if($data -notmatch 'LogExit: Exiting\.' -or $data -match 'Fatal error|Ensure condition|Failed to compile Material'){throw "Inspect $mode log"}
    if([regex]::Matches($data,'GENESIS_DISCOVERY gaze=active field=ready').Count -ne 1){throw "Wrong camera mode $mode"}
    if((Get-FileHash -LiteralPath $keys).Hash -ne $before -or (Get-ChildItem -LiteralPath $folder.FullName -Filter 'Keys-0-*.ini')){
        throw 'Inherited profile changed'
    }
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
    if($MotionPair){$angles=@(90)*13}
    if($views.Count -ne $angles.Count){throw "Check effective views in $mode"}
    if($views[0].Index -ge $events[0].Index -or $events[0].Index -ge $views[1].Index -or
       $views[-2].Index -ge $events[1].Index -or $events[1].Index -ge $views[-1].Index){
        throw "Out of order camera samples in $mode"
    }
    for($i=0;$i -lt $angles.Count;$i++){
        if([math]::Abs([double]$views[$i].Groups[1].Value-$angles[$i]) -gt 0.01){
            throw "Wrong FOV in $mode at sample $i"
        }
    }
    if($MotionPair){
        if([IO.File]::ReadAllText($profile) -cne $record){throw 'Changed saved motion settings'}
        $ratio=$strength/100.
        $settings=@{EyeFov=0;HeadMotion=$ratio;Breathing=$ratio;Landing=$ratio}
        $samples=[regex]::Matches($data,'\.CameraCachePrivate = \(Timestamp=([\d.]+),POV=\(Location=\(X=([-\d.]+),Y=([-\d.]+),Z=([-\d.]+)\),Rotation=\(Pitch=([-\d.]+),Yaw=([-\d.]+),Roll=([-\d.]+)\)')
        if($samples.Count -ne $angles.Count){throw 'Missing motion samples'}
        $frames=@(18,48,85,105,120,122,124,126,128,130,132,153,187)
        $viewsByMode[$mode]=@(for($i=0;$i -lt $frames.Count;$i++){
            $g=$samples[$i].Groups
            if([math]::Abs([double]$g[1].Value-($frames[$i]+1)/30.) -gt .001 -or
               [math]::Abs([double]$g[6].Value) -gt .001 -or [math]::Abs([double]$g[7].Value) -gt .001){
                throw 'Check the sample time or view orientation'
            }
            [pscustomobject]@{X=[double]$g[2].Value;Y=[double]$g[3].Value;Z=[double]$g[4].Value;Pitch=[double]$g[5].Value}
        })
    }elseif($mode -eq 'SavedEye'){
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
    Write-Output "$mode PASS $($angles.Count) views, eye FOV $expected with Q in both directions"
}
if($MotionPair){
    $off=$viewsByMode.StillEye
    $on=$viewsByMode.FullEye
    for($i=0;$i -lt $off.Count;$i++){
        $forward=$on[$i].X-$off[$i].X
        if([math]::Abs($off[$i].Y-$on[$i].Y) -gt .01 -or [math]::Abs($off[$i].Pitch) -gt .001){
            throw 'Unmatched lateral position or pitch while disabled'
        }
        if($i -eq 0 -or $i -eq ($off.Count-1)){
            if([math]::Abs($forward) -gt .01){throw 'Changed third-person framing'}
        }elseif($i -in 1,2,3,11){
            # Before impact and once settled, the stationary view has just
            # the breathing arc. Check its forward and pitch components.
            $rise=$on[$i].Z-$off[$i].Z
            if([math]::Abs($forward-.78*$rise) -gt .01 -or [math]::Abs($on[$i].Pitch-.295*$rise) -gt .01){
                throw 'Unexpected breathing arc'
            }
        }elseif([math]::Abs($forward) -gt 1.02){
            throw 'Standing landing exceeded the forward breath envelope'
        }
    }
    $breath=[math]::Abs($on[1].Z-$on[2].Z)
    $lowest=($on[4..10] | Measure-Object -Property Pitch -Minimum).Minimum
    $jump=$off[3].Z-$off[2].Z
    if($jump -lt 70 -or [math]::Abs($off[1].Z-$off[2].Z) -gt .01 -or $breath -lt .5 -or
       [math]::Abs($off[11].Z-$off[2].Z) -gt .01 -or $lowest -gt -1 -or $lowest -lt -2.401 -or [math]::Abs($on[11].Pitch) -gt .4 -or
       [math]::Abs($off[-1].Z-$on[-1].Z) -gt .01){throw 'Check breathing, jump, impact or return'}
    Write-Output "Motion pair PASS idle difference $breath cm, jump $jump cm, lowest sampled pitch $lowest degrees"
}
