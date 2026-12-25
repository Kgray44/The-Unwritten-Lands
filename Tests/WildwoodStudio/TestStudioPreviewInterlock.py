"""Actual Windows interop against isolated temporary locks, never the native worker lock or launcher."""
from pathlib import Path
import os,subprocess,tempfile,unittest
ROOT=Path(__file__).resolve().parents[2]
LAUNCH=ROOT/'Tools/PlayStudio.ps1'
PS=r"""
param([string]$Source,[string]$Root,[string]$Mode)
$ErrorActionPreference='Stop'
$tok=$null;$err=$null
$ast=[System.Management.Automation.Language.Parser]::ParseFile($Source,[ref]$tok,[ref]$err)
if($err.Count){throw 'Invalid PowerShell source'}
foreach($Name in @('Open-StudioPreviewWorker','New-StudioPreviewLease')){
    $nodes=$ast.FindAll({param($n) $n -is [System.Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq $Name},$false)
    if($nodes.Count -ne 1){throw 'Missing exact helper'}
    . ([scriptblock]::Create($nodes[0].Extent.Text))
}
if($Mode -eq 'attempt'){
    try{$h=Open-StudioPreviewWorker $Root}catch{[Console]::WriteLine('BLOCKED');exit 3}
    $h.Unlock(0,1);$h.Dispose();[Console]::WriteLine('ACQUIRED');exit 0
}
if($Mode -eq 'hold'){
    $h=Open-StudioPreviewWorker $Root
    try{[Console]::WriteLine('HELD');[void][Console]::ReadLine()}
    finally{$h.Unlock(0,1);$h.Dispose()}
    exit 0
}
if($Mode -eq 'lease_abort'){
    $h=New-StudioPreviewLease $Root
    if(!(Get-ChildItem -LiteralPath $Root -Filter 'lease-*' -File)){exit 4}
    [Environment]::Exit(0) # bypass the wrapper finally; OS closes non-inheritable handle
}
if($Mode -eq 'lease'){
    $h=New-StudioPreviewLease $Root
    try{[Console]::WriteLine('LEASED');[void][Console]::ReadLine()}
    finally{$h.Dispose()}
    exit 0
}
throw 'Unknown test fixture mode'
"""
class Source(unittest.TestCase):
    def test_actual_admission_order_and_lifetime(self):
        s=LAUNCH.read_text();body=s[s.index('$worker=$null;$registry=$null;$lease=$null;$game=$null'):]
        needles=('Open-StudioPreviewWorker $Root',"$registry=[IO.File]::Open",'Assert-StudioPreviewIdle $Root',"$copyReceiptPath=Join-Path",'Initialize-StudioLocalProfile $profile', 'New-StudioPreviewLease $Root','Start-Process -FilePath $editor','$worker.Unlock(0,1)','$game.WaitForExit()','$lease.Dispose()')
        positions=[body.index(n) for n in needles];self.assertEqual(positions,sorted(positions))
        self.assertIn('UnrealBuildTool|AutomationTool',s);self.assertIn("Name='dotnet.exe'",s);self.assertIn('DeleteOnClose',s)
        self.assertIn('$result.copy_receipt_sha256 -cne $coverage.copy_receipt_sha256',body)
        self.assertIn('$receipt.private_renderer_sha256',body)
@unittest.skipUnless(os.name=='nt','Actual Windows byte-lock compatibility')
class WindowsInterop(unittest.TestCase):
    def run_fixture(self,folder,script,mode,wait=True):
        args=['powershell.exe','-NoProfile','-NonInteractive','-ExecutionPolicy','Bypass','-File',str(script),'-Source',str(LAUNCH),'-Root',str(folder),'-Mode',mode]
        opts=dict(text=True,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,creationflags=subprocess.CREATE_NO_WINDOW)
        return subprocess.run(args,timeout=15,**opts) if wait else subprocess.Popen(args,**opts)
    def test_real_windows_byte_lock_both_directions_and_delete_on_close(self):
        import msvcrt
        with tempfile.TemporaryDirectory(dir=ROOT) as td:
            folder=Path(td);script=folder/'interop.ps1';script.write_text(PS)
            worker=folder/'worker.lock';worker.touch()
            with worker.open('a+b') as h:
                h.seek(0);msvcrt.locking(h.fileno(),msvcrt.LK_NBLCK,1)
                try:
                    blocked=self.run_fixture(folder,script,'attempt');self.assertEqual(blocked.returncode,3,blocked.stderr);self.assertEqual(blocked.stdout.strip(),'BLOCKED')
                finally:h.seek(0);msvcrt.locking(h.fileno(),msvcrt.LK_UNLCK,1)
            self.assertEqual(self.run_fixture(folder,script,'attempt').returncode,0)
            proc=self.run_fixture(folder,script,'hold',False)
            try:
                self.assertEqual(proc.stdout.readline().strip(),'HELD')
                with worker.open('a+b') as h:
                    h.seek(0)
                    with self.assertRaises(OSError):msvcrt.locking(h.fileno(),msvcrt.LK_NBLCK,1)
                proc.stdin.write('\n');proc.stdin.flush();self.assertEqual(proc.wait(timeout=15),0)
            finally:
                if proc.poll() is None:proc.stdin.write('\n');proc.stdin.flush();proc.wait(timeout=15)
                proc.stdin.close();proc.stdout.close();proc.stderr.close()
            with worker.open('a+b') as h:
                h.seek(0);msvcrt.locking(h.fileno(),msvcrt.LK_NBLCK,1);h.seek(0);msvcrt.locking(h.fileno(),msvcrt.LK_UNLCK,1)
            proc=self.run_fixture(folder,script,'lease',False)
            try:
                self.assertEqual(proc.stdout.readline().strip(),'LEASED');self.assertEqual(len(list(folder.glob('lease-*'))),1)
                proc.stdin.write('\n');proc.stdin.flush();self.assertEqual(proc.wait(timeout=15),0);self.assertEqual(list(folder.glob('lease-*')),[])
            finally:
                if proc.poll() is None:proc.stdin.write('\n');proc.stdin.flush();proc.wait(timeout=15)
                proc.stdin.close();proc.stdout.close();proc.stderr.close()
            abrupt=self.run_fixture(folder,script,'lease_abort');self.assertEqual(abrupt.returncode,0,abrupt.stderr);self.assertEqual(list(folder.glob('lease-*')),[])
if __name__=='__main__':unittest.main()
