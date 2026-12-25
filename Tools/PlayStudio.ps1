param([Parameter(Mandatory=$true)][string]$Sha,[Parameter(Mandatory=$true)][string]$Attempt,[Parameter(Mandatory=$true)][string]$CoverageAttempt,[Parameter(Mandatory=$true)][string]$VisualApproval,[string]$CopyRoot,[switch]$Direct)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'StudioLocalProfile.ps1')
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
$approved=Get-Content -LiteralPath $approvalPath -Raw | ConvertFrom-Json
if($coverage.source -cne $Sha -or $coverage.status -ne 'LOCAL_EDITOR_COVERAGE_PASS_PENDING_VISUAL_REVIEW' -or $coverage.local_preview_runtime.profile -ne $result.local_preview_runtime.profile -or $coverage.editor_dll_sha256 -cne $result.editor_dll_sha256 -or $coverage.actual_seated_geographic_regions.Count -ne 8){throw 'Exact same-source full geography not qualified'}
if($approved.source -cne $Sha -or $approved.local_preview_profile -ne $result.local_preview_runtime.profile -or $approved.visual_status -ne 'ACCEPTED_LOCAL_PREVIEW' -or $approved.editor_route_sha256 -cne (Get-FileHash -LiteralPath $routePath -Algorithm SHA256).Hash.ToLowerInvariant() -or $approved.editor_coverage_sha256 -cne (Get-FileHash -LiteralPath $coveragePath -Algorithm SHA256).Hash.ToLowerInvariant()){throw 'Actual exact private visual review not accepted'}
foreach($proof in @($result,$coverage)){foreach($row in $proof.images.PSObject.Properties){if($approved.reviewed_images.($row.Name) -cne $row.Value.sha256){throw 'Actual image review missing'}}}
$source=Join-Path $project 'UnwrittenLands.uproject'
$dll=Join-Path $project 'Binaries\Win64\UnrealEditor-UnwrittenLands.dll'
if((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant() -cne $receipt.project_sha256 -or
   (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash.ToLowerInvariant() -cne $result.editor_dll_sha256){throw 'Exact qualified copy changed'}
if((Test-Path -LiteralPath (Join-Path $Root 'active.json')) -or (Test-Path -LiteralPath (Join-Path $Root 'pending.json')) -or (Test-Path -LiteralPath (Join-Path $Root 'gaming-mode.gate')) -or (Get-Process UnrealEditor,UnwrittenLands,UnrealBuildTool,ShaderCompileWorker -ErrorAction SilentlyContinue)){throw 'Native worker currently active; wait for retirement'}
foreach($p in @($copy,$project,$source,$dll)){if((Get-Item -LiteralPath $p).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Redirected Studio project rejected'}}
$profile=Join-Path $Root 'StudioPlayerProfile'
if(Test-Path -LiteralPath $profile){if((Get-Item -LiteralPath $profile).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Redirected Studio player profile rejected'}}
Initialize-StudioLocalProfile $profile 'Windows'
Initialize-StudioLocalProfile $profile 'WindowsEditor'
$editor=Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$level='/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode'
if($Direct){$level+='?WildwoodStudio01'}
# This is an independent editor-game preview, not a replacement packaged build.
# The named project and user directory keep all normal-release paths intact.
Start-Process -FilePath $editor -ArgumentList @('"' + $source + '"',$level,'-game','-WildwoodStudioProject','-StudioLocalPreviewV1','-SaveToUserDir',('"-UserDir='+$profile+'"')) -WorkingDirectory $project
