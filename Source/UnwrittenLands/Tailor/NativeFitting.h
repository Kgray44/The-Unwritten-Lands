#pragma once

#include "Return.h"
#include "../Identity/CreatorFitting.h"
#include "../Character/ExplorerTunicPattern.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/StrongObjectPtr.h"

namespace Tailor
{
inline FLinearColor DyeColor(std::uint32_t Rgb)
{
    return FLinearColor::FromSRGBColor(FColor(uint8(Rgb>>16),uint8(Rgb>>8),uint8(Rgb)));
}

// Borrow the same posed character and shoulder frame as Embodiment. No
// reference-pose fallback if a contact is missing during travel. The two
// proposed strap routes and wing clearance still come from equipment.
inline Advice PosedFit(USkeletalMeshComponent& BodyMesh,const FTransform& Shoulder,
    const ExplorerDrape::Frame& Pose,const Body& Measurements,GearContact Contact,
    const Identity::FLook& Look,const Pattern& CutToFit,const Fabric& Stock)
{
    ExplorerDrape::Tunic Surface;
    Surface.Clear();
    if (!IsInGameThread() || !ExplorerTunicPattern::Fit(Surface,BodyMesh,Shoulder))
        return Advice::MissingContact;
    Surface.Finish();
    Contact.Shirt=&Surface;
    Contact.Arms={Pose.Sleeves[0],Pose.Sleeves[2]};
    return CheckFit(CutToFit,Stock,Measurements,Look.Id,Contact);
}

// Local material overlay on the actual leader-pose garment. Leave Identity's
// draft and Embodiment's moisture updates on their original MID. Restore
// only our own override, never a replacement installed during possession.
class FClothView
{
    TWeakObjectPtr<USkeletalMeshComponent> Layer;
    TStrongObjectPtr<UMaterialInstanceDynamic> Previous;
    TWeakObjectPtr<UMaterialInstanceDynamic> Trial;
public:
    FClothView()=default;
    FClothView(const FClothView&)=delete;
    FClothView& operator=(const FClothView&)=delete;
    ~FClothView() { Release(); }

    void Release()
    {
        if (auto* Mesh=Layer.Get(); Mesh && Trial.IsValid() && Mesh->GetMaterial(0)==Trial.Get())
            Mesh->SetMaterial(0,Previous.Get());
        Trial.Reset();
        Layer.Reset();
        Previous.Reset();
    }

    bool Show(UExplorerWardrobe& Wardrobe,const Identity::FLook& Look,std::uint32_t Rgb)
    {
        auto* Mesh=Wardrobe.Tunic.Get();
        if (!IsInGameThread() || !Look.Pack() || !(Identity::V1::Coverage(Look.Id)&1) ||
            !IsValid(Mesh) || !Mesh->IsRegistered() || !Mesh->IsVisible() || Rgb>0xffffff)
        {
            Release();
            return false;
        }
        if (Layer.IsValid() && (Layer.Get()!=Mesh || Mesh->GetMaterial(0)!=Trial.Get()))
        {
            Release();
            return false;
        }
        if (!Trial.IsValid())
        {
            auto* Original=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
            FLinearColor Check;
            if (!Original || !Original->Parent ||
                !Original->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Russet")),Check)) return false;
            auto* Copy=UMaterialInstanceDynamic::Create(Original->Parent.Get(),Mesh);
            if (!Copy) return false;
            Copy->CopyParameterOverrides(Original);
            Previous.Reset(Original);
            Layer=Mesh;
            Trial=Copy;
            Mesh->SetMaterial(0,Copy);
        }
        Trial->SetVectorParameterValue(TEXT("Russet"),DyeColor(Rgb));
        return true;
    }

    bool Inspect(Identity::FCreatorFitting& Fitting,ACharacter& Player,const TryOn& Draft)
    {
        if (!Draft.Open || Draft.Original) { Release(); return true; }
        auto* Wardrobe=Player.FindComponentByClass<UExplorerWardrobe>();
        Identity::FCreatorState State;
        if (!Player.IsLocallyControlled() || !Wardrobe || Draft.Choice.Shape.Product!=Use::Jacket ||
            Fitting.Read(State)!=Identity::ECreatorResult::Ok)
        {
            Release();
            return false;
        }
        return Show(*Wardrobe,State.Draft,Draft.Choice.Color.Rgb);
    }
};

// The authoritative worn-item lookup must precede this read. Reuse the
// exact garment for normal movement, both cameras, and restored outfits.
// Call Release on unequip, travel or removal of the binding.
inline bool Dress(FClothView& View,UExplorerWardrobe& Wardrobe,const Identity::FLook& Look,
    const Tag& Labelled,Ref Worn,Advice Fit)
{
    if (Worn!=Labelled.Made || !Quartermaster::ValidRef(Worn) || Fit!=Advice::Ready ||
        Labelled.Shape.Product!=Use::Jacket)
    {
        View.Release();
        return false;
    }
    return View.Show(Wardrobe,Look,Labelled.Rgb);
}
}
