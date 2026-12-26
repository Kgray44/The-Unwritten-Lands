#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"

namespace WildwoodStudio
{
// Read only on the game thread, from the actual terrain's assigned material.
// No loading, residency request, async compilation wait or renderer override.
// Platform top mip and resident mip count are distinct from imported size.
struct FStudioGroundTextureWitness
{
    int32 Bindings=0, SourceExact=0, NonDefault=0, Resident=0;
    bool bUnexpectedVirtual=false;
    bool Ready() const
    {
        return Bindings>0 && SourceExact==Bindings && NonDefault==Bindings &&
            Resident==Bindings && !bUnexpectedVirtual;
    }
};

inline FStudioGroundTextureWitness ObserveGroundTextures(
    UMaterialInterface* AssignedMaterial, bool bTrial, const TCHAR* Scene, bool Log=true,bool bEcology=false,bool bTileableRock=false,bool bSpringCover=false,bool bMeadowSurface=false)
{
    FStudioGroundTextureWitness Witness;
    auto Record=[&](const TCHAR* Parameter, int32 ExpectedSource)
    {
        ++Witness.Bindings;
        UTexture* Value=nullptr;
        const bool bBound=AssignedMaterial &&
            AssignedMaterial->GetTextureParameterValue(FHashedMaterialParameterInfo(Parameter),Value);
        UTexture2D* Texture=bBound?Cast<UTexture2D>(Value):nullptr;
        if (!Texture)
        {
            if(Log)UE_LOG(LogTemp,Warning,TEXT("STUDIO_GROUND_TEXTURE scene=%s parameter=%s bound=0"),Scene,Parameter);
            return;
        }
        const FIntPoint Imported=Texture->GetImportedSize();
        const bool bSourceExact=Imported.X==ExpectedSource && Imported.Y==ExpectedSource;
        Witness.SourceExact+=int32(bSourceExact);
        bool bDefault=false;
#if WITH_EDITOR
        bDefault=Texture->IsDefaultTexture();
#endif
        const bool bVirtual=Texture->IsCurrentlyVirtualTextured();
        Witness.bUnexpectedVirtual|=bVirtual;
        const int32 PlatformX=Texture->GetSizeX(),PlatformY=Texture->GetSizeY();
        const int32 Available=bDefault?0:Texture->GetNumMips();
        const int32 Resident=bDefault?0:Texture->GetNumResidentMips();
        const bool bNonDefault=!bDefault && Texture->GetResource()!=nullptr &&
            PlatformX>32 && PlatformY>32 && Available>0;
        const bool bResident=bNonDefault && !bVirtual && Resident>0 && Resident<=Available;
        Witness.NonDefault+=int32(bNonDefault);
        Witness.Resident+=int32(bResident);
        const int32 Shift=FMath::Clamp(Available-Resident,0,30);
        // Estimate based on mip chain only. Not a GPU readback, not an assertion
        // of full-res residency or adequate projected texel density on screen.
        const int32 ResidentX=bResident?FMath::Max(1,PlatformX>>Shift):0;
        const int32 ResidentY=bResident?FMath::Max(1,PlatformY>>Shift):0;
        if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_TEXTURE scene=%s parameter=%s bound=1 source=%dx%d expected=%d source_exact=%d default=%d resource=%d virtual=%d platform=%dx%d available_mips=%d resident_mips=%d resident_extent_estimate=%dx%d asset=%s"),
            Scene,Parameter,Imported.X,Imported.Y,ExpectedSource,int32(bSourceExact),int32(bDefault),
            int32(Texture->GetResource()!=nullptr),int32(bVirtual),PlatformX,PlatformY,Available,Resident,
            ResidentX,ResidentY,*Texture->GetPathName());
    };
    if (bTrial)
    {
        for (const TCHAR* Layer:{TEXT("Soil"),TEXT("Moss"),TEXT("Leaf"),TEXT("Needle"),TEXT("Rock")})
        {
            const int32 Size=(FCString::Strcmp(Layer,TEXT("Soil"))==0 || (FCString::Strcmp(Layer,TEXT("Rock"))==0&&!bTileableRock))?4096:2048;
            for (const TCHAR* Map:{TEXT("Base"),TEXT("Normal"),TEXT("ORH")})
            {
                const FString Parameter=(bEcology&&FCString::Strcmp(Layer,TEXT("Moss"))==0?FString(TEXT("MossLitter")):FString(Layer))+Map;
                Record(*Parameter,Size);
            }
        }
        if(bEcology)for(const TCHAR* Parameter:{TEXT("GreenMossBase"),TEXT("GreenMossNormal"),TEXT("GreenMossORH")})Record(Parameter,2048);
        if(bSpringCover)for(const TCHAR* Parameter:{TEXT("SpringCoverBase"),TEXT("SpringCoverNormal"),TEXT("SpringCoverORH")})Record(Parameter,2048);
        if(bMeadowSurface)for(const TCHAR* Parameter:{TEXT("MeadowBase"),TEXT("MeadowNormal"),TEXT("MeadowORH")})Record(Parameter,2048);
    }
    else
    {
        for (const TCHAR* Parameter:{TEXT("BaseColorTexture"),TEXT("NormalTexture"),TEXT("MetallicRoughnessTexture"),TEXT("OcclusionTexture")})
            Record(Parameter,4096);
    }
    if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_GROUND_TEXTURES scene=%s trial=%d bindings=%d source_exact=%d non_default=%d resident=%d unexpected_virtual=%d ready=%d"),
        Scene,int32(bTrial),Witness.Bindings,Witness.SourceExact,Witness.NonDefault,Witness.Resident,
        int32(Witness.bUnexpectedVirtual),int32(Witness.Ready()));
    return Witness;
}
}
