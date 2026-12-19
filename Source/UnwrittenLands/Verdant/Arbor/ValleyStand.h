#pragma once

#include "../Contracts.h"
#include "StandMeshes.h"

namespace Verdant::Arbor::Stand
{
// Resolve once per distinct form. Asset lookup has no load, spawn, proxy or
// distribution side effects. Missing or unready packages stay on Core's fallback.
inline TOptional<FAsset> Asset(uint32 Code)
{
    const Profile* P=Find(Code);
    const MeshRecord* Row=MeshFor(Code);
    if (!P || !Row) return {};
    FAsset A;
    A.Species=FName(UTF8_TO_TCHAR(P->Species));
    A.Variant=FName(UTF8_TO_TCHAR(P->Variant));
    A.Stage=FName(UTF8_TO_TCHAR(P->Stage));
    A.Revision=Row->Revision;
    A.WindProfile=FName(UTF8_TO_TCHAR(Row->WindProfile));
    A.LicenseRecord=FName(UTF8_TO_TCHAR(Row->Licence));
    const auto Object=[P](const TCHAR* Prefix,const char* Stem)
    {
        const FString Name=FString::Printf(TEXT("%s_%s_%s"),Prefix,UTF8_TO_TCHAR(Stem),UTF8_TO_TCHAR(P->Variant));
        return FSoftObjectPath(FString::Printf(TEXT("/Game/UnwrittenLands/Verdant/Arbor/%s.%s"),*Name,*Name));
    };
    A.Mesh=Object(TEXT("SM"),Row->MeshStem);
    A.Material=Object(TEXT("MI"),Row->MaterialStem);
    A.AnchorCm=FVector::ZeroVector;
    const auto Corner=[](const int* V){ return FVector(V[0],V[1],V[2]); };
    A.BoundsCm=FBox(Corner(Row->MinCm),Corner(Row->MaxCm));
    if (P->Intent==Collision::ExistingProxy)
    {
        A.Intent=EIntent::ExistingProxy;
        A.Fallback=FSoftObjectPath(TEXT("/Game/UnwrittenLands/Environment/SM_FirNanite.SM_FirNanite"));
    }
    else
    {
        A.Intent=P->Intent==Collision::Decorative ? EIntent::Decorative : EIntent::RequiresAuthority;
        const TCHAR* Stock=P->Class==Age::Sapling ? TEXT("Sapling") :
            P->Class==Age::Fallen ? TEXT("Deadfall") : TEXT("Alder");
        A.Fallback=FSoftObjectPath(FString::Printf(TEXT("/Game/UnwrittenLands/Landscape/SM_%s.SM_%s"),Stock,Stock));
    }
    return A;
}

// Construct once per rendering group, not per candidate. Bind the descriptor
// to the key here so callers cannot pair another path or pivot with that key.
// Core owns carved heights and proxy transforms in the same island frame.
class FStandGroup
{
    const Profile* Form;
    TOptional<FAsset> Description;
public:
    explicit FStandGroup(uint32 Code) : Form(Find(Code)), Description(Asset(Code)) {}
    const FAsset* Descriptor() const { return Description ? &Description.GetValue() : nullptr; }
    bool Matches(const FCandidate& C,const FSite& Site,const FTransform* ProxyIslandCm) const
    {
        const FAsset* A=Descriptor();
        if (!Form || !A || Form->Intent==Collision::RequiresAuthority || !A->Material.IsValid() ||
            C.Species!=A->Species || C.Variant!=A->Variant || C.AssetRevision!=A->Revision ||
            !C.IslandCm.IsValid()) return false;
        const FVector Scale=C.IslandCm.GetScale3D();
        if (Scale.X<Form->MinScale-1.e-6 || Scale.X>Form->MaxScale+1.e-6 ||
            !Scale.Equals(FVector(Scale.X),1.e-6) ||
            !C.IslandCm.GetRotation().GetUpVector().Equals(FVector::UpVector,1.e-6)) return false;
        if (Form->Intent==Collision::Decorative)
            return !ProxyIslandCm && EligibleDecoration(C,Site,*A);
        return ProxyIslandCm && ProxyIslandCm->IsValid() && ProxyIslandCm->Equals(C.IslandCm,1.e-5) &&
            A->Intent==EIntent::ExistingProxy && A->BoundsCm.IsValid && A->Mesh.IsValid() && A->Fallback.IsValid() &&
            C.RegionKey==Site.RegionKey && C.RegionKey.World.IsValid() && Site.Water.World==C.RegionKey.World &&
            Site.Water.Body==Confluence::EBody::Dry && C.Stage && C.RuleRevision && !C.Exclusions &&
            C.RadiusM>0. && std::isfinite(C.RadiusM) && C.Suitability>0. && C.Suitability<=1. &&
            C.IslandCm.TransformPosition(A->AnchorCm).Equals(Site.LocalM*100.,1.);
    }
};
}
