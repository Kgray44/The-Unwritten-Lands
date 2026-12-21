param([Parameter(Mandatory)][string]$Job, [switch]$ShotOnly, [switch]$DriveOnly, [switch]$WorkshopOnly, [switch]$MachineOnly,
      [ValidateNotNullOrEmpty()][string]$CanopyArchive)
$ErrorActionPreference = 'Stop'
if ($Job -notmatch '^Line[0-9]+[A-Z]$') { throw 'Use new isolated receipt' }
if (([int]$DriveOnly.IsPresent + [int]$ShotOnly.IsPresent + [int]$WorkshopOnly.IsPresent + [int]$MachineOnly.IsPresent + [int]$PSBoundParameters.ContainsKey('CanopyArchive')) -gt 1) {throw 'Choose one fixture group'}
$script:lastReserve = [datetime]::MinValue
function Confirm-PortableWindow {
    if (([datetime]::UtcNow - $script:lastReserve).TotalSeconds -ge 180) {
        powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$env:LOCALAPPDATA\AeroStorageWatch\ReserveGuard.ps1" -EstimatedCBytes 805306368 -EstimatedDBytes 0
        if ($LASTEXITCODE) { throw 'Storage preflight failed' }
        $script:lastReserve = [datetime]::UtcNow
    }
    $os=Get-CimInstance Win32_OperatingSystem
    if ((Test-Path 'D:/UnwrittenLands/active.json') -or (Test-Path 'D:/UnwrittenLands/pending.json') -or
        (Get-Process UnwrittenLands*,UnrealEditor*,cl,dotnet -ErrorAction SilentlyContinue) -or
        (Get-ChildItem 'D:/UnwrittenLands/lease-*') -or $os.FreePhysicalMemory -lt 7340032 -or
        $os.FreeVirtualMemory -lt 7340032) { throw 'Busy or inadequate memory for solo portable proof' }
}
Confirm-PortableWindow
$vc=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vc) {throw 'MSVC installation unavailable'}
$setup=Join-Path $vc 'Common7/Tools/VsDevCmd.bat'
$dest=New-Item -Type Directory -Path (Join-Path 'Local' $Job)
$child=[System.Diagnostics.Process]::GetCurrentProcess()
$child.PriorityClass='Idle'
$child.ProcessorAffinity=4
$env:TEMP=$dest.FullName
$env:TMP=$dest.FullName
cmd.exe /d /c "call `"$setup`" -no_logo -arch=x64 -host_arch=x64 >nul && set" | ForEach-Object {
    if ($_ -match '^([^=]+)=(.*)$' -and $Matches[1] -notlike 'GIT_*') { [Environment]::SetEnvironmentVariable($Matches[1],$Matches[2],"Process") }
}
if ($LASTEXITCODE) {throw 'MSVC setup'}
$failed=@()
git rev-parse HEAD | Set-Content (Join-Path $dest 'revision.txt')
if ($LASTEXITCODE) {throw 'No source revision'}
if ($CanopyArchive) {
    # Each world gets a fresh process. Keep stdout ASCII on Windows PowerShell
    # so the reader sees the original 17-digit pose words, without a UTF-16 BOM.
    $reader='Tests/Verdant/Biosphere/LivingRoute.mjs'
    $exe=Join-Path $dest 'Interlock.exe'
    foreach ($file in 'WildwoodMixed.csv','WildwoodMixedLate.csv','WildwoodMixedCm.bin','RidgeMixedCm.bin') {
        if (!(Test-Path -LiteralPath (Join-Path $CanopyArchive $file) -PathType Leaf)) { throw "Missing $file" }
    }
    Confirm-PortableWindow
    $replay=Join-Path $dest 'Replay'
    & python -B Tests/Verdant/Biosphere/WalkReplay.py $replay --passage
    if ($LASTEXITCODE) { throw 'Placement replay extraction failed' }
    & cl.exe /nologo /std:c++20 /permissive- /EHsc /fp:precise /Od /UNDEBUG "/I$replay" /DV3_INTERLOCK_ROWS /ISource/UnwrittenLands /ISource/UnwrittenLands/Landscape "/Fo$dest\Interlock.obj" "/Fe$exe" Tests/Verdant/Biosphere/Interlock.cpp > (Join-Path $dest 'compile.txt')
    if ($LASTEXITCODE) { throw 'Canopy compile failed' }
    Confirm-PortableWindow
    & $exe
    if ($LASTEXITCODE) { throw 'Crown pair checks failed' }
    $logs=@()
    foreach ($world in 'wildwood','ridge') {
        Confirm-PortableWindow
        $log=Join-Path $dest "$world.log"
        & $exe $world | Set-Content -Encoding Ascii -LiteralPath $log
        if ($LASTEXITCODE) { throw "Competition failed on $world" }
        $logs+=$log
    }
    Confirm-PortableWindow
    & node --max-old-space-size=512 $reader $CanopyArchive --interlock-check --interlock @logs --stations |
        Set-Content -Encoding Ascii -LiteralPath (Join-Path $dest 'review.txt')
    if ($LASTEXITCODE) { throw 'Canopy comparison failed' }
    Write-Output "PASS detached Wildwood and Ridge comparisons in $dest"
    return
}
$cases=if ($MachineOnly) {
    @('Ingenuity/TestElectricWinch','WayfinderII/LeadRoute','Ingenuity/TestWalkControl','Ingenuity/TestWalkInstall',
      'WayfinderII/FieldOffer','Ingenuity/TestCableStock','Ingenuity/TestCableRoll','Ingenuity/TestCableEnds',
      'Ingenuity/TestCablePath','Ingenuity/TestCableDrag','Ingenuity/TestCableCircuit','Ingenuity/TestFieldLoom','Ingenuity/TestLaidCircuit','WayfinderII/CableSection','WayfinderII/CableGrip',
      'Ingenuity/TestCableCut','Ingenuity/TestJumperCut','WayfinderII/SectionQuote',
      'Tether/TestSleeve','Tether/TestGroundPull','Tether/TestBowerStep','Tether/TestBowerEdge',
      'Ingenuity/TestFloorJoin','Tether/TestStemSight','Tether/TestShot','Equipment/GrappleTransfer',
      'Ingenuity/TestWaterBank','Ingenuity/TestWaterLift','Ingenuity/TestBank','Ingenuity/TestWaterDrive','Ingenuity/TestMotor',
      'Ingenuity/TestLineDrive','Ingenuity/TestPlanePull','Ingenuity/TestGearChain','Ingenuity/TestMachineRecord','WayfinderII/PartsTray','WayfinderII/BenchRoute')
} elseif ($WorkshopOnly) {
    @('Ingenuity/TestWindward','WayfinderII/LeadRoute','WayfinderII/PartsTray','WayfinderII/Workshop','WayfinderII/BenchRoute','Ingenuity/TestLivingWorkshop','Ingenuity/TestCableMeter','WayfinderII/DirectWorkshop')
} elseif ($DriveOnly) { @('Equipment/ReelKit','Tether/TestFieldRefit','Ingenuity/TestLineView','Ingenuity/TestReelMounts','Ingenuity/TestReelAssembly','Ingenuity/TestLineDrive','Tether/TestShot','Tether/TestHandControl','Equipment/GrappleTransfer','Tether/TestHandoff','WayfinderII/ReelRefit') } else { @('Ingenuity/TestStrand','Ingenuity/TestSpanBudget','Ingenuity/TestTackle','Ingenuity/TestReeving','Ingenuity/TestSharedLine','Tether/TestShot','Equipment/GrappleProfile','Ingenuity/TestWindward') }
foreach ($test in $cases) {
    Confirm-PortableWindow
    if ($ShotOnly -and $test -ne 'Tether/TestShot') {continue}
    $name=Split-Path $test -Leaf
    $exe=Join-Path $dest "$name.exe"
    $log=Join-Path $dest "$name.txt"
    if ($test -eq 'WayfinderII/ReelRefit') {
        & cl.exe /nologo /std:c++20 /permissive- /EHsc /W4 /WX /c "/Fo$dest\$name.obj" "Tests/$test.cpp" > $log
        if ($LASTEXITCODE) { $failed+=$name; Get-Content $log -Tail 5 } else { Write-Output "PASS $name static assertions" }
        continue
    }
    $ports=if ($test -like 'Ingenuity/TestWater*') { '/ITests/Ingenuity/FiniteStore' }
    & cl.exe /nologo /std:c++20 /permissive- /EHsc $ports /I"Source/UnwrittenLands" /O2 /fp:precise /W4 /WX /I"Source/UnwrittenLands/Engineering" /I"Source/UnwrittenLands/Equipment" /I"Source/UnwrittenLands/UI/WayfinderII" "/Fo$dest\$name.obj" "/Fe$exe" "Tests/$test.cpp" > $log
    if (!$LASTEXITCODE) {
        Confirm-PortableWindow
        & $exe >> $log
    }
    if ($LASTEXITCODE) { $failed+=$name;Get-Content $log -Tail 5 } else { Write-Output "PASS $name";Get-Content $log -Tail 1 }
}
if ($failed.Count) {throw "Failed $failed"}
