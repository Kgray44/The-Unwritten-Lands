"""Parse, never execute, the actual Windows PowerShell 5.1 preview launcher."""
from pathlib import Path
import subprocess

def ascii_bytes(file):
    raw=Path(file).read_bytes()
    try:return raw.decode("ascii").replace("\r\n","\n")
    except UnicodeDecodeError as exc:raise RuntimeError(f"Preview launcher must be ASCII for Windows PowerShell 5.1: {file}") from exc

def parse_ps(file):
    file=Path(file).resolve()
    escaped=str(file).replace("'","''")
    script=f"$t=$null;$e=$null;[System.Management.Automation.Language.Parser]::ParseFile('{escaped}',[ref]$t,[ref]$e)|Out-Null;if($e.Count){{$e|Out-String|Write-Error;exit 1}}"
    result=subprocess.run(["powershell.exe","-NoProfile","-NonInteractive","-Command",script],capture_output=True,text=True,timeout=20)
    if result.returncode:raise RuntimeError(f"Windows PowerShell rejected {file}: {result.stderr}")

def validate(root,source):
    for name in ("PlayLanternPreview.ps1","PlayLanternPreview.cmd"):
        installed,tracked=Path(root)/name,Path(source)/name
        content=ascii_bytes(tracked)
        if ascii_bytes(installed)!=content:raise RuntimeError(f"Installed preview launcher differs from validated source: {name}")
        if name.endswith(".ps1"):
            parse_ps(tracked);parse_ps(installed)
        elif not all(x in content for x in ("if errorlevel 1","pause","exit /b 1")):
            raise RuntimeError("Preview launcher must show and propagate failure")
