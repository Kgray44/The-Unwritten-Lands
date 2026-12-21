param([string[]]$Seeds=@('17437','204','232'),[switch]$BuildOnly,[switch]$Reuse,[string]$Receipt='')
$ErrorActionPreference='Stop'
Set-Location "$PSScriptRoot/../.."
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$env:LOCALAPPDATA/AeroStorageWatch/ReserveGuard.ps1" -EstimatedCBytes 268435456 -EstimatedDBytes 0
if($LASTEXITCODE){throw 'Storage reserve'}
function Confirm-OdysseySlot {
    if ((Get-Process UnwrittenLands*,UnrealEditor*,ShaderCompileWorker*,cl -ErrorAction SilentlyContinue) -or
        (Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory -lt 4194304) {throw 'Defer to player or heavy job'}
}
Confirm-OdysseySlot
$w=New-Item -Force -Type Directory 'Local/Odyssey'
$env:TEMP=$w.FullName
$env:TMP=$env:TEMP
$self=[Diagnostics.Process]::GetCurrentProcess()
$self.PriorityClass='Idle'
$self.ProcessorAffinity=4
if(!$Reuse) {
    $vc=& "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $setup=Join-Path $vc 'Common7/Tools/VsDevCmd.bat'
    cmd.exe /d /c "call `"$setup`" -no_logo -arch=x64 -host_arch=x64 >nul && set" | ForEach-Object {
        if ($_ -match '^([^=]+)=(.*)$' -and $Matches[1] -notlike 'GIT_*') { [Environment]::SetEnvironmentVariable($Matches[1],$Matches[2],"Process") }
    }
    if ($LASTEXITCODE) {throw 'MSVC setup'}
    $terra='Source/UnwrittenLands/Verdant/Terra'
    if(!(Test-Path "$terra/ProvinceCorridor.h")){
        # Private Terra dependency. Materialize only this one unchanged header for the test.
        New-Item -Force -Type Directory "$w/Verdant/Terra" | Out-Null
        git show "f823ac5d39e02acee6bb7f3fb9f47ccb769eabaf:$terra/ProvinceCorridor.h" | Set-Content -Encoding utf8 "$w/Verdant/Terra/ProvinceCorridor.h"
        if($LASTEXITCODE){throw 'Need Terra ProvinceCorridor.h from f823ac5d3'}
    }
    if(!(Test-Path "$terra/ProvinceBankOwners.h")){
        New-Item -Force -Type Directory "$w/Verdant/Terra" | Out-Null
        git show "269dd4afbbe78b55f7d305391171743a51b3b9d5:$terra/ProvinceBankOwners.h" | Set-Content -Encoding utf8 "$w/Verdant/Terra/ProvinceBankOwners.h"
        if($LASTEXITCODE){throw 'Need Terra ProvinceBankOwners.h from 269dd4af'}
    }
    cl.exe /nologo /O2 /std:c++20 /EHsc /fp:precise /utf-8 /W4 /I Source/UnwrittenLands /I $terra /I "$w" Tests/Odyssey/Walk.cpp "/Fo$w/Walk.obj" "/Fe$w/Walk.exe" /link /STACK:8388608
    if($LASTEXITCODE){throw 'Odyssey compile'}
}
if($BuildOnly){return}
foreach($seed in $Seeds) {
    Confirm-OdysseySlot
    if($Receipt){
        if($Receipt -notmatch '^[A-Za-z0-9]+$' -or $seed -notmatch '^[0-9]{1,9}$'){throw 'Invalid receipt name'}
        $destination=Join-Path $w "$Receipt-$seed.log"
        if(Test-Path -LiteralPath $destination){throw 'Retain first result'}
        git rev-parse HEAD | Set-Content -Encoding ascii $destination
        & "$w/Walk.exe" $seed | Tee-Object -FilePath "$destination.txt"
        "exit=$LASTEXITCODE" | Add-Content -Encoding ascii $destination
    }else{& "$w/Walk.exe" $seed}
    if($LASTEXITCODE){throw "Odyssey failed $seed"}
}
