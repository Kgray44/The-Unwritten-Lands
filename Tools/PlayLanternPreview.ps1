# Private Lantern Hollow comparison launcher. Never overwrites normal player saves.
$ErrorActionPreference='Stop'
$guard="$env:LOCALAPPDATA\AeroStorageWatch\ReserveGuard.ps1"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File $guard -EstimatedCBytes 2147483648 -EstimatedDBytes 1073741824
if($LASTEXITCODE){throw 'Storage reserve'}
$lock=$null
for($i=0; !$lock -and $i -lt 60; $i++){
    try{$lock=[IO.File]::Open("$PSScriptRoot\registry.lock",'OpenOrCreate','ReadWrite','None')}
    catch [IO.IOException]{Start-Sleep -Milliseconds 250}
}
if(!$lock){throw 'Build registry is busy'}
try{
    $job=Get-Content -LiteralPath "$PSScriptRoot\lantern-preview.json" -Raw|ConvertFrom-Json
    $id=[int]$job.id
    if($id -lt 1 -or $job.lantern_test_preview -ne $true){throw 'No qualified private forest preview'}
    $slot="$PSScriptRoot\Slots\$id"
    $receipt=Get-Content -LiteralPath "$slot\receipt.json" -Raw|ConvertFrom-Json
    $verified=Get-Content -LiteralPath ("$PSScriptRoot\Evidence\{0:000}-preview.json" -f $id) -Raw|ConvertFrom-Json
    $gate=Get-Content -LiteralPath ("$PSScriptRoot\Evidence\{0:000}-lantern-gate.json" -f $id) -Raw|ConvertFrom-Json
    if($receipt.id -ne $id -or $verified.id -ne $id -or $gate.id -ne $id -or $receipt.sha -ne $job.sha -or $verified.sha -ne $job.sha -or $gate.sha -ne $job.sha -or $gate.status -ne 'PASS' -or $verified.lantern_test_preview -ne $true -or $gate.receipt_sha256 -ne $job.lantern_private.receipt_sha256){throw 'Private forest proof mismatch'}
    if(Get-Process -Name UnwrittenLands -ErrorAction SilentlyContinue){throw 'Close the other game first'}
    $lease="$PSScriptRoot\lease-$id-$PID"
    $handle=[IO.FileStream]::new($lease,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read,4096,[IO.FileOptions]::DeleteOnClose)
    try{
        Write-Host "PRIVATE FOREST PREVIEW Build $id — separate saves. Glider not qualified."
        $game=Start-Process -FilePath "$slot\Windows\UnwrittenLands.exe" -ArgumentList "-UserDir=$PSScriptRoot\LanternPreviewPlayer -SaveToUserDir" -PassThru
        $bytes=[Text.Encoding]::ASCII.GetBytes([string]$game.Id);$handle.Write($bytes,0,$bytes.Length);$handle.Flush()
    }catch{$handle.Dispose();throw}
}finally{$lock.Dispose()}
try{$game.WaitForExit()}finally{try{[IO.File]::WriteAllText("$PSScriptRoot\last-player-exit",[string]$game.Id)}finally{$handle.Dispose()}}
