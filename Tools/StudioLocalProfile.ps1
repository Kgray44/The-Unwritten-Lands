# Named local preview only. Never overwrite any already saved profile settings.
function Initialize-StudioLocalProfile([string]$Profile,[string]$ConfigDirectory) {
    if($Profile -ne 'D:\UnwrittenLands\StudioPlayerProfile' -or $ConfigDirectory -notin @('Windows','WindowsEditor')){throw 'Unexpected Studio profile path'}
    $folder=Join-Path $Profile ('Saved\Config\'+$ConfigDirectory)
    $cursor=$folder
    while($cursor -and $cursor.StartsWith($Profile,[StringComparison]::OrdinalIgnoreCase)){
        if((Test-Path -LiteralPath $cursor) -and ((Get-Item -LiteralPath $cursor).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Redirected Studio profile rejected'}
        $cursor=Split-Path $cursor -Parent
    }
    [void][IO.Directory]::CreateDirectory($folder)
    $file=Join-Path $folder 'GameUserSettings.ini'
    if(Test-Path -LiteralPath $file){
        if((Get-Item -LiteralPath $file).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Redirected Studio settings rejected'}
        return # Existing owner choice, even if different from the default.
    }
    $groups=@('Resolution','ViewDistance','AntiAliasing','Shadow','GlobalIllumination','Reflection','PostProcess','Texture','Effects','Foliage','Shading','Landscape')
    $settings=@('[/Script/Engine.GameUserSettings]'.Replace('\/','/'),'Version=5','ResolutionSizeX=2560','ResolutionSizeY=1600','LastUserConfirmedResolutionSizeX=2560','LastUserConfirmedResolutionSizeY=1600','FullscreenMode=1','LastConfirmedFullscreenMode=1','bUseVSync=False','bUseDynamicResolution=False','[Radiance.Graphics]','Hardware=1','Lumen=1','Sun=0','Fog=0','Reflections=0','Samples=1','Shelter=0','Starting=False','[ScalabilityGroups]')
    foreach($g in $groups){$settings += ('sg.'+$g+'Quality='+$(if($g -eq 'Resolution'){'100'}else{'3'}))}
    $bytes=[Text.Encoding]::ASCII.GetBytes(($settings -join "`n")+"`n")
    $stream=[IO.File]::Open($file,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try{$stream.Write($bytes,0,$bytes.Length)}finally{$stream.Dispose()}
}
