param([Parameter(Mandatory=$true)][string]$Config,[Parameter(Mandatory=$true)][string]$ConfigSha,[Parameter(Mandatory=$true)][string]$Attempt)
$ErrorActionPreference='Stop'
$Root='D:\UnwrittenLands'
# Reuse the exact existing Windows byte-range worker/owner lease mechanism;
# extract only the named helper declarations, not the V1 launch script body.
$parserTokens=$null;$parserErrors=$null
$ast=[System.Management.Automation.Language.Parser]::ParseFile((Join-Path $PSScriptRoot 'PlayStudio.ps1'),[ref]$parserTokens,[ref]$parserErrors)
if($parserErrors.Count){throw 'Invalid existing preview interlock source'}
foreach($name in @('Open-StudioPreviewWorker','New-StudioPreviewLease','Assert-StudioPreviewIdle')){
    $nodes=$ast.FindAll({param($n) $n -is [System.Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq $name},$false)
    if($nodes.Count -ne 1){throw 'Exact existing preview interlock unavailable'}
    . ([scriptblock]::Create($nodes[0].Extent.Text))
}
if($ConfigSha -cnotmatch '^[a-f0-9]{64}$' -or $Attempt -cnotmatch '^[a-z0-9-]{1,32}$'){throw 'Exact immutable V2 owner configuration required'}
$worker=$null;$registry=$null;$lease=$null;$game=$null
try{
  try{
    $worker=Open-StudioPreviewWorker $Root
    $registryPath=Join-Path $Root 'registry.lock'
    if((Test-Path -LiteralPath $registryPath) -and ((Get-Item -LiteralPath $registryPath).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Redirected registry lock rejected'}
    $registry=[IO.File]::Open($registryPath,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    Assert-StudioPreviewIdle $Root
    # All exact copy, module, asset, native receipts and visual approval verified
    # within this lock. Python outputs only the fixed typed owner command.
    $previous=$env:PYTHONPATH
    try{
      $env:PYTHONPATH=(Join-Path (Split-Path $PSScriptRoot -Parent) 'Tests\WildwoodStudio')
      $json=& python -B (Join-Path $PSScriptRoot 'StudioReviewedPreview.py') --config $Config --config-sha $ConfigSha --action owner-command --attempt $Attempt
      if($LASTEXITCODE -ne 0){throw 'Reviewed V2 manifest/evidence refused'}
      $command=$json|ConvertFrom-Json
    }finally{$env:PYTHONPATH=$previous}
    if($command.mask -ne 4 -or $command.profile -ne 'D:\UnwrittenLands\StudioPlayerProfileV2' -or !$command.project.StartsWith('D:\UnwrittenLands\WildwoodStudioV2Runtime\')){throw 'Unexpected V2 command scope'}
    $editor=$command.args[0];$args=@()
    foreach($arg in ($command.args|Select-Object -Skip 1)){
      if($arg.Contains('"') -or $arg.Contains("`r") -or $arg.Contains("`n")){throw 'Unsafe V2 command argument'}
      $args+=('"'+$arg+'"')
    }
    $lease=New-StudioPreviewLease $Root
    $game=Start-Process -FilePath $editor -ArgumentList $args -WorkingDirectory $command.project -PassThru
    $bytes=[Text.Encoding]::ASCII.GetBytes([string]$game.Id);$lease.Write($bytes,0,$bytes.Length);$lease.Flush()
  }finally{
    if($registry){$registry.Dispose()}
    if($worker){try{$worker.Unlock(0,1)}finally{$worker.Dispose()}}
  }
  $game.WaitForExit()
}finally{
  try{if($game){if(!$game.HasExited){$game.WaitForExit()}}}finally{if($lease){$lease.Dispose()}}
}
