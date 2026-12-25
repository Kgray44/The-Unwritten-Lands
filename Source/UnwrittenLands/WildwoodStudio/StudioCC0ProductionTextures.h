#pragma once
#include "StudioCC0TrialCatalog.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"

namespace WildwoodStudio
{
// Private full-palette material resource witness for the streamed production
// experiment. Actual placed source and contact receipts are separate.
struct FStudioCC0ProductionTextures
{
    TMap<FString,TStrongObjectPtr<UTexture2D>> Textures;
    TMap<FString,TStrongObjectPtr<UMaterialInterface>> Materials;
    mutable double LastRequest=0.;
    bool Active=false;
    void End()
    {
        for(auto& Row:Textures)if(auto* T=Row.Value.Get())T->SetForceMipLevelsToBeResident(0.f);
        Textures.Empty();Materials.Empty();LastRequest=0.;Active=false;
    }
    bool Begin(bool Enabled)
    {
        if(!Enabled)return true;
        Active=true;
        for(const auto& Spec:CC0TrialSources)
        {
            if(!Materials.Contains(Spec.Material)){
                auto* M=LoadObject<UMaterialInterface>(nullptr,Spec.Material);
                if(!M||M->GetPathName()!=Spec.Material){End();return false;}
                Materials.Add(Spec.Material,TStrongObjectPtr<UMaterialInterface>(M));
            }
            for(const TCHAR* Name:{TEXT("T_Diffuse"),TEXT("T_Normal"),TEXT("T_ARM"),TEXT("T_Alpha")}){
                if(!Spec.Living&&FCString::Strcmp(Name,TEXT("T_Alpha"))==0)continue;
                const FString Path=FString::Printf(TEXT("/Game/Foundry/StudioCC0/%s/Textures/%s.%s"),Spec.Id,Name,Name);
                if(Textures.Contains(Path))continue;
                auto* T=LoadObject<UTexture2D>(nullptr,*Path);
                if(!T||T->GetPathName()!=Path||T->GetImportedSize()!=FIntPoint(2048,2048)){End();return false;}
                Textures.Add(Path,TStrongObjectPtr<UTexture2D>(T));
            }
        }
        if(Materials.Num()!=6||Textures.Num()!=22){End();return false;}
        return true;
    }
    bool Ready(const FString& Stage,bool Log)const
    {
        if(!Active)return true;
        const double Now=FPlatformTime::Seconds();
        // Only the exact transferred private texture set, for the bounded
        // diagnostic owner's lifetime; never change the global texture pool.
        if(LastRequest==0.||Now-LastRequest>20.){
            for(const auto& Row:Textures)if(auto* T=Row.Value.Get())T->SetForceMipLevelsToBeResident(45.f);
            LastRequest=Now;
        }
        TSet<FString> Bound;
        for(const auto& Row:Materials)if(auto* M=Row.Value.Get()){
            TArray<UTexture*> Used;M->GetUsedTextures(Used);
            for(auto* T:Used)if(T)Bound.Add(T->GetPathName());
        }
        int32 ReadyCount=0;
        for(const auto& Row:Textures)if(auto* T=Row.Value.Get()){
            bool Default=false;
#if WITH_EDITOR
            Default=T->IsDefaultTexture();
#endif
            const bool Good=Bound.Contains(Row.Key)&&!Default&&T->GetResource()&&!T->IsCurrentlyVirtualTextured()&&T->GetImportedSize()==FIntPoint(2048,2048)&&
                T->GetSizeX()==2048&&T->GetSizeY()==2048&&T->GetNumMips()>0&&T->GetNumResidentMips()==T->GetNumMips();
            ReadyCount+=int32(Good);
            if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_PRODUCTION_TEXTURE stage=%s path=%s bound=%d default=%d platform=%dx%d resident=%d available=%d ready=%d"),
                *Stage,*Row.Key,int32(Bound.Contains(Row.Key)),int32(Default),T->GetSizeX(),T->GetSizeY(),T->GetNumResidentMips(),T->GetNumMips(),int32(Good));
        }
        const bool All=Materials.Num()==6&&Textures.Num()==22&&ReadyCount==Textures.Num();
        if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_CC0_PRODUCTION_TEXTURES stage=%s materials=%d source=%d ready=%d full_2k=%d"),*Stage,Materials.Num(),Textures.Num(),ReadyCount,int32(All));
        return All;
    }
};
}
