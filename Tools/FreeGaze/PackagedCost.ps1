# Published Development only. Run once via the primary UnrealLease with a fresh review name.
param(
    [Parameter(Mandatory)][int]$Slot,
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9]{1,20}$')][string]$Run,
    [switch]$Reverse
)
$ErrorActionPreference='Stop'
$root=$env:UNWRITTEN_REVIEW_ROOT
$yieldFile=$env:UNWRITTEN_REVIEW_YIELD
if(!$root -or !$yieldFile -or $Slot -lt 91){throw 'Requires an admitted camera review'}
$key='{0:000}' -f $Slot
$receipt=Get-Content -LiteralPath "$root\Slots\$Slot\receipt.json" -Raw | ConvertFrom-Json
foreach($file in 'latest.json',"Evidence\$key-verified.json","Evidence\$key-published.json"){
    $check=Get-Content -LiteralPath "$root\$file" -Raw | ConvertFrom-Json
    if(!$receipt.sha -or $receipt.id -ne $Slot -or $check.sha -ne $receipt.sha -or $check.id -ne $Slot){
        throw 'Revision changed'
    }
}
# Cap both arms equally. No fixed timestep, benchmark, photos, screenshots or forced LOD.
$sequence=@('0 t.MaxFPS 60','50 CsvProfile START','55 Input.+key W','60 Input.+key LeftShift',
    '112 Input.-key LeftShift','113 Input.-key W','119 Input.+key V','122 Input.-key V',
    '154 Input.+key W','213 Input.-key W','218 Input.+key V','221 Input.-key V',
    '255 CsvProfile STOP','261 getall PlayerCameraManager CameraCachePrivate','310 quit')
$commands=foreach($event in $sequence){
    $frame,$command=$event.Split(' ',2)
    ('defer '*[int]$frame)+$command
}
$arms=@('Stock','Normal')
if($Reverse){[array]::Reverse($arms)}
foreach($arm in $arms){
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$env:LOCALAPPDATA\AeroStorageWatch\ReserveGuard.ps1" -EstimatedCBytes 4294967296 -EstimatedDBytes 1610612736
    if($LASTEXITCODE){throw 'Storage'}
    if((Get-Process -Name UnwrittenLands*,UnrealGame* -ErrorAction SilentlyContinue) -or
       (Test-Path -LiteralPath $yieldFile) -or (Get-ChildItem -LiteralPath $root -Filter 'lease-*')){exit 75}
    $base="$root\Tests\$key-$Run-$arm"
    $log="$root\Evidence\$key-$Run-$arm.log"
    if((Test-Path -LiteralPath $base) -or (Test-Path -LiteralPath $log)){throw 'Preserve review evidence'}
    $flags="-unattended -NoSound -nosplash -RenderOffscreen -ResX=1280 -ResY=720 -Windowed -SaveToUserDir -UserDir=$base -abslog=$log -seconds=15 -csvGpuStats -csvCategories=GPUMem"
    if($arm -eq 'Stock'){$flags+=' -StockCamera'}
    $flags+=' -ExecCmds="'+($commands -join ',')+'"'
    if($flags.Length -gt 15800){throw 'Review arguments too long'}
    $p=Start-Process -WindowStyle Hidden -FilePath "$root\Slots\$Slot\Windows\UnwrittenLands.exe" -ArgumentList $flags -PassThru
    $p.WaitForExit()
    if($p.ExitCode -ne 0){throw "Game exit $($p.ExitCode)"}
    $data=Get-Content -LiteralPath $log -Raw
    if($data -notmatch 'Log file closed,' -or $data -match 'Fatal error|Ensure condition|: Error:' -or
       ($data -match 'GENESIS_DISCOVERY gaze=active field=ready') -ne ($arm -eq 'Normal')){
        throw "Inspect $arm log"
    }
    if(($data -notmatch 'CsvProfile STOP') -or ($data -notmatch 'GENESIS_VIEW first=1') -or
       ($data -notmatch 'GENESIS_VIEW first=0')){throw "Check $arm route"}
}
