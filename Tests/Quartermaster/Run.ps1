param([Parameter(Mandatory=$true)][string] $OutputDirectory)
$ErrorActionPreference='Stop'
if (-not [IO.Path]::IsPathFullyQualified($OutputDirectory)) {
    throw 'Pass an absolute output directory outside source.'
}
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
Push-Location (Join-Path $PSScriptRoot '..\..')
try {
    foreach ($Case in @('Tests\Quartermaster\FirstDelivery.cpp','Tests\Quartermaster\TravelFit.cpp',
        'Tests\Quartermaster\StockLength.cpp','Tests\Quartermaster\TransportMath.cpp',
        'Tests\Quartermaster\MaterialClaims.cpp','Tests\Quartermaster\MaterialCut.cpp','Tests\Quartermaster\CargoJourney.cpp','Tests\Quartermaster\SupplyOrder.cpp','Tests\Quartermaster\QuartermasterRecords.cpp','Tests\Quartermaster\MaterialMoisture.cpp','Tests\Quartermaster\CargoBalance.cpp','Tests\Quartermaster\ShipmentTransaction.cpp','Tests\Quartermaster\LedgerQuery.cpp','Tests\Quartermaster\DeliveryOffer.cpp','Tests\Quartermaster\TimberPattern.cpp','Tests\Quartermaster\WorldRecords.cpp','Tests\Quartermaster\BatchCut.cpp','Tests\Quartermaster\SupplyQueue.cpp','Tests\Quartermaster\ExpeditionPreset.cpp','Tests\Quartermaster\MountSwap.cpp','Tests\Quartermaster\TransportWork.cpp','Tests\Quartermaster\PackRecovery.cpp','Tests\Quartermaster\PresetBudget.cpp','Tests\Quartermaster\PackGraph.cpp','Tests\Quartermaster\ExpeditionPack.cpp','Tests\Equipment\ReelKit.cpp','Tests\Equipment\GrappleTransfer.cpp')) {
        $Name=[IO.Path]::GetFileNameWithoutExtension($Case)
        & cl /nologo /std:c++20 /EHsc /W4 /WX /O2 /I Source\UnwrittenLands\Equipment "/Fo$OutputDirectory\$Name.obj" "/Fe$OutputDirectory\$Name.exe" $Case
        if ($LASTEXITCODE -ne 0) { throw "$Name compile failed ($LASTEXITCODE)" }
        & (Join-Path $OutputDirectory "$Name.exe")
        if ($LASTEXITCODE -ne 0) { throw "$Name test failed ($LASTEXITCODE)" }
    }
} finally { Pop-Location }
