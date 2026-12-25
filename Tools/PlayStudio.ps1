param([Parameter(Mandatory=$true)][string]$Sha,[Parameter(Mandatory=$true)][string]$Attempt,[Parameter(Mandatory=$true)][string]$CoverageAttempt,[Parameter(Mandatory=$true)][string]$VisualApproval,[string]$CopyRoot,[switch]$Direct)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'StudioLocalProfile.ps1')
# The native worker uses a Windows byte-range lock on byte zero of worker.lock.
# Take it nonblocking for owner admission, never for the player's lifetime.
function Open-StudioPreviewWorker([string]$Root) {
    $path=Join-Path $Root 'worker.lock'
    if((Test-Path -LiteralPath $path) -and ((Get-Item -LiteralPath $path).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Redirected worker lock rejected'}
    $handle=[IO.File]::Open($path,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::ReadWrite)
    try{$handle.Lock(0,1);return $handle}
    catch{$handle.Dispose();throw 'Native worker owns admission; try again after the current operation retires'}
}
function New-StudioPreviewLease([string]$Root) {
    # Existing Package.playing() recognizes any lease-* and actual editor
    # process. DeleteOnClose makes a closed or crashed wrapper non-stale.
    $path=Join-Path $Root ('lease-studio-'+$PID)
    return [IO.FileStream]::new($path,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::Read,4096,[IO.FileOptions]::DeleteOnClose)
}
function Assert-StudioPreviewIdle([string]$Root) {
    foreach($name in @('active.json','pending.json','gaming-mode.gate')){if(Test-Path -LiteralPath (Join-Path $Root $name)){throw 'Native worker/player/queue currently active; wait for retirement'}}
    if(Get-ChildItem -LiteralPath $Root -Filter 'lease-*' -File){throw 'Existing player lease active'}
    if(Get-Process UnrealEditor,UnrealEditor-Cmd,UnwrittenLands,UnrealGame,UnrealBuildTool,UnrealHeaderTool,AutomationTool,ShaderCompileWorker,cl,link,bf6 -ErrorAction SilentlyContinue){throw 'Native worker or player currently active; wait for retirement'}
    # UE5.9 UBT/UAT may be dotnet.exe, not UnrealBuildTool.exe.
    foreach($p in Get-CimInstance -ClassName Win32_Process -Filter "Name='dotnet.exe'" -ErrorAction Stop){
        if(!$p.CommandLine -or $p.CommandLine -match '(?i)(UnrealBuildTool|AutomationTool)(\.dll|\.exe|\s|"|$)'){throw 'Native or unclassifiable .NET worker active; wait for retirement'}
    }
    # Development/Shipping suffix processes are not the generic process names.
    if(Get-Process -ErrorAction Stop | Where-Object {$_.ProcessName -match '^(UnwrittenLands|UnrealGame)-Win64-'} ){throw 'Existing game player active'}
}
if($Sha -cnotmatch '^[a-f0-9]{40}$' -or $Attempt -cnotmatch '^[a-z0-9-]{1,24}$' -or $CoverageAttempt -cnotmatch '^[a-z0-9-]{1,24}$'){throw 'Exact Studio qualification identity required'}
$Root='D:\UnwrittenLands'
$baseRoot=Join-Path $Root 'WildwoodStudioRuntime'
$copy=if($CopyRoot){[IO.Path]::GetFullPath($CopyRoot)}else{Join-Path $baseRoot $Sha.Substring(0,12)}
if((Split-Path $copy) -ne $baseRoot){throw 'Exact isolated Studio copy root required'}
$project=Join-Path $copy 'Project'
$receipt=Get-Content -LiteralPath (Join-Path $copy 'studio-copy.json') -Raw | ConvertFrom-Json
if((Split-Path $copy -Leaf) -ne $Sha.Substring(0,12)){if(!$receipt.repair){throw 'Exact repaired Studio lineage required'};$origin=if($receipt.repair.origin_source){$receipt.repair.origin_source}else{$receipt.repair.previous_source};if((Split-Path $copy -Leaf) -ne $origin.Substring(0,12)){throw 'Exact repaired Studio lineage required'}}
$result=Get-Content -LiteralPath (Join-Path $Root ('Evidence\studio-native-'+$Sha.Substring(0,8)+'-'+$Attempt+'-result.json')) -Raw | ConvertFrom-Json
if($receipt.source -cne $Sha -or $receipt.project -ne $project -or $result.source -cne $Sha -or
   $result.status -ne 'LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW' -or $result.project -ne $project -or
   $result.saved_journey_authority -ne $false -or $result.package_built -ne $false -or $result.local_preview_runtime.profile -ne 'STUDIO_LOCAL_PLAYABLE_V1_HWGI_VSM'){throw 'Unqualified Studio copy; keep the ordinary launcher untouched'}
$coveragePath=Join-Path $Root ('Evidence\studio-native-'+$Sha.Substring(0,8)+'-'+$CoverageAttempt+'-result.json')
$routePath=Join-Path $Root ('Evidence\studio-native-'+$Sha.Substring(0,8)+'-'+$Attempt+'-result.json')
$approvalPath=[IO.Path]::GetFullPath($VisualApproval)
if((Split-Path $approvalPath -Parent) -ne (Join-Path $Root 'Evidence')){throw 'Exact isolated visual review receipt required'}
foreach($p in @($coveragePath,$routePath,$approvalPath)){if((Get-Item -LiteralPath $p).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Redirected proof rejected'}}
$coverage=Get-Content -LiteralPath $coveragePath -Raw | ConvertFrom-Json
$approvalSha=(Get-FileHash -LiteralPath $approvalPath -Algorithm SHA256).Hash.ToLowerInvariant()
$approved=Get-Content -LiteralPath $approvalPath -Raw | ConvertFrom-Json
if($coverage.source -cne $Sha -or $coverage.status -ne 'LOCAL_EDITOR_COVERAGE_PASS_PENDING_VISUAL_REVIEW' -or $coverage.local_preview_runtime.profile -ne $result.local_preview_runtime.profile -or $coverage.editor_dll_sha256 -cne $result.editor_dll_sha256 -or $coverage.actual_seated_geographic_regions.Count -ne 8){throw 'Exact same-source full geography not qualified'}
if($approved.source -cne $Sha -or $approved.local_preview_profile -ne $result.local_preview_runtime.profile -or $approved.visual_status -ne 'ACCEPTED_LOCAL_PREVIEW' -or $approved.editor_route_sha256 -cne (Get-FileHash -LiteralPath $routePath -Algorithm SHA256).Hash.ToLowerInvariant() -or $approved.editor_coverage_sha256 -cne (Get-FileHash -LiteralPath $coveragePath -Algorithm SHA256).Hash.ToLowerInvariant()){throw 'Actual exact private visual review not accepted'}
foreach($proof in @($result,$coverage)){foreach($row in $proof.images.PSObject.Properties){if($approved.reviewed_images.($row.Name) -cne $row.Value.sha256){throw 'Actual image review missing'}}}
$source=Join-Path $project 'UnwrittenLands.uproject'
$dll=Join-Path $project 'Binaries\Win64\UnrealEditor-UnwrittenLands.dll'
if((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant() -cne $receipt.project_sha256 -or
   (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash.ToLowerInvariant() -cne $result.editor_dll_sha256){throw 'Exact qualified copy changed'}
foreach($p in @($copy,$project,$source,$dll)){if((Get-Item -LiteralPath $p).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Redirected Studio project rejected'}}
$profile=Join-Path $Root 'StudioPlayerProfile'
if(Test-Path -LiteralPath $profile){if((Get-Item -LiteralPath $profile).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Redirected Studio player profile rejected'}}
$editor=Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$level='/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode'
if($Direct){$level+='?WildwoodStudio01'}
# The current qualified copy is a separate editor game, not a packaged slot.
# Worker then registry matches native lock order; never hold either while playing.
$worker=$null;$registry=$null;$lease=$null;$game=$null
try {
    try {
        $worker=Open-StudioPreviewWorker $Root
        $registryPath=Join-Path $Root 'registry.lock'
        if((Test-Path -LiteralPath $registryPath) -and ((Get-Item -LiteralPath $registryPath).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Redirected registry lock rejected'}
        $registry=[IO.File]::Open($registryPath,[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
        Assert-StudioPreviewIdle $Root
        # The approved runtime may have changed while this caller waited on
        # read-only proof checks. Recheck actual bytes inside admission.
        $copyReceiptPath=Join-Path $copy 'studio-copy.json'
        $rendererPath=Join-Path $project 'Config\DefaultEngine.ini'
        foreach($p in @($copy,$project,$source,$dll,$copyReceiptPath,$rendererPath,$routePath,$coveragePath,$approvalPath)){if((Get-Item -LiteralPath $p).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Redirected proof or runtime rejected'}}
        if((Get-FileHash -LiteralPath $copyReceiptPath -Algorithm SHA256).Hash.ToLowerInvariant() -cne $result.copy_receipt_sha256 -or
           $result.copy_receipt_sha256 -cne $coverage.copy_receipt_sha256 -or
           (Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant() -cne $receipt.project_sha256 -or
           (Get-FileHash -LiteralPath $rendererPath -Algorithm SHA256).Hash.ToLowerInvariant() -cne $receipt.private_renderer_sha256 -or
           (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash.ToLowerInvariant() -cne $result.editor_dll_sha256 -or
           (Get-FileHash -LiteralPath $routePath -Algorithm SHA256).Hash.ToLowerInvariant() -cne $approved.editor_route_sha256 -or
           (Get-FileHash -LiteralPath $coveragePath -Algorithm SHA256).Hash.ToLowerInvariant() -cne $approved.editor_coverage_sha256 -or
           (Get-FileHash -LiteralPath $approvalPath -Algorithm SHA256).Hash.ToLowerInvariant() -cne $approvalSha){throw 'Exact approved copy or receipts changed during admission'}
        # Do not seed even a fresh profile until the interlocked admission succeeds.
        Initialize-StudioLocalProfile $profile 'Windows'
        Initialize-StudioLocalProfile $profile 'WindowsEditor'
        $lease=New-StudioPreviewLease $Root
        $game=Start-Process -FilePath $editor -ArgumentList @('"' + $source + '"',$level,'-game','-WildwoodStudioProject','-StudioLocalPreviewV1','-SaveToUserDir',('"-UserDir='+$profile+'"')) -WorkingDirectory $project -PassThru
        $bytes=[Text.Encoding]::ASCII.GetBytes([string]$game.Id)
        $lease.Write($bytes,0,$bytes.Length);$lease.Flush()
    } finally {
        if($registry){$registry.Dispose()}
        if($worker){try{$worker.Unlock(0,1)}finally{$worker.Dispose()}}
    }
    # The owner lease, not the worker lock, blocks new native work while playing.
    $game.WaitForExit()
} finally {
    try {
        if($game){
            # If lease PID publication failed after process creation, preserve the
            # already launched owner process and lease until actual retirement.
            if(!$game.HasExited){$game.WaitForExit()}
            [IO.File]::WriteAllText((Join-Path $Root 'last-player-exit'),[string]$game.Id)
        }
    } finally {if($lease){$lease.Dispose()}}
}
