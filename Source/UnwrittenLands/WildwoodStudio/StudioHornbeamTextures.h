#pragma once
#include "HornbeamTrialSources.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StrongObjectPtr.h"
#include "HAL/PlatformTime.h"

namespace WildwoodStudio
{
// Exact private source texture readiness for a reviewed candidate only.
// No global pool change, no force residency outside this isolated trial.
struct FStudioHornbeamTextures
{
    TMap<FString,TStrongObjectPtr<UMaterialInterface>> Materials;
    mutable TMap<FString,TStrongObjectPtr<UTexture2D>> Textures;
    TSet<FString> RequiredPivotTextures;
    mutable double LastRequest=0.;
    unsigned Mask=0;
    void End()
    {
        for(auto& Pair:Textures)if(auto* T=Pair.Value.Get())T->SetForceMipLevelsToBeResident(0.f);
        Textures.Empty();Materials.Empty();RequiredPivotTextures.Empty();Mask=0;LastRequest=0.;
    }
    bool Begin(unsigned Admitted)
    {
        if(!Admitted)return true;
        if(Admitted&~7u)return false;
        Mask=Admitted;
        for(unsigned V=0;V<UE_ARRAY_COUNT(ForestArt::HornbeamTrial::Candidates);++V)
        {
            if(!(Mask&(1u<<V)))continue;
            const auto& S=ForestArt::HornbeamTrial::Candidates[V];
            for(int32 I=0;I<S.MaterialCount;++I){
                const FString Path=S.Materials[I];auto* M=LoadObject<UMaterialInterface>(nullptr,*Path);
                if(!M||M->GetPathName()!=Path){End();return false;}
                if(!Materials.Contains(Path))Materials.Add(Path,TStrongObjectPtr<UMaterialInterface>(M));
            }
            for(const TCHAR* Package:S.PivotTextures){const FString P=Package;FString Name;
                if(!P.Split(TEXT("/"),nullptr,&Name,ESearchCase::CaseSensitive,ESearchDir::FromEnd)){End();return false;}
                RequiredPivotTextures.Add(P+TEXT(".")+Name);}
        }
        if(Materials.IsEmpty()||RequiredPivotTextures.IsEmpty()){End();return false;}return true;
    }
    bool Ready(const FString& Stage,bool Log)const
    {
        if(!Mask)return true;
        TSet<FString> Bound;
        for(const auto& Pair:Materials)if(auto* M=Pair.Value.Get()){
            TArray<UTexture*> Used;M->GetUsedTextures(Used);
            for(auto* Item:Used)if(auto* T=Cast<UTexture2D>(Item)){
                const FString Path=T->GetPathName();Bound.Add(Path);
                if(!Textures.Contains(Path)){
                    if(Textures.Num()>=96)return false;
                    Textures.Add(Path,TStrongObjectPtr<UTexture2D>(T));
                    T->SetForceMipLevelsToBeResident(45.f);
                }
            }
        }
        bool AllPivot=true;
        for(const FString& P:RequiredPivotTextures)AllPivot&=Bound.Contains(P);
        const double Now=FPlatformTime::Seconds();
        if(LastRequest==0.||Now-LastRequest>20.){
            for(const auto& Pair:Textures)if(auto* T=Pair.Value.Get())T->SetForceMipLevelsToBeResident(45.f);
            LastRequest=Now;
        }
        int32 Good=0;
        for(const auto& Pair:Textures)if(auto* T=Pair.Value.Get()){
            bool Default=false,Compiling=false;
#if WITH_EDITOR
            Default=T->IsDefaultTexture();Compiling=T->IsCompiling();
#endif
            const bool Ready=Bound.Contains(Pair.Key)&&T->GetResource()!=nullptr&&!Default&&!Compiling&&T->GetNumResidentMips()>0&&T->IsFullyStreamedIn();
            Good+=int32(Ready);
            if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_HORNBEAM_TEXTURE stage=%s path=%s bound=%d resident=%d total=%d ready=%d"),*Stage,*Pair.Key,int32(Bound.Contains(Pair.Key)),T->GetNumResidentMips(),T->GetNumMips(),int32(Ready));
        }
        const bool All=AllPivot&&!Textures.IsEmpty()&&Textures.Num()==Good;
        if(Log)UE_LOG(LogTemp,Display,TEXT("STUDIO_HORNBEAM_TEXTURES stage=%s mask=%u source=%d ready=%d pivot_bound=%d all=%d"),*Stage,Mask,Textures.Num(),Good,int32(AllPivot),int32(All));
        return All;
    }
};
}
