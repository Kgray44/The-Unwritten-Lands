#pragma once
#include "GameFramework/Actor.h"
#include "Sight.h"
#include "ProtectedWalk.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "SceneView.h"
#include "../Engineering/Millwright.h"
#include "Components/BoxComponent.h"

// Optional native fixture leaf. Core supplies a fresh, private actor rooted
// on the accepted Homestead datum, +X across the bank. No auto-spawn,
// player input binding, terrain editing, content import or save writer.
namespace Echoes
{
struct FMillFixture
{
    struct FTarget
    {
        TWeakObjectPtr<UBoxComponent> Box;
        Trace Part;
    };
    TWeakObjectPtr<USceneComponent> Datum;
    TWeakObjectPtr<UProceduralMeshComponent> Building;
    TArray<FTarget> Evidence;
    Site Mounted{};
    TArray<TWeakObjectPtr<USceneComponent>> Parts;
    TWeakObjectPtr<UProceduralMeshComponent> Runner, Sluice;
    FVector GateClosed=FVector::ZeroVector;
    static FVector Cm(Point P) {return FVector(P.X,P.Y,P.Z)*100.;}

    static FLinearColor Surface(Finish F)
    {
        switch (F)
        {
        case Finish::Lichen: return {.145f,.174f,.081f,.94f};
        case Finish::Splash: return {.066f,.077f,.064f,.27f};
        case Finish::EndGrain: return {.22f,.118f,.058f,.84f};
        case Finish::Split: return {.18f,.126f,.075f,.93f};
        case Finish::Oak: return Ingenuity::Millwright::Oak;
        case Finish::Iron: return Ingenuity::Millwright::Gunmetal;
        case Finish::Paper: return {.67f,.51f,.28f,.91f};
        default: return {.24f,.215f,.175f,.89f};
        }
    }

    void Unmount()
    {
        for (const auto& P : Parts) if (P.IsValid()) P->DestroyComponent();
        Parts.Reset(); Runner.Reset(); Sluice.Reset();
        Evidence.Reset(); Datum.Reset(); Building.Reset(); Mounted={};
    }

    // The owner checks the whole proposal against current protected strips,
    // supports, occupancy, collision and existing components before mounting.
    // Actor teardown also destroys these transient fixture children.
    template<class Admission>
    bool Mount(USceneComponent* Root,UMaterialInterface* FieldFinish,const Site& Pin,
               const Visit& View,std::span<const Strip> Historical,std::span<const Strip> Current,
               Admission&& Admit)
    {
        if (!IsInGameThread() || !IsValid(Root) || !Root->IsRegistered() ||
            !IsValid(Root->GetOwner()) || !IsValid(FieldFinish) || !Parts.IsEmpty() ||
            !Root->GetComponentScale().Equals(FVector::OneVector) || Pin.Path.size()!=37 ||
            Pin.Approach.empty() || !Pin.Past.Valid() || View.World!=Pin.Past.Bay.World ||
            View.Site!=Pin.Past.Bay.Site || View.DriveAssembly!=Pin.Past.Machinery) return false;
        const Room R=Interior(Pin,View);
        if (!PreservesWalks(Pin,R,Historical,Current) || !Admit(Pin,View,R)) return false;
        using namespace Ingenuity::Millwright;
        FJoinery House, Wheel, Gate;
        auto Solid=[&](FVector Centre,FVector Size,Trace Part=Trace{})
        {
            auto* Box=NewObject<UBoxComponent>(Root->GetOwner(),NAME_None,RF_Transient);
            Box->SetupAttachment(Root);
            Box->InitBoxExtent(Size*.5);
            Box->SetRelativeLocation(Centre);
            Box->SetCanEverAffectNavigation(false);
            Box->SetGenerateOverlapEvents(false);
            Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->RegisterComponent();
            Parts.Add(Box);
            if (Subject(Part)) Evidence.Add(FTarget{Box,Part});
        };
        for (const auto& M : R.Pieces)
        {
            const auto P=Cm(M.Centre), Extent=Cm(M.Size);
            const FVector Z(0.,0.,Extent.Z*.5);
            if (M.Solid) Solid(P,Extent,M.Part);
            if (M.Part==Trace::Gear || M.Part==Trace::Stones || M.Part==Trace::Coupling) continue;
            House.Rail(P-Z,P+Z,Extent.X,Extent.Y,Surface(M.Skin));
        }
        const auto Axle=Cm(R.Axle);
        // A dark band under the wheel, pegged spokes and sixteen worn floats.
        const auto Wet=Surface(Finish::Splash);
        for (double X : {-26.,26.})
        {
            Wheel.Rim({X,0.,0.},96.,109.,8.,Heart,64);
            Wheel.Rim({X,0.,0.},107.,110.,9.,Gunmetal,64);
            for (int I=0;I<8;++I)
            {
                const FVector D=FRotator(0.,0.,45.*I).RotateVector(FVector::UpVector);
                const FVector Hub(X,0.,0.);
                Wheel.Rail(Hub+D*10.,Hub+D*100.,7.,10.,Grain(Oak,I));
                Wheel.Rim(Hub+D*101.,.5,2.7,11.,Bronze,10);
            }
        }
        for (int I=0;I<16;++I)
        {
            const auto Rot=FRotator(0.,0.,22.5*I);
            Wheel.Rail(Rot.RotateVector({-33.,0.,115.}),Rot.RotateVector({33.,0.,115.}),
                27.,10.,Rot.RotateVector(FVector::UpVector).Z<-.7 ? Wet : Grain(Heart,I),
                Rot.RotateVector(FVector::RightVector));
        }
        Wheel.Rim({},7.,19.,75.,Oak);
        Wheel.Rail({-55.,0.,0.},{62.,0.,0.},15.,15.,Heart);
        Wheel.Rim({36.,0.,0.},8.,20.,5.,Gunmetal);
        Solid(Axle,{76.,245.,245.},Trace::Wheel);
        // Outboard trestle and sluice. The collision guard covers the full
        // gate travel. No suggestion the player can stand under the blade.
        for (double Side : {-1.,1.})
        {
            const double X=Axle.X+Side*52.;
            const unsigned I=Side<0. ? 0u : 1u;
            const double Foot=(Pin.Bed[I]-Pin.Floor.Z)*100.-12.;
            const double Toe=(Pin.Bed[I+2]-Pin.Floor.Z)*100.-12.;
            House.Rail({X,187.,Toe},{X,187.,Axle.Z+56.},16.,16.,Wet);
            House.Rail({X,0.,Foot},{X,0.,Axle.Z-9.},18.,21.,Wet);
            House.Rim({X,0.,Axle.Z},9.,16.,17.,Gunmetal);
            Solid({X,0.,(Foot+Axle.Z)*.5},{18.,21.,Axle.Z-Foot});
        }
        House.Rail({Axle.X-60.,187.,Axle.Z+59.},{Axle.X+60.,187.,Axle.Z+59.},13.,14.,Oak);
        GateClosed=Cm(R.Gate);
        for (int I=-2;I<=2;++I)
            Gate.Rail({17.*I,0.,-56.},{17.*I,0.,56.},16.7,8.,Grain(Heart,I));
        for (double Z : {-33.,33.}) Gate.Rail({-42.,5.,Z},{42.,5.,Z},5.,7.,Gunmetal);
        Solid(GateClosed+FVector(0.,0.,28.),{120.,22.,169.});
        House.Rim({46.,0.,Axle.Z},6.,31.,16.,Heart);
        for (int Tooth=0;Tooth<20;++Tooth)
        {
            const auto D=FRotator(0.,0.,18.*Tooth).RotateVector(FVector::UpVector);
            const FVector Centre(46.,0.,Axle.Z);
            House.Rail(Centre+D*29.,Centre+D*35.,14.,4.,Oak);
        }
        House.Rim({97.,-106.,22.},6.,44.,44.,Surface(Finish::Fieldstone),48,FVector::UpVector);
        if (R.Sleeve) House.Rim(Cm(R.Coupling),8.,13.,38.,Bronze);
        else for (double X : {88.,124.}) House.Rim({X,0.,Axle.Z},8.,12.,6.,Gunmetal);
        Building=House.FinishOn(Root,FieldFinish); Parts.Add(Building.Get());
        Runner=Wheel.FinishOn(Root,FieldFinish); Parts.Add(Runner.Get());
        Sluice=Gate.FinishOn(Root,FieldFinish); Parts.Add(Sluice.Get());
        for (const auto& P : Parts)
            if (!P.IsValid() || !P->IsRegistered()) {Unmount();return false;}
        Runner->SetRelativeLocation(Axle);
        Sluice->SetRelativeLocation(GateClosed);
        Mounted=Pin;
        Datum=Root;
        return true;
    }

    // Core calls only during an admitted, ordinary local walk. A guest
    // requires its own verified host route. Never accept a client hit.
    std::optional<Trace> ObserveFrom(const Site& Pin,APlayerController& PC) const
    {
        if (!IsInGameThread() || !PC.HasAuthority() || !PC.IsLocalController() ||
            !Datum.IsValid() || !Datum->IsRegistered() || !Datum->GetComponentScale().Equals(FVector::OneVector) ||
            !IsValid(Datum->GetOwner()) || Datum->GetOwner()->IsHidden() || Pin!=Mounted) return {};
        auto* World=PC.GetWorld();
        APawn* Walker=PC.GetPawn();
        auto* Local=PC.GetLocalPlayer();
        if (!World || Datum->GetWorld()!=World || !IsValid(Walker) || PC.GetViewTarget()!=Walker ||
            !Local || !Local->ViewportClient || !Local->ViewportClient->Viewport) return {};
        for (const auto& P : Parts)
            if (!P.IsValid() || !P->IsRegistered() || P->GetAttachParent()!=Datum.Get()) return {};
        if (!Building.IsValid() || !Runner.IsValid() || !Building->IsVisible() || !Runner->IsVisible() ||
            Building->bHiddenInGame || Runner->bHiddenInGame || Building->bOwnerNoSee || Runner->bOwnerNoSee ||
            Building->bOnlyOwnerSee || Runner->bOnlyOwnerSee) return {};
        FSceneViewProjectionData Data;
        if (!Local->GetProjectionData(Local->ViewportClient->Viewport,Data) || !Data.IsValidViewRectangle()) return {};
        FVector Eye;
        FRotator Facing;
        PC.GetPlayerViewPoint(Eye,Facing);
        if (!Data.ViewOrigin.Equals(Eye,.1)) return {};
        const auto& Rect=Data.GetConstrainedViewRect();
        const FTransform Anchor=Datum->GetComponentTransform();
        const auto Metres=[](FVector V){return Point{V.X*.01,V.Y*.01,V.Z*.01};};
        const auto Direction=Anchor.InverseTransformVectorNoScale(Facing.Vector());
        const Perspective View{Metres(Anchor.InverseTransformPosition(Eye)),{Direction.X,Direction.Y,Direction.Z},
                               Metres(Anchor.InverseTransformPosition(Walker->GetActorLocation()))};
        FCollisionQueryParams Params(SCENE_QUERY_STAT(EchoesMillSight),false,Walker);
        return Recognize(Metres(Runner->GetRelativeLocation()),View,[&](Trace Part,Point Sample)
        {
            const auto End=Anchor.TransformPosition(Cm(Sample));
            FVector2D Pixel;
            if (!PC.ProjectWorldLocationToScreen(End,Pixel,false) || Pixel.X<Rect.Min.X || Pixel.Y<Rect.Min.Y ||
                Pixel.X>=Rect.Max.X || Pixel.Y>=Rect.Max.Y) return false;
            FHitResult Hit;
            // Continue one centimetre through the surface at the endpoint.
            if (!World->LineTraceSingleByChannel(Hit,Eye,End+(End-Eye).GetSafeNormal(),ECC_Visibility,Params) ||
                Hit.bStartPenetrating) return false;
            for (const auto& T : Evidence)
                if (T.Part==Part && T.Box.IsValid() && Hit.GetComponent()==T.Box.Get())
                {
                    const auto Offset=T.Box->GetComponentTransform().InverseTransformPosition(End).GetAbs();
                    const auto Limit=T.Box->GetUnscaledBoxExtent()+FVector(.01);
                    return Offset.X<=Limit.X && Offset.Y<=Limit.Y && Offset.Z<=Limit.Z;
                }
            return false;
        });
    }

    // Use the shared focus owner and remapped Use/Back glyphs. The same
    // stationary target and text work in either camera and reduced motion.
    static FText Caption(Trace Part,const Visit& View,Isolation State)
    {
        switch (Part)
        {
        case Trace::FirstSpan:
            return View.Beam.State==Origin::Installed ?
                NSLOCTEXT("Echoes","NewBeam","A new beam rests on the old stone.") :
                NSLOCTEXT("Echoes","Beam","Inspect the empty beam seats");
        case Trace::SecondSpan:
            return NSLOCTEXT("Echoes","Broken","The upstream timber split along the grain.");
        case Trace::Coupling:
            if (View.Coupling.State==Origin::Installed)
                return NSLOCTEXT("Echoes","Sleeve","The marked sleeve joins both shafts.");
            if (!State.GateShut || !State.WheelSecured || !State.Unpowered)
                return NSLOCTEXT("Echoes","Isolate","Close the gate and secure the drive first.");
            return State.Fits ? NSLOCTEXT("Echoes","Offer","Inspect the coupling fit") :
                NSLOCTEXT("Echoes","Measure","Check the sleeve against the shaft.");
        case Trace::Gate: return NSLOCTEXT("Echoes","Gate","Inspect the sluice");
        case Trace::Page: return NSLOCTEXT("Echoes","Note","Read the miller's note");
        case Trace::Wheel: return NSLOCTEXT("Echoes","Wheel","Inspect the waterwheel");
        default: return FText::GetEmpty();
        }
    }

    // Only after the owner accepts ReadPage on a still-present document.
    // Historical testimony refers to the surviving crossing. No live route
    // guarantee, hidden marker, quest, discovery or change to the terrain.
    static FText LedgerPage()
    {
        return NSLOCTEXT("Echoes","Ledger",
            "We turned the old oak over and cut fresh seats along the sound edge. "
            "The cart came over the stone bridge at dusk. I left its last load by the saw.");
    }

    // Absolute owner readback only, no local ticking or synthetic spin.
    bool Present(double ShaftRadians,double GateFraction)
    {
        if (!IsInGameThread() || !Runner.IsValid() || !Sluice.IsValid() ||
            !FMath::IsFinite(ShaftRadians) || !(GateFraction>=0. && GateFraction<=1.)) return false;
        Runner->SetRelativeRotation(FRotator(0.,0.,FMath::RadiansToDegrees(FMath::Fmod(ShaftRadians,2.*UE_DOUBLE_PI))));
        Sluice->SetRelativeLocation(GateClosed+FVector(0.,0.,56.*GateFraction));
        return true;
    }
};
}
