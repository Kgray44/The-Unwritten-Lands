param([Parameter(Mandatory=$true)][string]$Sha,[Parameter(Mandatory=$true)][string]$Attempt,[string]$CopyRoot,[switch]$Direct)
$ErrorActionPreference='Stop'
if($Sha -cnotmatch '^[a-f0-9]{40}$' -or $Attempt -cnotmatch '^[a-z0-9-]{1,24}$'){throw 'Exact Studio qualification identity required'}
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
   $result.saved_journey_authority -ne $false -or $result.package_built -ne $false){throw 'Unqualified Studio copy; keep the ordinary launcher untouched'}
$source=Join-Path $project 'UnwrittenLands.uproject'
$dll=Join-Path $project 'Binaries\Win64\UnrealEditor-UnwrittenLands.dll'
if((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash.ToLowerInvariant() -cne $receipt.project_sha256 -or
   (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash.ToLowerInvariant() -cne $result.editor_dll_sha256){throw 'Exact qualified copy changed'}
if(Test-Path -LiteralPath (Join-Path $Root 'active.json')){throw 'Native worker currently active; wait for retirement'}
foreach($p in @($copy,$project,$source,$dll)){if((Get-Item -LiteralPath $p).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Redirected Studio project rejected'}}
$profile=Join-Path $Root 'StudioPlayerProfile'
if(Test-Path -LiteralPath $profile){if((Get-Item -LiteralPath $profile).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Redirected Studio player profile rejected'}}
else{[void][IO.Directory]::CreateDirectory($profile)}
$editor=Join-Path $HOME 'Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$level='/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode'
if($Direct){$level+='?WildwoodStudio01'}
# This is an independent editor-game preview, not a replacement packaged build.
# The named project and user directory keep all normal-release paths intact.
Start-Process -FilePath $editor -ArgumentList @('"' + $source + '"',$level,'-game','-WildwoodStudioProject','-SaveToUserDir',('"-UserDir='+$profile+'"')) -WorkingDirectory $project
