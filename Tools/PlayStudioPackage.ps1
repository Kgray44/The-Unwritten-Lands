param([Parameter(Mandatory=$true)][string]$Sha,[Parameter(Mandatory=$true)][string]$Attempt)
$ErrorActionPreference='Stop'
if($Sha -cnotmatch '^[a-f0-9]{40}$' -or $Attempt -cnotmatch '^[a-z0-9-]{1,24}$'){throw 'Exact Studio package identity required'}
$Root='D:\UnwrittenLands'
$slot=Join-Path $Root ('StudioPackages\'+$Sha.Substring(0,12)+'-'+$Attempt)
$marker=Join-Path $slot 'receipt.json'
$result=Join-Path $Root ('Evidence\studio-package-'+$Sha.Substring(0,8)+'-'+$Attempt+'-result.json')
$approval=Join-Path $slot 'package-visual.json'
$exe=Join-Path $slot 'Stage\Windows\UnwrittenLands\Binaries\Win64\UnwrittenLands.exe'
$manifest=Join-Path $slot 'stage-files.json'
foreach($p in @($slot,$marker,$result,$approval,$manifest,$exe)){if((Get-Item -LiteralPath $p).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Redirected Studio package rejected'}}
$proof=Get-Content -LiteralPath $result -Raw | ConvertFrom-Json
$visual=Get-Content -LiteralPath $approval -Raw | ConvertFrom-Json
function HashFile([string]$p){(Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash.ToLowerInvariant()}
if((HashFile $marker) -cne (HashFile $result) -or $proof.source -cne $Sha -or $proof.package -ne $slot -or $proof.status -ne 'LOCAL_PRIVATE_PACKAGE_PASS_PENDING_VISUAL_REVIEW' -or $proof.private_only -ne $true -or $proof.package_built -ne $true -or $proof.saved_journey_authority -ne $false -or $proof.normal_pointers_unchanged -ne $true){throw 'Unqualified Studio private package'}
if($visual.source -cne $Sha -or $visual.package_receipt_sha256 -cne (HashFile $result) -or $visual.status -ne 'OWNER_VISUAL_REVIEWED_LOCAL_PREVIEW'){throw 'Exact actual packaged visual review has not completed'}
$recorded=$proof.package_native_proof.images.PSObject.Properties
foreach($r in $recorded){if($visual.reviewed_images.($r.Name) -cne $r.Value.sha256){throw 'Package visual receipt missing actual frame identity'}}
if((HashFile $manifest) -cne $proof.manifest_sha256 -or (HashFile $exe) -cne $proof.exe_sha256){throw 'Qualified package executable or manifest changed'}
if((Test-Path -LiteralPath (Join-Path $Root 'active.json')) -or (Test-Path -LiteralPath (Join-Path $Root 'pending.json')) -or (Test-Path -LiteralPath (Join-Path $Root 'gaming-mode.gate'))){throw 'Native worker or gaming hold active; wait for retirement'}
$profile=Join-Path $Root 'StudioPlayerProfile'
if((Test-Path -LiteralPath $profile) -and ((Get-Item -LiteralPath $profile).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Redirected Studio profile rejected'}
if(!(Test-Path -LiteralPath $profile)){[void][IO.Directory]::CreateDirectory($profile)}
# Separate package and owner profile; no ordinary latest/preview pointer updates.
$launch=@('/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode','-WildwoodStudioProject','-SaveToUserDir',('"-UserDir='+$profile+'"'))
if($proof.ground_profile -eq 'height_blend'){$launch += '-WildwoodStudioGroundTrial'}elseif($proof.ground_profile -ne 'exact_reference'){throw 'Unknown qualified ground profile'}
Start-Process -FilePath $exe -ArgumentList $launch -WorkingDirectory (Split-Path $exe)
