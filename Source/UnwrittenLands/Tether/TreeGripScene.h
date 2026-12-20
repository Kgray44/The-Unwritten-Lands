#pragma once

#include "TreeGripView.h"
#include "TreeBark.h"
#include "WildHoldScene.h"
#include "../Verdant/Biosphere/YokeMount.h"
#include "Engine/OverlapResult.h"

namespace Tether::TreeGrip
{
using WildHold::FWitness;
namespace Forest=Verdant::Biosphere::Woodland::Yoke;
struct Permit
{
    L::End Anchor{};
    Timber Wood{};
    Bark Surface{};
    Sleeve Belt{};
    bool operator==(const Permit&) const=default;
};
// Owner checks the operator, attachment record, signed mature tree,
// material, root, dry approach, occupancy and current world. No fallback.
using FApprove=TFunction<bool(APawn&,const FWitness&,const Forest::Observation&,const Head&,Permit&)>;
using FCharge=TFunction<bool(APawn&,const L::Key&,const Head&,double)>;
// Read the host's CURRENT display lifetime. Never choose an edition from
// the hit mesh. Absence of a reader permits only the original art.
using FEdition=TFunction<std::optional<Forest::Edition>(AIsland&,const FWitness&)>;
enum class EGrip { Folded, Closing, Locked, Opening, Refused };

inline bool Mature(unsigned Code)
{
    // The damaged mature spruce (103) cannot carry this attachment.
    return Code==102 || Code==202 || Code==203 || Code==302;
}

inline Capacity Survey(APawn& Pawn,const FWitness& W,const R::Report& Kit,
                       const Head& Tool,const Timber& Wood,const Bark& Surface,const Sleeve& Belt,
                       TArray<FOverlapResult>& Hits)
{
    if (W.Kind!=WildHold::ESurface::Stem || !W.Group.IsValid() ||
        !Mature(W.Form) || W.Stem!=Wood.Feature || !Wood.Allowed ||
        FMath::Abs(W.Normal.Z)>.0001 ||
        !W.Pose.GetUnitAxis(EAxis::Z).Equals(FVector::UpVector,.0001)) return {};
    const double Height=W.Local.Z*W.Pose.GetScale3D().Z;
    const double Radius=W.RadiusCm;
    if (Radius<MinRadius || Radius>MaxRadius || Height<HalfHeight+3. ||
        FMath::Abs(Height-W.CentreHeightCm)+HalfHeight+3.>=W.HalfShaftCm) return {};
    const FQuat Turn=(-W.Normal).ToOrientationQuat();
    const FTransform Frame(Turn,W.Impact);
    auto* World=Pawn.GetWorld();
    if (!IsValid(World)) return {};
    FCollisionQueryParams Q(SCENE_QUERY_STAT(TetherYoke),false);
    Q.bFindInitialOverlaps=true;
    // The moving head is non-colliding. Keep the pawn and original tree
    // in all tests. Reserve the full path, not just the end pose.
    const auto Free=[&](FVector Centre,FVector Half)
    {
        return !World->OverlapBlockingTestByChannel(Frame.TransformPosition(Centre),Turn,
            ECC_Pawn,FCollisionShape::MakeBox(Half),Q);
    };
    const double Width=Radius+Belt.Opening();
    if (Belt.Fits())
    {
        // Include the entire boot sweep, through expansion and retraction.
        // Only the selected body can occupy the centre of the open yoke.
        const FVector Mid=Frame.TransformPosition({(Radius-Back)*.5,0.,0.});
        const auto Box=FCollisionShape::MakeBox(FVector((Radius+Back)*.5+1.65,Width+1.1,HalfHeight+1.8));
        // Retain storage only. Every check must query all current blockers.
        Hits.Reset();
        if (!World->OverlapMultiByChannel(Hits,Mid,Turn,ECC_Pawn,Box,Q)) return {};
        for (const auto& Other:Hits)
            if (Other.bBlockingHit && (Other.GetComponent()!=W.Group.Get() || Other.GetItemIndex()!=W.Item))
                return {};
    }
    else if (!Free({-Back,0.,0.},{1.1,Width+1.1,HalfHeight+1.1})) return {};
    std::array<Contact,4> Samples{};
    for (int I=0;I<4;++I)
    {
        const double S=Side(I),Z=Level(I)*HalfHeight;
        if (!Belt.Fits() && !Free({(Radius-Back)*.5,S*Width,Z},{(Radius+Back)*.5+1.1,1.4,1.1})) return {};
        const FVector From=Frame.TransformPosition({Radius,S*Width,Z});
        const FVector To=Frame.TransformPosition({Radius,S*(Radius+PadRadius-.2),Z});
        FHitResult Hit;
        if (!World->SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeSphere(float(PadRadius)),Q) ||
            !Hit.IsValidBlockingHit() || Hit.GetComponent()!=W.Group.Get() || Hit.Item!=W.Item)
            return {};
        Samples[I]={W.Stem,WildHold::ToPoint(Frame.InverseTransformPosition(Hit.ImpactPoint)),
            WildHold::ToPoint(Frame.InverseTransformVectorNoScale(Hit.ImpactNormal)),true};
    }
    // The belt conforms to a bounded visual shell. Its four load points
    // and the material pair are on the signed physical member.
    return Measure(Kit,Tool,Wood,Radius,Height,Samples,Belt.Fits() ? 0. : Surface.Slope(),Belt.Opening());
}

// One selected head per equipment grant. Host retains a shared pointer for
// input and movement checks. Closures must borrow host state weakly.
class FAttachment
{
    Head Tool;
    TArray<FOverlapResult> ClearanceHits;
    FApprove Approve;
    FCharge Charge;
    FEdition Edition;
    TWeakObjectPtr<UPrimitiveComponent> SightGroup;
    int32 SightItem=INDEX_NONE;
    FWitness FirstTree;
    std::optional<Forest::Observation> FirstStand;
    Permit Original;
    Capacity Limit{};
    FView View;
    L::Key Key{};
    Id Route=0;
    double Progress=0.;
    EGrip Status=EGrip::Folded;
    bool Installed=false,Spent=false,Selected=false;
public:
    FAttachment(Head Part,FApprove Verify,FCharge Spend,FEdition Art={})
        : Tool(Part),Approve(MoveTemp(Verify)),Charge(MoveTemp(Spend)),Edition(MoveTemp(Art)) {}
    FAttachment(const FAttachment&)=delete;
    FAttachment& operator=(const FAttachment&)=delete;
    EGrip Stage() const {return Status;}
    bool Active() const {return Installed && Selected;}
    Capacity Read() const {return Status==EGrip::Locked ? Limit : Capacity{};}
    void Sight(const FHitResult& Hit)
    {
        Status=EGrip::Folded;
        SightGroup=Hit.IsValidBlockingHit() ? Hit.GetComponent() : nullptr;
        SightItem=SightGroup.IsValid() ? Hit.Item : INDEX_NONE;
        const auto* Land=Cast<AIsland>(Hit.GetActor());
        Selected=IsValid(Land) && SightGroup.IsValid() && SightGroup.Get()==Land->WildwoodCarrier();
    }
    bool Install(const R::Report& Kit,UProceduralMeshComponent* Nose,UMaterialInterface* Finish)
    {
        if (Installed || !Approve || !Charge || !Tool.Fits(Kit) || !View.Build(Nose,Finish)) return false;
        Installed=true;
        return View.Visible(false);
    }
    void Clear()
    {
        View.Clear();
        Status=EGrip::Folded;
        Installed=false;
        Selected=false;
        Progress=0.;
        Spent=false;
        Key={};
        Route=0;
        FirstTree={};
        FirstStand.reset();
        SightGroup.Reset();
        SightItem=INDEX_NONE;
    }
    bool Resolve(APawn& Pawn,const FHitResult& Hit,const R::Report& Kit,const L::Key& Shot,
                 bool Flight,FSupport& Out)
    {
        Out={};
        const auto Fail=[&](){Status=EGrip::Refused;return false;};
        if (!Active() || !L::Detail::Valid(Shot) || !Tool.Fits(Kit)) return Fail();
        if (Flight)
        {
            if (Key==Shot || Progress>0. || !SightGroup.IsValid() || SightItem<0 ||
                Hit.GetComponent()!=SightGroup.Get() || Hit.Item!=SightItem) return Fail();
            Status=EGrip::Folded;
            Key=Shot;
            Route=0;
            Spent=false;
        }
        else if (Key!=Shot || (Status!=EGrip::Closing && Status!=EGrip::Locked)) return Fail();
        auto* Land=Cast<AIsland>(Hit.GetActor());
        FWitness Live;
        Permit Fresh;
        if (!IsValid(Land) || !WildHold::Inspect(Pawn,*Land,Hit,Live) ||
            Live.Kind!=WildHold::ESurface::Stem || !Mature(Live.Form) ||
            (!Flight && (!FirstStand || !Live.Same(FirstTree)))) return Fail();
        const auto Art=Edition ? Edition(*Land,Live) : std::optional<Forest::Edition>{Forest::Edition{}};
        if (!Art || !Art->Valid()) return Fail();
        if (Flight) FirstStand=Forest::Inspect(*Land,Live.Stem,Live.Population,Live.Item,*Art);
        const auto& Seen=FirstStand;
        if (!Seen || Seen->Address.Art!=*Art || (!Flight && !Forest::Current(*Land,*Seen)) ||
            Seen->Trunks.Get()!=Live.Group.Get() || Seen->Address.Form!=Live.Form ||
            FMath::Abs(100.*Seen->Mount.Radius-Live.RadiusCm)>.001 ||
            !Forest::Straight(Seen->Site,Seen->Mount,.01*Live.Local.Z*Seen->Site.Tree.Scale)) return Fail();
        const auto Normal=WildHold::ToPoint(Live.Pose.InverseTransformVectorNoScale(Live.Normal));
        if (!Approve(Pawn,Live,*Seen,Tool,Fresh) || !Active() ||
            !L::Detail::Valid(Fresh.Anchor) ||
            Fresh.Anchor.LocalCm!=WildHold::ToPoint(Live.Local) ||
            Fresh.Anchor.WorldCm!=WildHold::ToPoint(Live.Impact) ||
            (!Flight && Fresh!=Original)) return Fail();
        if (Fresh.Belt!=Sleeve{})
        {
            if (!Fresh.Belt.Fits() || Fresh.Surface!=Bark{} || Art->Revision ||
                Fresh.Anchor.Body!=Live.Stem || Fresh.Anchor.Component!=Live.Population ||
                Fresh.Wood.Feature!=Live.Stem) return Fail();
        }
        else if (!Fresh.Surface.Matches(Live.Stem,WildHold::ToPoint(Live.Local),Normal,Live.RadiusCm))
            return Fail();
        const Capacity Actual=Survey(Pawn,Live,Kit,Tool,Fresh.Wood,Fresh.Surface,Fresh.Belt,ClearanceHits);
        if (!Actual.Rated(Kit)) return Fail();
        if (Flight)
        {
            FirstTree=Live;
            Original=Fresh;
            Limit=Actual;
            Status=EGrip::Closing;
        }
        else if (Actual.HoldN<Limit.HoldN || Actual.CatchNs<Limit.CatchNs) return Fail();
        // Keep the measured mount through closure. Public InspectSeat
        // and ClaimLine are gated on Locked, never this provisional value.
        Out={Fresh.Anchor.Body,Fresh.Anchor.Component,Fresh.Anchor.Generation,Live.Local,Live.Impact,Limit.HoldN};
        return true;
    }
    // Revalidate this support at the staged body endpoint before commit.
    bool Path(APawn& Pawn,const FHitResult& Hit,const R::Report& Kit,const L::State& Cable,
              const L::Stamp& Expected,Point Tip)
    {
        FSupport Support;
        if (Status!=EGrip::Locked || !Route || Cable.Current.Tag!=Expected ||
            Expected.Identity!=Key || Expected.Route!=Route || !Resolve(Pawn,Hit,Kit,Key,false,Support)) return false;
        WildHold::Grant Hold{Original.Anchor,FirstTree.Stem,Original.Wood.Revision,
            WildHold::ToPoint(FirstTree.Normal),0.,Limit.HoldN,Limit.CatchNs,true,true,true};
        return WildHold::Claim{Key,Route,Hold}.Allows(Cable,Expected,Hold,Kit,Tip);
    }
    bool Retracting() const {return Progress>0.;}
    bool Proposed(APawn& Pawn,const FHitResult& Hit,const R::Report& Kit,const L::State& Cable,
                  const L::Stamp& Offer,Point Tip)
    {
        const auto& Before=Cable.Current.Tag;
        return ProposedStamp(Before,Offer) && Path(Pawn,Hit,Kit,Cable,Before,Tip);
    }
    bool Tick(APawn& Pawn,FShot& Shot,double Dt)
    {
        if (Shot.Mode==EStage::Ready) {Progress=0.; Selected=false; Status=EGrip::Folded;}
        if (!View.Visible(Active())) return false;
        if (!Active()) return true;
        if (Shot.Mode==EStage::Seated && Status==EGrip::Closing)
        {
            if (!Spent)
            {
                Spent=true;
                Route=Shot.Read().Current.Tag.Route;
                if (Shot.Read().Current.Tag.Identity!=Key || !Route ||
                    Shot.Read().Current.B!=Original.Anchor || !Charge(Pawn,Key,Tool,Limit.WorkJ))
                {
                    Status=EGrip::Refused;
                    Shot.Release(ECue::Glanced);
                }
            }
            if (Shot.Mode==EStage::Seated)
            {
                Progress=FMath::Min(1.,Progress+Dt/.32);
                if (Progress>=1.)
                {
                    const auto& Now=Shot.Read().Current;
                    if (Now.Tag.Identity==Key && Now.Tag.Route==Route && Now.B==Original.Anchor &&
                        Shot.ConfirmGrip(Now.Tag)) Status=EGrip::Locked;
                    else Shot.Release(ECue::Lost);
                }
            }
        }
        if (Shot.Mode!=EStage::Seated)
        {
            if (Progress>0.) Status=EGrip::Opening;
            Progress=Shot.Mode==EStage::Ready ? 0. : FMath::Max(0.,Progress-Dt/.18);
            if (Progress==0. && Status!=EGrip::Refused) Status=EGrip::Folded;
        }
        const auto& Belt=Original.Belt;
        return View.Show(Shape(Progress,FirstTree.RadiusCm,Tool.CompressionM,Belt.Opening()),
                         Status==EGrip::Refused,Belt);
    }
};
}
