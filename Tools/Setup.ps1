param([string]$Engine="$HOME\Epic Games\UE_5.9")
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$guard="$env:LOCALAPPDATA\AeroStorageWatch\ReserveGuard.ps1"
if(Test-Path $guard){
    powershell.exe -NoProfile -ExecutionPolicy Bypass -File $guard -EstimatedCBytes 536870912 -EstimatedDBytes 536870912
    if($LASTEXITCODE){throw 'Storage reserve'}
}
$version=Get-Content "$Engine\Engine\Build\Build.version" -Raw | ConvertFrom-Json
if ($version.Changelist -ne 61469031) {throw 'Expected UE 5.9.0 CL 61469031'}
$sources=@{'Content'="$Engine\Templates\TP_ThirdPersonBP\Content"}
foreach($name in 'Input','Characters','LevelPrototyping'){
    $sources["Content\$name"]="$Engine\Templates\TemplateResources\High\$name\Content"
}
$bytes=0
foreach($entry in $sources.GetEnumerator()){
    $files=Get-ChildItem -LiteralPath $entry.Value -Recurse -File
    if(!$files){throw "Missing template $($entry.Value)"}
    foreach($file in $files){
        $bytes+=$file.Length
        if($bytes -gt 256MB){throw 'Unexpected template size'}
        $target=Join-Path "$root\$($entry.Key)" $file.FullName.Substring($entry.Value.Length+1)
        if(Test-Path -LiteralPath $target){
            if((Get-FileHash -LiteralPath $target).Hash -ne (Get-FileHash -LiteralPath $file.FullName).Hash){throw "Local edit preserved at $target"}
            continue
        }
        [void][IO.Directory]::CreateDirectory((Split-Path $target))
        [IO.File]::Copy($file.FullName,$target,$false)
    }
}
Write-Output "Installed or verified $bytes bytes of local template assets."
