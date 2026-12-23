# Normal Windows Development game. Private user directory and primary lease only.
# Whole viewport frames are for motion review. Exclude this run from timings.
param(
    [Parameter(Mandatory)][ValidateRange(93,99999)][int]$Slot,
    [Parameter(Mandatory)][ValidatePattern('^[a-f0-9]{40}$')][string]$Sha,
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9]{1,20}$')][string]$Run,
    [switch]$Shoulder,
    [switch]$Stride
)
$ErrorActionPreference='Stop'
$root=$env:UNWRITTEN_REVIEW_ROOT
if(!$root -or !$env:UNWRITTEN_REVIEW_YIELD){throw 'Requires the primary Unreal lease'}
$key='{0:000}' -f $Slot
$base="$root\Tests\$key-$Run"
$log="$root\Evidence\$key-$Run.log"
foreach($file in 'latest.json',"Slots\$Slot\receipt.json","Evidence\$key-verified.json","Evidence\$key-published.json"){
    $record=Get-Content -LiteralPath "$root\$file" -Raw | ConvertFrom-Json
    if($record.id -ne $Slot -or $record.sha -cne $Sha){throw 'Revision changed'}
}
if((Test-Path -LiteralPath $base) -or (Test-Path -LiteralPath $log)){throw 'Use a fresh run name'}
# 360 frames * 1280 * 720 * 4 bytes plus encoding and private user data.
# Reserve 6 GiB C and 4 GiB D on the outer lease as well.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$env:LOCALAPPDATA\AeroStorageWatch\ReserveGuard.ps1" -EstimatedCBytes 6442450944 -EstimatedDBytes 4294967296
if($LASTEXITCODE){throw 'Storage'}
if((Get-Process -Name UnwrittenLands*,UnrealGame* -ErrorAction SilentlyContinue) -or
   (Test-Path -LiteralPath $env:UNWRITTEN_REVIEW_YIELD) -or
   (Get-ChildItem -LiteralPath $root -Filter 'lease-*')){throw 'Player priority'}
$flags="-unattended -NoSound -nosplash -RenderOffscreen -ResX=1280 -ResY=720 -Windowed -SaveToUserDir -UserDir=$base -abslog=$log -benchmark -fps=30 -seconds=12 -DUMPMOVIE"
$cache='getall PlayerCameraManager CameraCachePrivate'
$sequence=@("20 $cache")
if(!$Shoulder){$sequence+='26 Input.+key V','28 Input.-key V'}
$sequence+=@("52 $cache",'59 Input.+key W',"99 $cache",'130 Input.+key LeftShift',
    "156 $cache",'165 Input.+key SpaceBar','168 Input.+key SpaceBar 0',
    "198 $cache",'207 Input.-key SpaceBar','209 Input.-key W','211 Input.-key LeftShift',
    "235 $cache",'241 Input.+key D','272 Input.-key D',"293 $cache")
if($Shoulder){
    $sequence+='298 Input.+key LeftAlt','301 Input.+key MouseX 14',
        '318 Input.+key MouseX 0',"321 $cache",'323 Input.-key LeftAlt'
}else{
    $sequence+='298 Input.+key V','300 Input.-key V'
}
$sequence+="354 $cache"
if($Stride){
    $sequence+='30 getall FreeGazeCamera RunMotion','31 getall FreeGazeCamera LateralSway',
        '32 getall FreeGazeCamera AccelerationMotion','33 getall FreeGazeCamera PitchMotion'
}
$commands=foreach($event in $sequence){
    $frame,$command=$event.Split(' ',2)
    ('defer '*[int]$frame)+$command
}
$flags+=' -ExecCmds="'+($commands -join ',')+'"'
if($flags.Length -gt 31000 -or $base -match '\s'){throw 'Argument length or path'}
New-Item -ItemType Directory -Path $base | Out-Null
$p=Start-Process -WindowStyle Hidden -FilePath "$root\Slots\$Slot\Windows\UnwrittenLands.exe" -ArgumentList $flags -PassThru
$p.WaitForExit()
if($p.ExitCode -ne 0 -or (Test-Path -LiteralPath $env:UNWRITTEN_REVIEW_YIELD)){throw 'Review incomplete'}
$data=Get-Content -LiteralPath $log -Raw
if($data -notmatch 'LogExit: Exiting\.' -or $data -notmatch 'Log file closed,' -or
   $data -match 'Fatal error|Ensure condition|Failed to compile Material|: Error:' -or
   [regex]::Matches($data,'GENESIS_DISCOVERY gaze=active field=ready').Count -ne 1){throw 'Inspect log and active camera'}
$launch=[regex]::Matches($data,'LogInit: Command Line: ([^\r\n]+)')
if($launch.Count -ne 1 -or $launch[0].Groups[1].Value -match '(?:^|\s)-(FreeGaze|FieldCamera|StockCamera|FiveFaces|Embodiment)\b'){
    throw 'Wrong launch'
}
$perspectives=([regex]::Matches($data,'GENESIS_VIEW first=([01]) ') | ForEach-Object {$_.Groups[1].Value}) -join ''
if(($Shoulder -and $perspectives) -or (!$Shoulder -and $perspectives -ne '10')){throw 'Wrong perspective sequence'}
$samples=@(20,52,99,156,198,235,293)
if($Shoulder){$samples+=321}
$samples+=354
$pattern='\[\s*(\d+)\]\d+\) PlayerCameraManager [^\r\n]*?\.CameraCachePrivate = \(Timestamp=[0-9.]+,POV=\(Location=\(X=([-0-9.]+),Y=([-0-9.]+),Z=([-0-9.]+)\),Rotation=\(Pitch=([-0-9.]+),Yaw=([-0-9.]+),Roll=([-0-9.]+)\),FOV=([0-9.]+),'
$views=[regex]::Matches($data,$pattern)
if($views.Count -ne $samples.Count -or [regex]::Matches($data,'\.CameraCachePrivate = ').Count -ne $samples.Count){throw 'Missing samples'}
for($i=0;$i -lt $views.Count;$i++){
    $row=$views[$i].Groups
    if([int]$row[1].Value -ne $samples[$i] -or [math]::Abs([double]$row[7].Value) -gt .01 -or
       [math]::Abs([double]$row[8].Value-90.) -gt .01){throw 'Unexpected frame, roll or FOV'}
}
function Read-GazeFrame([int]$Index,[int]$Column){
    [double]::Parse($views[$Index].Groups[$Column].Value,[Globalization.CultureInfo]::InvariantCulture)
}
if((Read-GazeFrame 2 2)-(Read-GazeFrame 1 2) -lt 300. -or
   (Read-GazeFrame 4 2)-(Read-GazeFrame 3 2) -lt 900. -or
   (Read-GazeFrame 6 3)-(Read-GazeFrame 5 3) -lt 240.){throw 'Missing walk, sprint or strafe'}
if($Shoulder -and ([math]::Abs((Read-GazeFrame 7 6)) -lt 12. -or
   [math]::Abs((Read-GazeFrame 8 6)) -gt 1.)){throw 'Missing orbit or return'}
if($data -notmatch 'GENESIS_ISLAND digest=84a44bd3 '){throw 'Different Windward scene'}
if($Stride){
    $expected=@{RunMotion=.75;LateralSway=.75;AccelerationMotion=.75;PitchMotion=1.}
    foreach($setting in $expected.Keys){
        $values=[regex]::Matches($data,"\.$setting = ([0-9.]+)")
        if($values.Count -ne 1 -or [math]::Abs([double]$values[0].Groups[1].Value-$expected[$setting]) -gt .001){
            throw "Check $setting in $Run"
        }
    }
}
$frames=@(Get-ChildItem -LiteralPath "$base\Saved\Screenshots" -File -Recurse -Filter MovieFrame*.png | Sort-Object Name)
if($frames.Count -lt 355 -or $frames.Count -gt 364){throw "Incomplete film $($frames.Count)"}
$index=-1
foreach($picture in $frames){
    if($picture.Name -notmatch '^MovieFrame(\d+)\.png$' -or $picture.Length -lt 100){throw 'Bad image'}
    $number=[int]$Matches[1]
    if($index -ge 0 -and $number -ne $index+1){throw 'Missing frame'}
    $index=$number
}
Write-Output "PASS captured $($frames.Count) frames in $Run revision $Sha. Inspect movement and framing separately."
