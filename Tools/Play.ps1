# Run from the managed root. This is the player-facing game launch.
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
    $game=Start-Process -FilePath "$slot\Windows\UnwrittenLands.exe" -ArgumentList "-UserDir=$PSScriptRoot\Player -SaveToUserDir" -PassThru
    $lease="$PSScriptRoot\lease-$id-$($game.Id)"
    $game.Id | Set-Content -LiteralPath $lease
} finally { $lock.Dispose() }
$game.WaitForExit()
Remove-Item -LiteralPath $lease
