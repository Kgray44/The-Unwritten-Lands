"""Exercise the actual Play script in a private fixture with a stand-in game."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest


@unittest.skipUnless(sys.platform=="win32","Windows launcher")
class LaunchPriority(unittest.TestCase):
    def test_reserve_before_spawn_and_release_on_failure(self):
        with TemporaryDirectory() as folder:
            root=Path(folder)
            fixture=Path(__file__).with_name("Play.ps1").read_text()
            self.assertEqual(fixture.count("Start-Process"),1)
            (root/"Play.ps1").write_text(fixture.replace("Start-Process","Invoke-GameFixture"))
            for file in ("latest.json","Slots/142/receipt.json","Evidence/142-verified.json"):
                path=root/file
                path.parent.mkdir(parents=True,exist_ok=True)
                path.write_text('{"id":142,"sha":"sample"}')
            (root/"Review.ps1").write_text(r"""
$ErrorActionPreference='Stop'
function Invoke-GameFixture {
    param([string]$FilePath,[string]$ArgumentList,[switch]$PassThru)
    if(!(Test-Path -LiteralPath "$PSScriptRoot\lease-142-$PID")){throw 'No pre-launch marker'}
    if($FilePath -ne "$PSScriptRoot\Slots\142\Windows\UnwrittenLands.exe"){throw 'Unexpected path'}
    if(!$PassThru -or $ArgumentList -notlike '*-SaveToUserDir*'){throw 'No isolated data root'}
    if($fail){throw 'Simulated failure'}
    if($ArgumentList -ne $expected){throw "Unexpected mode $ArgumentList"}
    $child=[PSCustomObject]@{Id=7654}
    $child | Add-Member ScriptMethod WaitForExit {
        if(![IO.File]::Exists("$PSScriptRoot\lease-142-$PID")){throw 'Lease dropped early'}
    }
    return $child
}
$fail=$true
try { & "$PSScriptRoot\Play.ps1"; throw 'Unexpected success' }
catch { if($_.Exception.Message -ne 'Simulated failure'){throw} }
if(Get-ChildItem -LiteralPath $PSScriptRoot -Filter 'lease-*'){throw 'Leaked failed launch'}
$fail=$false
$expected="-UserDir=$PSScriptRoot\Player -SaveToUserDir"
& "$PSScriptRoot\Play.ps1"
try { & "$PSScriptRoot\Play.ps1" -Highwood; throw 'Accepted unsupported forest' }
catch { if($_.Exception.Message -ne 'Highwood has not been published yet'){throw} }
try { & "$PSScriptRoot\Play.ps1" -Tether; throw 'Accepted unsupported package' }
catch { if($_.Exception.Message -ne 'This build has no Tether preview'){throw} }
$expected+=" -StockCamera"
& "$PSScriptRoot\Play.ps1" -StockCamera
$expected="-UserDir=$PSScriptRoot\Showcase -SaveToUserDir -FiveFaces"
& "$PSScriptRoot\Play.ps1" -Showcase
if(Get-ChildItem -LiteralPath $PSScriptRoot -Filter 'lease-*'){throw 'Leaked marker'}
foreach($item in 'latest.json','Slots/142/receipt.json','Evidence/142-verified.json'){
    Set-Content -LiteralPath "$PSScriptRoot\$item" -Value '{"id":142,"sha":"sample","tether_trial":true,"highwood":true}'
}
$expected="-UserDir=$PSScriptRoot\Player -SaveToUserDir -FreeGaze -FieldCamera -TetherTrial"
& "$PSScriptRoot\Play.ps1" -Tether
$expected="-UserDir=$PSScriptRoot\Highwood1 -SaveToUserDir -HighwoodOne"
& "$PSScriptRoot\Play.ps1" -Highwood
$expected+=" -SafeLighting -nohdr -noraytracing"
& "$PSScriptRoot\Play.ps1" -Highwood -SafeLighting
if((Get-Content -LiteralPath "$PSScriptRoot\last-player-exit") -ne '7654'){throw 'Missing grace'}
""")
            result=subprocess.run(["powershell.exe","-NoProfile","-ExecutionPolicy","Bypass","-File",
                                   root/"Review.ps1"],cwd=root,capture_output=True,text=True,timeout=30)
            self.assertEqual(result.returncode,0,result.stderr)
