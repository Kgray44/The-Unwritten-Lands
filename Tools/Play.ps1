# Run from the managed root. This is the player-facing game launch.
param([switch]$Showcase,[switch]$FieldCamera,[switch]$StockCamera,[switch]$Tether,[switch]$Highwood,[switch]$SafeLighting)
$ErrorActionPreference='Stop'
$guard="$env:LOCALAPPDATA\AeroStorageWatch\ReserveGuard.ps1"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File $guard -EstimatedCBytes 2147483648 -EstimatedDBytes 1073741824
if($LASTEXITCODE){throw 'Storage reserve'}
$lock=$null
for($i=0; !$lock -and $i -lt 60; $i++){
    try{$lock=[IO.File]::Open("$PSScriptRoot\registry.lock",'OpenOrCreate','ReadWrite','None')}
    catch [IO.IOException]{ Start-Sleep -Milliseconds 250 }
}
if(!$lock){throw 'Build registry is busy'}
try {
    $latest=Get-Content -LiteralPath "$PSScriptRoot\latest.json" -Raw | ConvertFrom-Json
    $id=[int]$latest.id
    $slot="$PSScriptRoot\Slots\$id"
    $receipt=Get-Content -LiteralPath "$slot\receipt.json" -Raw | ConvertFrom-Json
    $verified=Get-Content -LiteralPath ("$PSScriptRoot\Evidence\{0:000}-verified.json" -f $id) -Raw | ConvertFrom-Json
    if($id -lt 1 -or $receipt.id -ne $id -or $receipt.sha -ne $latest.sha -or $verified.sha -ne $latest.sha){
        throw 'Unverified build'
    }
    $options="-UserDir=$PSScriptRoot\Player -SaveToUserDir"
    if($Highwood) {
        if($StockCamera -or $Showcase -or $Tether){throw 'Choose Highwood on its own'}
        if($verified.highwood -ne $true -or $receipt.highwood -ne $true){throw 'Highwood has not been published yet'}
        $options="-UserDir=$PSScriptRoot\Highwood1 -SaveToUserDir -HighwoodOne"
    }
    # The game owns the default, including direct starts outside this script.
    if($Tether) {
        if($StockCamera -or $Showcase){throw 'Tether needs the ordinary field camera'}
        if($verified.tether_trial -ne $true -or $receipt.tether_trial -ne $true){throw 'This build has no Tether preview'}
        $FieldCamera=$true
    }
    if($StockCamera) {
        if($FieldCamera -or $Showcase){throw 'Choose one camera mode'}
        $options+=' -StockCamera'
    }
    if($FieldCamera) {
        if($id -lt 80){throw 'This build predates the field camera preview'}
        $options+=' -FreeGaze -FieldCamera'
    }
    if($Tether){$options+=' -TetherTrial'}
    if($Showcase) {
        if($FieldCamera){throw 'Choose either the camera walk or the reference showcase'}
        if($id -lt 16){throw 'The reference route requires Golden Coast or newer'}
        $options="-UserDir=$PSScriptRoot\Showcase -SaveToUserDir -FiveFaces"
    }
    if($SafeLighting){$options+=' -SafeLighting -nohdr -noraytracing'}
    # Announce intent before spawning. The suffix identifies this launcher,
    # the contents still record the game PID. Closing either console is safe.
    $lease="$PSScriptRoot\lease-$id-$PID"
    $handle=[IO.FileStream]::new($lease,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,
        [IO.FileShare]::Read,4096,[IO.FileOptions]::DeleteOnClose)
    try {
        $game=Start-Process -FilePath "$slot\Windows\UnwrittenLands.exe" -ArgumentList $options -PassThru
        $bytes=[Text.Encoding]::ASCII.GetBytes([string]$game.Id)
        $handle.Write($bytes,0,$bytes.Length)
        $handle.Flush()
    } catch {
        $handle.Dispose()
        throw
    }
} finally { $lock.Dispose() }
try { $game.WaitForExit() } finally {
    try { [IO.File]::WriteAllText("$PSScriptRoot\last-player-exit", [string]$game.Id) }
    finally { $handle.Dispose() }
}
