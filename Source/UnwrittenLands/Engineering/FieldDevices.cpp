#include "FieldDevices.h"
#include "FieldRuntime.h"
#include "FieldStand.h"
#if WITH_EDITOR
#include "../../../Tests/Homestead/CheckVisibleField.h"
#endif
#include "../Homestead/FieldAccess.h"
#include "../Camera/GazeInteraction.h"
#include "FieldAim.h"
#include "WindwardWorkshop.h"
#include "WorkshopArt.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"

namespace FieldDeviceDetail
{
namespace F=Ingenuity::Forge;
namespace S=F::Spatial;
namespace Ground=F::Field;
using Ground::UEPoint;
using Ground::LocalPoint;
using Kind=F::Kind;
using Id=S::Id;
using Action=WayfinderII::EDeviceInput;
using Phase=WayfinderII::EDevicePhase;
using View=WayfinderII::FDeviceView;
using Answer=WayfinderII::FDeviceReply;
constexpr double Reach=350.; // Direct operation and picking up an existing stand.
// A diagonal through even the largest 1024 m radius island fits this ray.
// Actual first blocking contact and current island support decide placement.
constexpr double SurveyCm=400000.;
constexpr int LeadPin=-2;
inline uint64 Fresh()
{
    static uint64 Sequence=0;
    return ++Sequence;
}
inline FString Label(const char* Text) {return FString(UTF8_TO_TCHAR(Text));}
inline Answer Denied(const TCHAR* Text) {return {false,FString(Text)};}
inline Answer Result(const S::Reply& R) {return {R.Status==S::Result::Committed,Label(R.Detail)};}
inline bool Eligible(APlayerController& PC)
{
    const auto* Walker=PC.GetCharacter();
    return PC.GetNetMode()==NM_Standalone && PC.IsLocalController() && PC.HasAuthority() &&
        PC.GetLocalPlayer() && !PC.IsPaused() && IsValid(Walker) && PC.GetViewTarget()==Walker &&
        Walker->GetCharacterMovement() && Walker->GetCharacterMovement()->IsMovingOnGround();
}
inline bool Same(const View& A,const View& B)
{
    return A.Phase==B.Phase && A.Binding==B.Binding && A.Revision==B.Revision &&
        A.Ticket && A.Ticket==B.Ticket && A.Subject==B.Subject && A.Pin==B.Pin &&
        A.Allowed==B.Allowed && A.Relevant==B.Relevant && A.AimCm==B.AimCm &&
        A.OriginCm==B.OriginCm && A.Part==B.Part && A.Verb==B.Verb && A.Reason==B.Reason;
}
struct Offer
{
    View V;
    uint64 Frame=0;
    HomeField::FRequest Request;
    HomeField::FResult Site;
    FTransform Base=FTransform::Identity;
    F::Vec Local{};
    S::Id HitBody=0;
    bool Sight=false;
    void Block(const TCHAR* Note) {V.Reason=Note;V.Allowed=false;}
    void Allow(const TCHAR* Verb) {V.Verb=Verb;V.Allowed=true;}
    void Check(const S::Reply& R,const TCHAR* Verb)
    {
        if (R.Status==S::Result::Available) Allow(Verb);
        else V.Reason=Label(R.Detail);
    }
};
}

// One session-local group. Only the host can publish an edit. The shared
// workshop drives mesh motion and power. This actor has no tick or input.
struct FGroundMachine
{
    using View=FieldDeviceDetail::View;
    using Offer=FieldDeviceDetail::Offer;
    using Action=FieldDeviceDetail::Action;
    using Phase=FieldDeviceDetail::Phase;
    using Answer=FieldDeviceDetail::Answer;
    using Kind=FieldDeviceDetail::Kind;
    using Id=FieldDeviceDetail::Id;
    using Vec=Ingenuity::Forge::Vec;
    static constexpr int Limit=Ingenuity::Forge::Field::Limit;
    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<AIsland> WorldSite;
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<UMaterialInterface> Finish;
    FGuid WorldId;
    uint32 Digest=0;
    int32 Edition=0;
    FTransform Base=FTransform::Identity;
    Ingenuity::Forge::Field::Rig Group;
    Ingenuity::Forge::FWorkshopArt Art;
    Ingenuity::Forge::Field::Footing Feet[Limit];
    HomeField::FResult Supports[Limit];
    Ingenuity::Forge::Field::Ghost Ghost;
    TWeakObjectPtr<UBoxComponent> BeltGuard;
    Phase Mode=Phase::Idle;
    uint64 Binding=0;
    int Choice=0;
    Id Held=0;
    int Pin=-1;
    double Yaw=0.,Spin=0.,UntilAir=0.;
    Ingenuity::Flex::Point Breeze{};
    Offer Last;
    uint64 LastActiveFrame=0;

    bool Create(APlayerController& PC)
    {
        using namespace FieldDeviceDetail;
        auto* Scene=PC.GetWorld();
        TActorIterator<AIsland> It(Scene);
        if (!It) return false;
        AIsland* Island=*It;
        ++It;
        if (It || !Island->Ready || !Island->WorldId.IsValid() || Island->IsShowcase()) return false;
        auto* Material=LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
        if (!Material) return false;
        FActorSpawnParameters Spawn;
        Spawn.Owner=&PC;
        Spawn.ObjectFlags|=RF_Transient;
        Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Base=FTransform(PC.GetCharacter()->GetActorLocation());
        auto* Body=Scene->SpawnActor<AActor>(AActor::StaticClass(),Base,Spawn);
        if (!Body) return false;
        auto* Root=NewObject<USceneComponent>(Body);
        Body->SetRootComponent(Root);
        Root->SetWorldTransform(Base);
        Root->RegisterComponent();
        if (!Root->IsRegistered() || !Art.Build(*Body,Material)) {Body->Destroy();return false;}
        Driver=&PC; Walker=PC.GetCharacter(); Actor=Body; Finish=Material;
        WorldSite=Island; WorldId=Island->WorldId; Digest=Island->Digest; Edition=Island->AuthoredRevision;
        Group.Open(Fresh());
        Art.SetField(Walker.Get(),Island);
        return true;
    }
    bool Valid() const
    {
        if (!Driver.IsValid() || !Walker.IsValid() || !Actor.IsValid() || !WorldSite.IsValid() ||
            !Finish.IsValid() || !Driver->IsLocalController() || !Driver->HasAuthority() ||
            Driver->GetNetMode()!=NM_Standalone || Driver->GetPawn()!=Walker.Get() ||
            Driver->GetWorld()!=Actor->GetWorld() || Actor->GetOwner()!=Driver.Get() ||
            WorldSite->GetWorld()!=Actor->GetWorld() || !WorldSite->Ready || WorldSite->IsShowcase() ||
            WorldSite->WorldId!=WorldId || WorldSite->Digest!=Digest ||
            WorldSite->AuthoredRevision!=Edition || !Actor->GetActorTransform().Equals(Base,.001)) return false;
        for (int I=0;I<Group.Count;++I)
            if (!Feet[I].Case.IsValid() || !Feet[I].Case->IsRegistered() || !Feet[I].Timber.IsValid() ||
                !HomeField::AnchorPresent(*WorldSite.Get(),Supports[I])) return false;
        return !Group.Bench.C.Built.Routes || (BeltGuard.IsValid() && BeltGuard->IsRegistered());
    }
    void Destroy()
    {
        Last={};
        Ghost.Clear();
        Art.Clear();
        if (Actor.IsValid()) Actor->Destroy();
        Actor.Reset();
    }
    void Reset()
    {
        Mode=Phase::Idle; Held=0; Pin=-1; Spin=0.; Binding=FieldDeviceDetail::Fresh();
        Last={};
        Ghost.Clear();
        Group.Bench.ClearDraft();
    }
    FCollisionQueryParams Filter() const
    {
        FCollisionQueryParams Query(SCENE_QUERY_STAT(FieldMachineReach),false);
        Query.AddIgnoredActor(Walker.Get());
        Query.AddIgnoredActor(Actor.Get());
        return Query;
    }
    FVector World(Vec P) const {return Base.TransformPosition(FieldDeviceDetail::UEPoint(P));}
    Vec Local(FVector P) const {return FieldDeviceDetail::LocalPoint(Base.InverseTransformPosition(P));}
    bool Clear(FVector From,FVector To) const {return Clear(From,To,Filter());}
    bool Clear(FVector From,FVector To,const FCollisionQueryParams& Query) const
    {
        const auto* Scene=Actor->GetWorld();
        return !Scene->LineTraceTestByChannel(From,To,ECC_Visibility,Query) &&
               !Scene->LineTraceTestByChannel(From,To,ECC_Pawn,Query);
    }
    FCollisionQueryParams PlacementFilter() const
    {
        // Other stands on this same actor still occlude the ground. Only the
        // stand being lifted can vacate its old blocker. The ghost has none.
        FCollisionQueryParams Mask(SCENE_QUERY_STAT(FieldPlacement),false,Walker.Get());
        const int Slot=Mode==Phase::Move ? Group.Find(Held) : -1;
        if (Slot>=0 && Feet[Slot].Case.IsValid()) Mask.AddIgnoredComponent(Feet[Slot].Case.Get());
        return Mask;
    }
    bool PlacementVisible(FVector Camera,const HomeField::FResult& Site,const FCollisionQueryParams& Mask) const
    {
        const auto Eye=Walker->GetPawnViewLocation();
        const auto Handle=Site.Pose.TransformPosition(Site.Access);
        if (!Clear(Camera,Handle,Mask) || !Clear(Camera,Site.Sole,Mask) || !Clear(Eye,Site.Sole,Mask))
            return false;
        // HomeField checks this path against the world, ignoring our actor.
        // Repeat with the other installed stand blockers when present.
        return !Group.Count || (Clear(Eye,Handle,Mask) &&
            !Actor->GetWorld()->SweepTestByChannel(Eye,Handle,FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeSphere(4.f),Mask));
    }
    bool Visible(FVector Camera,FVector Point,Id Owner=0) const
    {
        using namespace FieldDeviceDetail;
        const FVector Eye=Walker->GetPawnViewLocation();
        if (Point.ContainsNaN() || FVector::DistSquared(Eye,Point)>Reach*Reach ||
            !Clear(Camera,Point) || !Clear(Eye,Point)) return false;
        for (const auto From:{Camera,Eye})
        {
            const Vec Start=Local(From),D=Local(Point)-Start;
            const double Distance=D.Norm();
            if (Distance<.01) return false;
            const auto Unit=D*(1./Distance);
            const auto& L=Group.Bench.C.Built;
            for (int I=0;I<L.Count;++I)
            {
                const auto& P=L.Parts[I];
                if (P.Id==Owner) continue;
                const double Hit=S::SurfaceHit(Start,Unit,P);
                if (Hit>0. && Hit<Distance-.5) return false;
            }
            for (int I=0;I<Group.Count;++I)
            {
                const auto& Stand=Group.Installed[I];
                const bool Rotary=Ground::Rotor(Stand.Type);
                const auto A=Start-Stand.Sole;
                double Lo=0.,Hi=Distance-.5;
                if (F::WireDetail::Clip(A.X-(Rotary ? 35. : 11.5),Unit.X,Rotary ? 5. : 3.5,Lo,Hi) &&
                    F::WireDetail::Clip(A.Y,Unit.Y,Rotary ? 6. : 4.,Lo,Hi) &&
                    F::WireDetail::Clip(A.Z-(Rotary ? 46. : 56.),Unit.Z,Rotary ? 46. : 56.,Lo,Hi)) return false;
            }
        }
        return true;
    }
    bool GetRay(FVector& Camera,FVector& Direction) const
    {
        return GazeInteraction::Centre(*Driver.Get(),Camera,Direction) &&
            !Camera.ContainsNaN() && Direction.IsNormalized();
    }

    // World-space guard on the belt including the portion between trestles.
    static bool BeltBounds(const Ingenuity::Forge::Layout& L,FVector& Centre,FVector& Half)
    {
        if (!L.Routes) return false;
        FBox Bounds(ForceInit);
        for (const int I:{0,1})
        {
            const auto& Rim=L.Parts[L.Index(L.Paths[0].Wheel[I])];
            auto P=FieldDeviceDetail::UEPoint(Rim.Pos);
            const FVector H(3.,Rim.Radius+2.,Rim.Radius+2.);
            Bounds+=P-H;
            Bounds+=P+H;
        }
        Centre=Bounds.GetCenter();
        Half=Bounds.GetExtent();
        return true;
    }
    static FBox Envelope(FVector P,FVector H)
    {
        const FVector Centre=P+FVector(0.,0.,H.Z);
        return FBox(Centre-H,Centre+H);
    }
    bool ClearBelt(const Ingenuity::Forge::Layout& L,const FTransform& Pose,int Slot) const
    {
        using namespace FieldDeviceDetail;
        FVector Centre,Extent;
        if (!BeltBounds(L,Centre,Extent)) return true;
        const FBox Box(Centre-Extent,Centre+Extent);
        for (int I=0;I<Group.Count;++I)
        {
            const auto& Fitting=Group.Installed[I];
            if (I==Slot || Fitting.Rim) continue;
            const auto H=UEPoint(Ground::Half(Fitting.Type)),P=UEPoint(Fitting.Sole);
            if (Box.Intersect(Envelope(P,H))) return false;
        }
        FCollisionQueryParams Check(SCENE_QUERY_STAT(DeviceBelt),false);
        Check.AddIgnoredActor(Actor.Get());
        for (const auto Channel:{ECC_Pawn,ECC_Visibility})
            if (Actor->GetWorld()->OverlapBlockingTestByChannel(Pose.TransformPosition(Centre),
                Pose.GetRotation(),Channel,FCollisionShape::MakeBox(Extent),Check)) return false;
        return true;
    }
    bool ClearWires(const Ingenuity::Forge::Layout& L,const FTransform& Pose,
                    const Ingenuity::Forge::Field::Stand* Proposed=nullptr) const
    {
        using namespace FieldDeviceDetail;
        // Disallow a post installed through somebody else's hanging line.
        // Use the actual rendered centreline here, including wind and sway.
        const auto& Was=Group.Bench.C.Built;
        if (Proposed) for (int I=0;I<Was.Wires;++I)
        {
            const auto& W=Was.Cables[I];
            if (Proposed->Owns(W.A) || Proposed->Owns(W.B)) continue;
            S::Polyline Path;
            if (!Art.ReadLead(Group.Bench.C,I,Path)) return false;
            const auto H=Ground::Half(Proposed->Type);
            for (int J=1;J<int(Path.size());++J)
            {
                Vec P=Path[J-1]-Proposed->Sole,D=Path[J]-Path[J-1];
                double Lo=0.,Hi=1.;
                if (F::WireDetail::Clip(P.X,D.X,H.X+1.,Lo,Hi) &&
                    F::WireDetail::Clip(P.Y,D.Y,H.Y+1.,Lo,Hi) &&
                    F::WireDetail::Clip(P.Z-H.Z,D.Z,H.Z+1.,Lo,Hi)) return false;
            }
        }
        const auto Query=Filter();
        for (int I=0;I<L.Wires;++I)
        {
            const auto& W=L.Cables[I];
            if (Proposed && !Proposed->Owns(W.A) && !Proposed->Owns(W.B)) continue;
            if (!Proposed && I<Was.Wires && Was.Cables[I]==W) continue;
            F::WireDetail::Lead Lead;
            if (!Lead.Set(L.Parts[L.Index(W.A)],L.Parts[L.Index(W.B)],W)) return false;
            for (int J=1;J<F::WireDetail::Lead::Tip;++J)
            {
                const FVector A=Pose.TransformPosition(UEPoint(Lead.Path[J]));
                const FVector B=Pose.TransformPosition(UEPoint(Lead.Path[J+1]));
                FHitResult Hit;
                if (Actor->GetWorld()->SweepSingleByChannel(Hit,A,B,FQuat::Identity,ECC_Visibility,
                    FCollisionShape::MakeSphere(float(F::WireDetail::Radius)),Query) &&
                    !Cast<UGenesisTerrain>(Hit.GetComponent())) return false;
            }
        }
        return true;
    }

    Kind Stock() const {return Ingenuity::Forge::Field::Stock[Choice];}
    void Survey(Offer& O,FVector Eye,FVector Dir,bool Paint,FHitResult* CurrentHit)
    {
        using namespace FieldDeviceDetail;
        const auto K=Stock();
        auto& V=O.V;
        V.Relevant=true; V.Subject=Held; V.Part=Label(F::Name(K));
        if (Mode==Phase::Move)
        {
            const int From=Group.Find(Held);
            if (From<0 || HomeField::ControlAccess(*WorldSite.Get(),*Walker.Get(),Supports[From],
                    *Actor.Get(),Reach)!=HomeField::EBlock::None)
            {
                if (Paint) Ghost.Clear();
                O.Block(TEXT("Stay within reach of the original stand"));
                return;
            }
        }
        // The entire playable square fits inside two island radii. Include
        // the camera offset. Only a real, loaded collision hit can be used.
        const double Span=FVector::Distance(Eye,WorldSite->GetActorLocation())+200.*WorldSite->Recipe.Radius;
        if (!FMath::IsFinite(Span) || Span<=0.)
        {
            if (Paint) Ghost.Clear();
            O.Block(TEXT("Terrain unavailable"));
            return;
        }
        const auto End=Eye+Dir*Span;
        FHitResult Hit;
        auto* Scene=Actor->GetWorld();
        const auto Mask=PlacementFilter();
        if (!Scene->LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,Mask) ||
            !Hit.IsValidBlockingHit() || Hit.ImpactPoint.ContainsNaN())
        {
            if (Paint) Ghost.Clear();
            O.Block(TEXT("Aim at visible dry ground"));
            return;
        }
        auto& R=O.Request;
        R.Aim=Hit.ImpactPoint;
        R.Yaw=Yaw;
        R.Ignore=Actor.Get();
        const auto H=Ground::Half(K);
        R.Half={H.X,H.Y}; R.Height=H.Z*2.;
        R.Access={Ground::Rotor(K) ? -37. : -12.,0.,102.};
        const bool Axle=Ground::Rotor(K);
        const auto* Peer=Group.PeerRim(Held);
        if (Peer && Axle)
        {
            auto At=Local(R.Aim);
            if (std::abs(At.X-Peer->Sole.X)>35.)
            {
                if (Paint) Ghost.Clear();
                O.Block(TEXT("Aim beside the shaft, in line with its pulley"));
                return;
            }
            At.X=Peer->Sole.X;
            R.Aim=World(At);
        }
        O.Site=HomeField::QueryVisible(*WorldSite.Get(),*Walker.Get(),R,Hit);
        const auto& Site=O.Site;
        const auto Pose=Site.Valid() ? Site.Pose : FTransform(FRotator(0.,Yaw,0.),R.Aim);
        V.AimCm=Pose.GetLocation();
        auto Show=[&]()
        {
            constexpr double Flat[]={5.,5.,5.,5.};
            if (Paint)
            {
                Ghost.Show(*Actor.Get(),Finish.Get(),Pose,K,Site.Valid() ? Site.Drop : Flat,Spin,V.Allowed);
                if (!V.Allowed) Ghost.ClearLeads();
            }
        };
        if (!Site.Valid())
        {
            O.Block(Site.Block==HomeField::EBlock::Obstructed ? TEXT("Clear the view to the handle") : Site.Why());
            Show();return;
        }
        O.Base=Base;
        if (!Group.Count)
        {
            const FVector First(Axle ? 0. : 33.,K==Kind::Crank ? -90. : 0.,0.);
            O.Base=FTransform(Site.Pose.GetRotation(),Site.Sole-Site.Pose.TransformVectorNoScale(First));
        }
        O.Local=LocalPoint(O.Base.InverseTransformPosition(Site.Sole));
        if (!PlacementVisible(Eye,Site,Mask))
        {
            O.Block(TEXT("Keep the feet and handle in clear view"));
            Show();return;
        }
        Ground::Plan Proposed;
        const auto Gate=Group.Prepare(Proposed,Group.Bench.View.Seen,K,O.Local,Spin,Held);
        O.Check(Gate,Held ? TEXT("Move here") : TEXT("Mount"));
        if (V.Allowed)
        {
            FVector Centre,Extent;
            if (!ClearBelt(Proposed.Next,O.Base,Proposed.Slot))
                O.Block(TEXT("Leave the belt run clear"));
            else if (!Axle && BeltBounds(Proposed.Next,Centre,Extent) &&
                FBox(Centre-Extent,Centre+Extent).Intersect(
                    Envelope(UEPoint(O.Local),UEPoint(H))))
                O.Block(TEXT("Keep the post away from the belt"));
            else if (!ClearWires(Proposed.Next,O.Base,&Proposed.Fixture))
                O.Block(TEXT("Move clear of the cable run"));
        }
        O.Sight=V.Allowed;
        if (O.Sight && CurrentHit) *CurrentHit=Hit;
        Show();
        if (Paint && Held && V.Allowed) Ghost.ShowLeads(*Actor.Get(),Finish.Get(),Proposed);
    }

    void Inspect(Offer& O,FVector Camera,FVector Direction,bool Paint)
    {
        using namespace FieldDeviceDetail;
        auto& V=O.V;
        const auto& B=Group.Bench;
        const auto& L=B.C.Built;
        const auto Seen=B.View.Seen;
        const auto Eye=Local(Camera);
        const auto Dir=LocalPoint(Base.InverseTransformVectorNoScale(Direction));
        const auto Hit=S::Nearest(L,Eye,Dir);
        if (Mode==Phase::Wire)
        {
            V.Relevant=true;
            const int At=L.Index(Held);
            if (At<0 || Pin<0 || Pin>1) {O.Block(TEXT("Source post lost"));return;}
            const auto A=World(L.Parts[At].Post(Pin));
            V.OriginCm=A;
            if (!Visible(Camera,A)) {O.Block(TEXT("Keep the first post in sight and reach"));return;}
            O.Block(TEXT("Aim at a second post"));
        }
        if (Mode==Phase::Idle && L.Wires)
        {
            const auto Lead=Ground::FrontLead(L,Hit,Eye,Dir,
                [&](int I,S::Polyline& Path){return Art.ReadLead(B.C,I,Path);},
                [&](Vec P){return Visible(Camera,World(P));});
            if (Lead.Item)
            {
                V.Subject=Lead.Item;
                V.Pin=LeadPin;
                V.AimCm=World(Lead.PointCm);
                V.Relevant=true;
                O.Sight=true;
                const auto Meter=S::MeasureLead(Group.Access,B.C,B.Blade,Seen,Lead.Item);
                V.Part=FString::Printf(TEXT("Wire %.0f cm   Slack %.1f cm"),Meter.CutCm,Meter.SlackCm);
                if (Meter.Amps) V.Part+=FString::Printf(TEXT("   %+.2f A"),*Meter.Amps);
                F::Layout Next;
                O.Check(Group.ChangeWire(Seen,Lead.Item,1,Next),TEXT("Add 5 cm of wire"));
                return;
            }
        }
        if (!Hit.Item) return;
        const int Slot=Group.Find(Hit.Item);
        if (Slot<0) return;
        const auto& Fixture=Group.Installed[Slot];
        const auto& Body=L.Parts[L.Index(Hit.Item)];
        const auto Point=Hit.Pin<0 ? Eye+Dir*Hit.Distance : Body.Post(Hit.Pin);
        O.HitBody=Hit.Item;
        V.AimCm=World(Point);
        if (!Visible(Camera,V.AimCm,Hit.Pin<0 ? Hit.Item : 0) ||
            HomeField::ControlAccess(*WorldSite.Get(),*Walker.Get(),Supports[Slot],*Actor.Get(),Reach)!=
                HomeField::EBlock::None) return;
        O.Sight=true;
        V.Subject=Fixture.Item; V.Pin=Hit.Pin; V.Relevant=true;
        V.Part=Label(F::Name(Fixture.Type));
        if (Hit.Pin>=0)
        {
            V.Part+=FString::Printf(TEXT("   Post %d"),Hit.Pin);
            if (Mode==Phase::Idle)
            {
                O.Check(Group.Editing(Seen),TEXT("Start wire"));
                return;
            }
            F::Layout Next;
            const F::Wire W{0,Held,Hit.Item,Pin,Hit.Pin};
            O.Check(Group.RouteWire(Seen,W,Next),TEXT("Connect"));
            if (!V.Allowed) return;
            if (!ClearWires(Next,Base)) {O.Block(TEXT("Cable path blocked"));return;}
            if (Paint)
            {
                S::Proposal P;
                P.State={S::Result::Preview,S::Reason::None,"Connect"};
                P.Key={Seen,(uint64(Hit.Item)<<2)+uint64(Hit.Pin)+1};
                P.Lead.emplace();
                if (P.Lead->Set(L.Parts[L.Index(Held)],Body,Next.Cables[Next.Wires-1]))
                {
                    Group.Bench.Previewed=P;
                    Group.Bench.Dirty=true;
                }
            }
            return;
        }
        if (Mode==Phase::Wire) return;
        if (Fixture.Type==Kind::Crank || Fixture.Type==Kind::Switch)
        {
            const bool Handle=Fixture.Type==Kind::Crank;
            O.Check(Group.CanUse(Seen,Fixture.Item),Handle ?
                (B.C.Power.Turning ? TEXT("Brake") : TEXT("Turn crank")) :
                (Body.Closed ? TEXT("Open switch") : TEXT("Close switch")));
            if (Handle && !B.C.Power.Turning &&
                FVector::DistSquared(Walker->GetPawnViewLocation(),World(L.Parts[L.Index(Fixture.Item)].Pos))>
                    FMath::Square(185.)) O.Block(TEXT("Step closer to the handle"));
            return;
        }
        const auto Reading=B.View.Inspect(Fixture.Item).Measures;
        if (Reading.LampW) V.Part+=FString::Printf(TEXT("   %.2f W"),*Reading.LampW);
        if (Reading.GeneratorA) V.Part+=FString::Printf(TEXT("   %.2f A"),*Reading.GeneratorA);
        O.Check(Group.Editing(Seen),TEXT("Move"));
        if (!V.Allowed && (Reading.LampW || Reading.GeneratorA)) V.Reason=V.Part;
    }
    Offer Query(bool Paint,FHitResult* CurrentHit=nullptr)
    {
        using namespace FieldDeviceDetail;
        Offer O;
        auto& V=O.V;
        V.Phase=Mode; V.Binding=Binding; V.Revision=Group.Bench.C.Revision;
        V.Ticket=Fresh(); O.Frame=GFrameCounter;
        FVector Eye,Dir;
        if (!GetRay(Eye,Dir))
        {
            if (Paint) {Ghost.Clear();Group.Bench.ClearDraft();}
            V.Relevant=Mode!=Phase::Idle;
            O.Block(TEXT("Waiting for a clear view"));
            return O;
        }
        if (Mode==Phase::Place || Mode==Phase::Move) Survey(O,Eye,Dir,Paint,CurrentHit);
        else
        {
            Inspect(O,Eye,Dir,Paint);
            if (Paint && Mode==Phase::Wire && !V.Allowed && Group.Bench.Previewed.Key.Sequence)
                Group.Bench.ClearDraft();
        }
        return O;
    }

    Answer Install(const Offer& O,const FHitResult& CurrentHit)
    {
        using namespace FieldDeviceDetail;
        Ground::Plan Draft;
        const auto Seen=Group.Bench.View.Seen;
        // Use the actual displayed cut and transform, even when the newly
        // projected centre has moved a fraction of a centimetre on release.
        const auto Site=HomeField::QueryVisible(*WorldSite.Get(),*Walker.Get(),O.Request,CurrentHit);
        if (!Site.SamePlacement(O.Site) || !HomeField::AnchorPresent(*WorldSite.Get(),Site) ||
            !PlacementVisible(CurrentHit.TraceStart,O.Site,PlacementFilter())) return Denied(TEXT("Footing changed"));
#if WITH_EDITOR
        const bool CheckRange=!Group.Count && FParse::Param(FCommandLine::Get(),TEXT("FieldRangeReview")) &&
            FParse::Param(FCommandLine::Get(),TEXT("WorkshopReview")) && FParse::Param(FCommandLine::Get(),TEXT("unattended"));
        const bool RangeCut=CheckRange && HomeField::Checks::DistantCut(*WorldSite.Get(),*Walker.Get(),O.Request,CurrentHit,O.Site);
#endif
        const auto Allowed=Group.Prepare(Draft,Seen,Stock(),O.Local,Spin,Held);
        if (Allowed.Status!=S::Result::Available) return Result(Allowed);
        if (!ClearBelt(Draft.Next,O.Base,Draft.Slot) || !ClearWires(Draft.Next,O.Base,&Draft.Fixture))
            return Denied(TEXT("A cable or the belt is obstructed"));

        auto* Body=Actor.Get();
        const bool First=Group.Count==0;
        if (First) Body->SetActorTransform(O.Base);
        Ground::Footing NewFoot;
        if (!Body->GetActorTransform().Equals(O.Base,.001) ||
            !NewFoot.Create(*Body,Finish.Get(),Draft.Fixture,O.Site.Drop))
        {
            if (First) Body->SetActorTransform(Base);
            return Denied(TEXT("Mount unavailable"));
        }
        UBoxComponent* NewGuard=nullptr;
        FVector Centre,Extent;
        if (Draft.Fixture.Rim && BeltBounds(Draft.Next,Centre,Extent))
        {
            NewGuard=NewObject<UBoxComponent>(Body);
            NewGuard->SetupAttachment(Body->GetRootComponent());
            NewGuard->InitBoxExtent(Extent);
            NewGuard->SetRelativeLocation(Centre);
            NewGuard->SetCanEverAffectNavigation(false);
            NewGuard->SetGenerateOverlapEvents(false);
            NewGuard->CanCharacterStepUpOn=ECB_No;
            NewGuard->SetCollisionObjectType(ECC_WorldDynamic);
            NewGuard->SetCollisionResponseToAllChannels(ECR_Ignore);
            NewGuard->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
            NewGuard->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
            NewGuard->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            NewGuard->RegisterComponent();
            if (!NewGuard->IsRegistered())
            {
                NewGuard->DestroyComponent();NewFoot.Clear();
                return Denied(TEXT("Belt clearance unavailable"));
            }
        }
        const auto R=Group.Mount(Seen,Stock(),O.Local,Spin,Held);
        if (R.Status!=S::Result::Committed)
        {
            if (NewGuard) NewGuard->DestroyComponent();
            NewFoot.Clear();
            if (First) Body->SetActorTransform(Base);
            return Result(R);
        }
        Base=O.Base;
        Feet[Draft.Slot].Clear();
        Feet[Draft.Slot]=NewFoot;
        Supports[Draft.Slot]=O.Site;
#if WITH_EDITOR
        if (CheckRange)
        {
            const bool StandOK=HomeField::Checks::DistantStand(*WorldSite.Get(),*Walker.Get(),O.Site,
                Supports[0],Feet[0].Timber.Get(),Feet[0].Case.Get());
            UE_LOG(LogTemp,Display,TEXT("FIELD_RANGE binding=%llu ticket=%llu cut=%d stand=%d metres=%.6f"),
                O.V.Binding,O.V.Ticket,int(RangeCut),int(StandOK),.01*FVector::Dist(Walker->GetPawnViewLocation(),O.Site.Sole));
        }
#endif
        if (NewGuard)
        {
            if (BeltGuard.IsValid()) BeltGuard->DestroyComponent();
            BeltGuard=NewGuard;
        }
        Reset();
        return Result(R);
    }

    Answer Start(bool FromWorkshop)
    {
        using namespace FieldDeviceDetail;
        if (Mode!=Phase::Idle) return Denied(TEXT("Cancel the current action first"));
        FVector Eye,Dir;
        if (!GetRay(Eye,Dir)) return Denied(TEXT("Wait for the camera to settle"));
        const auto Edit=Group.Editing(Group.Bench.View.Seen);
        if (Edit.Status!=S::Result::Available) return Result(Edit);
        if (Group.Count>=Limit) return Denied(TEXT("Stand limit reached"));
        Reset();
        Mode=Phase::Place; LastActiveFrame=GFrameCounter;
        Yaw=Group.Count ? Base.Rotator().Yaw : Dir.Rotation().Yaw;
        // Leaving the board restores a view facing the cabinet. The clear
        // working side is behind the player. Never rotate installed pulleys.
        if (!Group.Count && FromWorkshop)
        {
            auto* Board=Driver->GetWorld()->GetSubsystem<UWindwardWorkshop>();
            if (Board) Yaw=FRotator::NormalizeAxis(Board->Frame().Rotator().Yaw+180.);
        }
        Choice=0;
        while (Choice<3 && Group.Has(Stock())) ++Choice;
        return {true,FromWorkshop && !Group.Count ? TEXT("Turn away from the board and aim at level ground") :
            TEXT("Aim at open ground")};
    }
    Answer Send(const View& Seen,Action Key)
    {
        using namespace FieldDeviceDetail;
        if (Key==Action::Cancel && Seen.Binding==Binding)
        {
            Reset();
            return {true,TEXT("Cancelled")};
        }
        if (!Same(Seen,Last.V) || Seen.Binding!=Binding || Mode!=Seen.Phase ||
            Seen.Revision!=Group.Bench.C.Revision || GFrameCounter-Last.Frame>2)
            return Denied(TEXT("Aim again"));
        LastActiveFrame=GFrameCounter;
        const auto Displayed=Last;
        Last={}; // even a rejected action spends this ticket
        FHitResult CurrentHit;
        const auto Live=Query(false,&CurrentHit);
        const auto& V=Live.V;
        if (Mode==Phase::Place || Mode==Phase::Move)
        {
            if (Mode==Phase::Place && (Key==Action::Previous || Key==Action::Next))
            {
                Choice=(Choice+(Key==Action::Previous ? 3 : 1))%4;
                Spin=0.;
                return {true,Label(F::Name(Stock()))};
            }
            if (Key==Action::RotateLeft || Key==Action::RotateRight)
            {
                const double Sign=Key==Action::RotateLeft ? -1. : 1.;
                if (!Group.Count) Yaw=FRotator::NormalizeAxis(Yaw+15.*Sign);
                else if (!Ground::Rotor(Stock())) Spin=std::remainder(Spin+Sign*F::Tau/24.,F::Tau);
                else return Denied(TEXT("The two pulleys must stay aligned"));
                return {true,TEXT("Turned")};
            }
            if (Key!=Action::Use || !Seen.Allowed || !V.Allowed || !Live.Sight ||
                !Live.Site.SamePlacement(Displayed.Site)) return Denied(TEXT("Hold aim on a valid footing"));
            return Install(Displayed,CurrentHit);
        }
        if (!Live.Sight || !Displayed.Sight || !Seen.Subject || V.Subject!=Seen.Subject || V.Pin!=Seen.Pin ||
            Live.HitBody!=Displayed.HitBody || !V.AimCm.Equals(Seen.AimCm,Seen.Pin==LeadPin ? 6. : 12.))
            return Denied(TEXT("Target moved or obscured"));
        const auto IdNow=Id(V.Subject);
        const auto Stamp=Group.Bench.View.Seen;
        if (V.Pin==LeadPin)
        {
            if (Key==Action::Wire) return Result(Group.Cut(Stamp,IdNow));
            if (Key!=Action::Previous && Key!=Action::Next && Key!=Action::Use)
                return Denied(TEXT("Choose a wire length or disconnect"));
            if (Key==Action::Use && (!Seen.Allowed || !V.Allowed)) return Denied(TEXT("Wire edit unavailable"));
            const int Steps=Key==Action::Previous ? -1 : 1;
            F::Layout Next;
            const auto R=Group.ChangeWire(Stamp,IdNow,Steps,Next);
            if (R.Status!=S::Result::Available) return Result(R);
            if (!ClearWires(Next,Base)) return Denied(TEXT("Wire path blocked"));
            return Result(Group.Adjust(Stamp,IdNow,Steps));
        }
        if (V.Pin>=0)
        {
            if (!(Key==Action::Wire || Key==Action::Use) || !Seen.Allowed || !V.Allowed)
                return Denied(TEXT("Aim at a free post"));
            if (Mode==Phase::Wire)
            {
                const auto R=Group.Link(Stamp,{0,Held,IdNow,Pin,V.Pin});
                if (R.Status==S::Result::Committed) Reset();
                return Result(R);
            }
            Reset(); Mode=Phase::Wire; Held=IdNow; Pin=V.Pin;
            return {true,TEXT("Aim at the other post")};
        }
        if (Mode!=Phase::Idle) return Denied(TEXT("Choose a terminal"));
        const int Slot=Group.Find(IdNow);
        if (Slot<0) return Denied(TEXT("Stand missing"));
        const auto K=Group.Installed[Slot].Type;
        if (Key==Action::Use && (!V.Allowed || !Seen.Allowed)) return Denied(TEXT("Control unavailable"));
        if (Key==Action::Use && (K==Kind::Crank || K==Kind::Switch))
            return Result(Group.Use(Stamp,IdNow));
        if (Key!=Action::Move && Key!=Action::Use) return Denied(TEXT("Aim at a post to wire"));
        const auto R=Group.Editing(Stamp);
        if (R.Status!=S::Result::Available) return Result(R);
        Reset(); Mode=Phase::Move; Held=IdNow;
        Yaw=Base.Rotator().Yaw;
        Choice=int(std::find(Ground::Stock.begin(),Ground::Stock.end(),K)-Ground::Stock.begin());
        if (!Ground::Rotor(K))
        {
            const auto& L=Group.Bench.C.Built;
            Spin=L.Parts[L.Index(IdNow)].Spin;
        }
        return {true,TEXT("Aim at the new footing")};
    }

    void Step(double Dt)
    {
        using namespace FieldDeviceDetail;
        auto& Bench=Group.Bench;
        const bool InControl=Eligible(*Driver.Get());
        if (Mode!=Phase::Idle && (!InControl || GFrameCounter-LastActiveFrame>3)) Reset();
        if (!Group.Count) return;
        auto& Motor=Bench.C.Power;
        if (Motor.Turning && (Bench.C.Network.Root<0 || Bench.C.Network.Root>=Bench.C.Built.Count))
        {
            Bench.C.Halt();
            Bench.Refresh(Group.Access);
        }
        if (Motor.Turning && !Motor.Released && !Motor.Braking)
        {
            const auto& L=Bench.C.Built;
            const auto Handle=World(L.Parts[Bench.C.Network.Root].Pos);
            const auto Hand=Walker->GetPawnViewLocation();
            if (!InControl || FVector::DistSquared(Hand,Handle)>FMath::Square(185.) || !Clear(Hand,Handle))
                Motor.Released=true;
        }
        const double Travel=Bench.Advance(Group.Access,Dt);
        UntilAir-=Dt;
        const bool Sample=UntilAir<=0.;
        if (Sample)
        {
            const auto Weather=Confluence::At(*WorldSite.Get(),Base.GetLocation());
            FVector Flow=FVector::ZeroVector;
            if (Weather.World==WorldId && Weather.Body!=Confluence::EBody::Outside &&
                !Weather.WindMps.ContainsNaN() && FMath::IsFinite(Weather.Gust))
            {
                const FVector Wind(Weather.WindMps.X,Weather.WindMps.Y,0.);
                Flow=Base.InverseTransformVectorNoScale(Wind.GetClampedToMaxSize(22.))*
                    (80.+20.*FMath::Clamp(Weather.Gust,0.,1.));
            }
            Breeze={Flow.X,Flow.Y,Flow.Z};
            UntilAir=.12;
        }
        if (Bench.Dirty || Sample || Art.Awake())
        {
            const auto& P=Bench.Previewed;
            // Menu/aim tickets change on cancel. Only a new rig owns a new harness.
            Art.Present(Bench.C,Bench.Blade,P.Key.Sequence ? &P : nullptr,Dt,Travel,Breeze,Group.Access.Installation);
            Bench.Dirty=false;
        }
    }
};

#include "FieldSpool.h"

bool UFieldRuntime::ShouldCreateSubsystem(UObject* Outer) const
{
    const auto* World=Cast<UWorld>(Outer);
    return World && !IsRunningCommandlet() && (World->WorldType==EWorldType::Game ||
        World->WorldType==EWorldType::PIE) && Super::ShouldCreateSubsystem(Outer);
}
bool UFieldRuntime::IsTickable() const {return IsInitialized() && (Machine.IsValid() || Spool.IsValid());}
TStatId UFieldRuntime::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UFieldRuntime,STATGROUP_Tickables);
}
void UFieldRuntime::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (Spool)
    {
        Spool->Step(Machine,Seconds);
        if (!Spool->Runs.Num() && !Spool->Tool.Binding) Spool.Reset();
    }
    if (!Machine) return;
    if (!Machine->Valid()) {EndSession();return;}
    if (Seconds>0.f) Machine->Step(Seconds);
    if (Machine && !Machine->Group.Count && Machine->Mode==WayfinderII::EDevicePhase::Idle)
    {Machine->Destroy();Machine.Reset();}
}
void UFieldRuntime::EndSession()
{
    if (Spool) Spool->Destroy();
    Spool.Reset();
    if (Machine) Machine->Destroy();
    Machine.Reset();
}
void UFieldRuntime::Deinitialize() {EndSession();Super::Deinitialize();}
void UFieldRuntime::OnWorldEndPlay(UWorld& World) {EndSession();Super::OnWorldEndPlay(World);}

static UFieldRuntime* FieldFor(APlayerController& PC)
{
    auto* World=PC.GetWorld();
    return IsInGameThread() && World ? World->GetSubsystem<UFieldRuntime>() : nullptr;
}
#if WITH_EDITOR
bool FFieldDevices::FieldPart(APlayerController& PC,Ingenuity::Forge::Kind Wanted,uint32& Id,
    FVector& Body,FVector& Post0,FVector& Post1,FTransform& Base)
{
    const auto* Runtime=FieldFor(PC);
    if (!Runtime || !Runtime->Machine) return false;
    const auto& Rig=*Runtime->Machine;
    if (!Rig.Valid() || Rig.Driver.Get()!=&PC) return false;
    const auto& G=Rig.Group;
    const auto& L=G.Bench.C.Built;
    int Found=-1;
    for (int I=0;I<G.Count;++I) if (G.Installed[I].Type==Wanted)
    {
        if (Found>=0 || (Found=L.Index(G.Installed[I].Item))<0) return false;
    }
    if (Found<0 || L.Parts[Found].Type!=Wanted) return false;
    const auto& Part=L.Parts[Found];
    Id=Part.Id;
    Body=Rig.World(Part.Pos);
    Post0=Part.Terminal() ? Rig.World(Part.Post(0)) : Body;
    Post1=Part.Terminal() ? Rig.World(Part.Post(1)) : Body;
    Base=Rig.Base;
    return Id && !Body.ContainsNaN() && !Post0.ContainsNaN() && !Post1.ContainsNaN();
}
bool FFieldDevices::RollTip(APlayerController& PC,int32 Side,int32 Number,FVector& WorldCm)
{
    const auto* Runtime=FieldFor(PC);
    if (!Runtime || !Runtime->Spool || Runtime->Spool->Runs.Num()!=1) return false;
    const auto& R=Runtime->Spool->Runs[0];
    if (!R || !R->Valid() || !R->Closed || R->Driver.Get()!=&PC ||
        !R->Terminals.Read(Side,Number) || !R->Route().Valid()) return false;
    WorldCm=FieldCableTool::World(Ingenuity::Forge::Cable::Art::Tip(R->Route(),Side,Number));
    return !WorldCm.ContainsNaN();
}
bool FFieldDevices::ReadCircuit(APlayerController& PC,FCircuit& Out)
{
    namespace F=Ingenuity::Forge;
    const auto* Runtime=FieldFor(PC);
    if (!Runtime || !Runtime->Spool || Runtime->Spool->Runs.Num()!=1 || !Runtime->Machine) return false;
    const auto& R=Runtime->Spool->Runs[0];
    const auto& Rig=*Runtime->Machine;
    if (!R || !R->Valid() || !R->Closed || R->Driver.Get()!=&PC ||
        R->Ground.Pin()!=Runtime->Machine || !Rig.Valid() || Rig.Driver.Get()!=&PC) return false;
    const auto& Bench=Rig.Group.Bench;
    const auto& C=Bench.C;
    const auto& G=C.Network;
    const auto& L=C.Built;
    const auto& P=C.Power;
    const auto& E=R->Terminals;
    FCircuit T{};
    T.Cores=E.Count(); T.Id=E.Seen().Id; T.Revision=E.Seen().Revision;
    T.Wires=L.Wires;
    if (!G.Valid || !T.Id || T.Id!=R->Id || T.Cores<1 || T.Cores>6 || R->FirstCore!=0 ||
        T.Wires<0 || C.RoutedCount<0 || C.RoutedCount>T.Cores || T.Wires+C.RoutedCount>F::MaxWires)
        return false;
    for (int I=0;I<T.Wires;++I)
        T.LeadOhms+=F::Copper::OhmsPerM(L.Cables[I].Stock)*L.LengthM(L.Cables[I]);
    bool HasSwitch=false,HasLamp=false;
    for (int I=0;I<L.Count;++I)
    {
        if (L.Parts[I].Type==F::Kind::Switch)
        {
            if (HasSwitch) return false;
            HasSwitch=true; T.Closed=L.Parts[I].Closed;
        }
        if (L.Parts[I].Type==F::Kind::Lamp)
        {
            if (HasLamp) return false;
            HasLamp=true; T.LampW=P.LightWatts(G,I);
        }
    }
    if (!HasSwitch || !HasLamp) return false;
    T.Trip=P.Trip || P.Overcurrent || G.Tripped;
    T.Omega=P.Omega; T.Turning=P.Turning; T.BalanceJ=P.Balance(G);
    for (int I=0;I<T.Cores;++I)
    {
        for (int Side=0;Side<2;++Side)
        {
            const auto* Tail=E.Read(Side,I+1);
            if (!Tail) return false;
            T.Part[Side][I]=Tail->PartId;
            T.Pin[Side][I]=Tail->PartId ? Tail->Pin : -1;
        }
        if (!T.Part[0][I] || !T.Part[1][I]) continue;
        if (T.Complete>=C.RoutedCount) return false;
        const auto& W=C.Cores()[T.Complete];
        if (W.Id!=F::Train::CoreBase+I+1 || W.A!=T.Part[0][I] || W.B!=T.Part[1][I] ||
            W.From!=T.Pin[0][I] || W.To!=T.Pin[1][I] || W.Stock!=E.Gauge(I+1) ||
            W.CutCm!=E.CutCm(I+1)) return false;
        const int Branch=T.Wires+T.Complete++;
        T.Ohms[I]=W.Resistance();
        T.Metered[I]=G.Metered[Branch] && !T.Trip;
        if (T.Metered[I])
        {
            T.Amps[I]=G.LeadAmps[Branch]*std::abs(T.Omega);
            if (std::abs(T.Amps[I])>1.e-8) ++T.Energized;
        }
    }
    if (T.Complete!=C.RoutedCount) return false;
    Out=T;
    return true;
}
// Observe the actual last offer. A cancelled first stand should have
// released the empty ground machine by the next runtime tick.
bool FFieldDevices::GroundPreview(APlayerController& PC,bool Cancelled)
{
    const auto* RT=FieldFor(PC);
    if (!RT) return false;
    if (Cancelled) return !RT->Machine;
    if (!RT->Machine) return false;
    const auto& Rig=*RT->Machine;
    const auto& O=Rig.Last;
    if (!Rig.Valid() || Rig.Driver.Get()!=&PC || Rig.Group.Count || Rig.Held ||
        Rig.Mode!=WayfinderII::EDevicePhase::Place || Rig.Stock()!=Ingenuity::Forge::Kind::Crank ||
        O.V.Phase!=Rig.Mode || !O.V.Ticket || Rig.Binding!=O.V.Binding || GFrameCounter-O.Frame>1 ||
        !O.V.Allowed || !O.Sight || !O.Site.Valid()) return false;
    UE_LOG(LogTemp,Display,TEXT("BENCH_GROUND binding=%llu ticket=%llu yaw=%.6f x=%.6f y=%.6f"),
        Rig.Binding,O.V.Ticket,Rig.Yaw,O.Site.Sole.X,O.Site.Sole.Y);
    return true;
}
// Separate from the stopped-wire review. Check the last painted current
// against the original lead coefficient at the speed used for that paint.
bool FFieldDevices::InspectLoad(APlayerController& PC,FVector* Aim)
{
    const auto* RT=FieldFor(PC);
    FCircuit T{};
    if (!RT || !CutterHeld(PC) || !ReadCircuit(PC,T) || !T.Turning || !T.Closed ||
        T.Trip || T.Wires!=1 || T.Complete!=2 || T.Cores!=2 || T.Energized!=2 ||
        !(T.LampW>0.) || !(std::abs(T.BalanceJ)<1.e-5)) return false;
    const auto& Rig=*RT->Machine;
    const auto& C=Rig.Group.Bench.C;
    const auto& W=C.Built.Cables[0];
    if (!W.Id || !C.Network.Metered[0] || W.A!=T.Part[0][1] || W.B!=T.Part[0][0] ||
        W.From!=0 || W.To!=0) return false;
    if (Aim)
    {
        Ingenuity::Forge::Spatial::Polyline Curve;
        if (!Rig.Art.ReadLead(C,0,Curve)) return false;
        *Aim=Rig.World(Curve[Curve.size()/2]);
        return !Aim->ContainsNaN();
    }
    const auto& Tool=RT->Spool->Tool;
    const auto& V=Tool.Last;
    if (!V.Ticket || V.Binding!=Tool.Binding || V.Pin!=-5 || GFrameCounter-Tool.Painted>1 ||
        V.Subject!=((uint64(1)<<61)|W.Id) || V.Revision!=C.Revision || !V.Cutter.IsSet()) return false;
    const auto& D=V.Cutter.GetValue();
    if (!D.Amps.IsSet() || !D.DropV.IsSet() || !D.LossW.IsSet() || D.Ohms!=W.Resistance() ||
        D.LengthM!=W.CutCm*.01 || D.FromM<=0. || D.ToM<=0. || D.Count!=1 || D.Number!=1 ||
        D.Clips || Tool.Removal.Binding || V.Allowed || D.Confirming || D.CanDelete) return false;
    UE_LOG(LogTemp,Display,TEXT("SNIP_LIVE tool=%llu ticket=%llu painted=%llu wire=%u revision=%llu run=%llu rev=%llu metres=%.12g ohms=%.12g amps=%.12g expected=%.12g series=%.12g volts=%.12g loss=%.12g out=%.12g back=%.12g watts=%.12g"),
        V.Binding,V.Ticket,Tool.Painted,W.Id,V.Revision,T.Id,T.Revision,D.LengthM,D.Ohms,
        *D.Amps,C.Network.LeadAmps[0]*std::abs(Tool.MeterOmega),
        C.Network.LeadAmps[1]*std::abs(Tool.MeterOmega),*D.DropV,*D.LossW,T.Amps[0],T.Amps[1],T.LampW);
    return true;
}
// Called only by Cutter169.inl in the private review. Never refreshes an
// offer or changes the selected wire. The next action uses the visible HUD.
bool FFieldDevices::InspectCuts(APlayerController& PC,int32 Index,FVector& Aim,bool Passive)
{
    const auto* RT=FieldFor(PC);
    if (!RT || CutterHeld(PC)==Passive) return false;
    if (!RT->Spool)
    {
        if (!Passive || Index!=-3) return false;
        UE_LOG(LogTemp,Display,TEXT("SNIP_EMPTY runs=0"));
        return true;
    }
    const auto& Store=*RT->Spool;
    if (Passive && (Store.Active || Store.Tool.Binding)) return false;
    if (Passive && Index==-3)
    {
        if (!Store.Runs.IsEmpty() || Store.Reader.Removal.Binding || Store.Hovered) return false;
        UE_LOG(LogTemp,Display,TEXT("SNIP_EMPTY runs=0"));
        return true;
    }
    const auto& Tool=Passive ? Store.Reader : Store.Tool;
    const auto& V=Tool.Last;
    if ((!Passive || Index<0) && (!V.Ticket || V.Binding!=Tool.Binding ||
        V.Pin!=(Passive ? -6 : -5) || GFrameCounter-Tool.Painted>1)) return false;
    int32 Wires=0;
    uint32 Jumper=0;
    double DirectCm=0.;
    uint32 PartA=0,PartB=0;
    int32 PinA=0,PinB=0;
    if (RT->Machine)
    {
        const auto& Rig=*RT->Machine;
        if (!Rig.Valid() || Rig.Driver.Get()!=&PC || Rig.Group.Bench.C.Power.Turning) return false;
        const auto& C=Rig.Group.Bench.C;
        Wires=C.Built.Wires;
        if (Wires==1)
        {
            Jumper=C.Built.Cables[0].Id;
            DirectCm=C.Built.Cables[0].CutCm;
            PartA=C.Built.Cables[0].A;
            PartB=C.Built.Cables[0].B;
            PinA=C.Built.Cables[0].From;
            PinB=C.Built.Cables[0].To;
            if (Index==-2)
            {
                Ingenuity::Forge::Spatial::Polyline Curve;
                if (!Rig.Art.ReadLead(C,0,Curve)) return false;
                Aim=Rig.World(Curve[Curve.size()/2]);
                return !Aim.ContainsNaN();
            }
        }
    }
    if (Index>=0)
    {
        if (!Store.Runs.IsValidIndex(Index)) return false;
        const auto& R=Store.Runs[Index];
        if (!R->Valid() || !R->Closed || R->Route().Count!=1) return false;
        Aim=FieldCableTool::World(R->Bodies[0].Nodes[6]);
        return !Aim.ContainsNaN();
    }
    if (Index!=-1) return false;
    const auto* D=V.Cutter.IsSet() ? &V.Cutter.GetValue() : nullptr;
    UE_LOG(LogTemp,Display,TEXT("SNIP_VIEW tool=%llu id=%llu revision=%llu ticket=%llu quoted=%d metres=%.12f clips=%d core=%d runs=%d wires=%d jumper=%u direct=%.12f a=%u pinA=%d b=%u pinB=%d"),
        V.Binding,V.Subject,V.Revision,V.Ticket,int(D && D->Confirming),D ? D->LengthM : 0.,
        D ? D->Clips : 0,D ? D->Number : 0,Store.Runs.Num(),Wires,Jumper,DirectCm,PartA,PinA,PartB,PinB);
    for (int I=0;I<Store.Runs.Num();++I)
    {
        const auto& R=Store.Runs[I];
        if (!R->Valid() || !R->Closed || R->Driver.Get()!=&PC) return false;
        const auto* EndA=R->Terminals.Read(0,1);
        const auto* EndB=R->Terminals.Read(1,1);
        if (!EndA || !EndB || (R->Socket.Stud && !R->CurrentStud(R->Socket))) return false;
        UE_LOG(LogTemp,Display,TEXT("SNIP_PIECE slot=%d id=%llu revision=%llu metres=%.12f clips=%d count=%d area0=%.3f a=%u pinA=%d b=%u pinB=%d stud=%u"),
            I,R->Id,R->Terminals.Seen().Revision,.01*R->Terminals.LengthCm(),
            FieldCableTool::Cut::Clips(R->Route()),R->Count(),
            Ingenuity::Forge::Copper::StockFor(R->Terminals.Gauge(1)).AreaMM2,
            EndA->PartId,EndA->Pin,EndB->PartId,EndB->Pin,R->Socket.Stud);
    }
    return true;
}
bool FFieldDevices::ReadRoll(APlayerController& PC,uint64& Id,uint64& Revision,int32& Spans,int32 SpanIndex,
    double& PaidCm,double& SlackCm,int32& Number,int32& Side,bool& Installed)
{
    const auto* Runtime=FieldFor(PC);
    if (!Runtime || !Runtime->Spool || Runtime->Spool->Runs.IsEmpty()) return false;
    const auto& S=*Runtime->Spool;
    const auto& R=S.Active ? S.Active : S.Hovered ? S.Hovered : S.Runs.Last();
    if (!R || !R->Valid() || R->Driver.Get()!=&PC) return false;
    const auto& Path=R->Route();
    if (SpanIndex< -1 || SpanIndex>=Path.Count) return false;
    Id=R->Id;
    Revision=R->Closed ? R->Terminals.Seen().Revision : Path.Revision+1;
    Installed=R->Closed;
    Spans=Path.Count;
    PaidCm=SpanIndex>=0 ? Path.LengthCm[SpanIndex] : Path.TotalCm();
    SlackCm=SpanIndex>=0 ? FMath::Max(0.,PaidCm-(Path.Pins[SpanIndex+1].At-Path.Pins[SpanIndex].At).Size()) : 0.;
    Side=R->Selected;
    Number=Side>=0 ? R->Number : 0;
    return true;
}
bool FFieldDevices::RollPoint(APlayerController& PC,int32 SpanIndex,int32 Node,FVector& WorldCm)
{
    const auto* Runtime=FieldFor(PC);
    if (!Runtime || !Runtime->Spool || !Runtime->Spool->Owns(PC)) return false;
    const auto& R=*Runtime->Spool->Active;
    if (!R.Valid() || SpanIndex<0 || SpanIndex>=R.Route().Count || Node<0 || Node>12) return false;
    WorldCm=FieldCableTool::World(R.Bodies[SpanIndex].Nodes[Node]);
    return !WorldCm.ContainsNaN();
}
#endif

bool FFieldDevices::EquipCutter(APlayerController& PC)
{
    auto* R=FieldFor(PC);
    auto* Host=Cast<AHorizonController>(&PC);
    if (!R || !Host || !FieldDeviceDetail::Eligible(PC) || Host->GrappleInHand() ||
        Host->IsRefittingReel() || (R->Spool && (R->Spool->Active || R->Spool->Tool.Binding))) return false;
    const auto State=Host->LocalWalkState();
    if (!State.bReady || State.bShowcase || State.CooldownSeconds>0.f) return false;
    if (auto* Board=PC.GetWorld()->GetSubsystem<UWindwardWorkshop>();
        Board && (Board->Active(PC) || Board->WireBinding(PC))) return false;
    if (R->Machine && (!R->Machine->Valid() || R->Machine->Driver.Get()!=&PC ||
        R->Machine->Mode!=WayfinderII::EDevicePhase::Idle)) return false;
    if (!R->Spool) R->Spool=MakeShared<FFieldSpool>();
    if (!R->Spool->Tool.Equip(PC)) return false;
    R->Spool->Reader.Stow();
    R->Spool->Hovered.Reset();
    return true;
}
bool FFieldDevices::CutterHeld(APlayerController& PC)
{
    const auto* R=FieldFor(PC);
    return R && R->Spool && R->Spool->Tool.Ready(PC);
}
void FFieldDevices::StowCutter(APlayerController& PC)
{
    auto* R=FieldFor(PC);
    if (R && R->Spool && R->Spool->Tool.Owner.Get()==&PC) R->Spool->Tool.Stow();
}

static bool SelectRoll(APlayerController& PC,TSharedPtr<FFieldSpool>& Store,const TSharedPtr<FGroundMachine>& Rig,
    Ingenuity::Forge::Cable::Path::Material Material)
{
    auto* Board=PC.GetWorld()->GetSubsystem<UWindwardWorkshop>();
    const auto* Host=Cast<AHorizonController>(&PC);
    if (!Board || !Board->Active(PC) || !Host || Host->IsRefittingReel() || Host->GrappleInHand() ||
        Board->Read().Write.Status!=Ingenuity::Forge::Spatial::Result::Available ||
        (Rig && (Rig->Driver.Get()!=&PC || !Rig->Valid() || Rig->Mode!=WayfinderII::EDevicePhase::Idle))) return false;
    if (!Store) Store=MakeShared<FFieldSpool>();
    return Store->Begin(PC,Material);
}
bool FFieldDevices::PrepareCable(APlayerController& PC,const Ingenuity::Forge::Cable::Recipe& Stock)
{
    auto* R=FieldFor(PC);
    return R && Stock.Valid() && SelectRoll(PC,R->Spool,R->Machine,Stock);
}
bool FFieldDevices::PrepareWire(APlayerController& PC,Ingenuity::Forge::Copper::Grade Stock)
{
    auto* R=FieldFor(PC);
    return R && Ingenuity::Forge::Copper::StockFor(Stock).RadiusCm()>0. && SelectRoll(PC,R->Spool,R->Machine,Stock);
}
WayfinderII::FDeviceReply FFieldDevices::Adjust(APlayerController& PC,const WayfinderII::FDeviceView& Seen,bool Released)
{
    auto* R=FieldFor(PC);
    auto* Host=Cast<AHorizonController>(&PC);
    if (!R || !R->Spool || !R->Spool->Owns(PC) || !Host || Seen.Pin!=-4 ||
        !FieldDeviceDetail::Eligible(PC) || Host->GrappleInHand() || Host->IsRefittingReel() ||
        (R->Machine && (!R->Machine->Valid() || R->Machine->Mode!=WayfinderII::EDevicePhase::Idle)))
        return FieldDeviceDetail::Denied(TEXT("Cable grip lost"));
    const auto Reply=R->Spool->Active->Adjust(Seen,Released);
    if (!Reply.Accepted && R->Spool->Active->Binding==Seen.Binding)
        R->Spool->Active->ReleaseGrip();
    return Reply;
}
WayfinderII::FDeviceView FFieldDevices::Read(APlayerController& PC)
{
    auto* Runtime=FieldFor(PC);
    if (Runtime && Runtime->Spool && Runtime->Spool->Tool.Binding)
    {
        if (CutterHeld(PC)) return Runtime->Spool->Tool.Paint(PC,*Runtime->Spool,Runtime->Machine);
        StowCutter(PC);
        return {};
    }
    if (!Runtime || !FieldDeviceDetail::Eligible(PC)) return {};
    if (Runtime->Spool && Runtime->Spool->Active)
    {
        if (Runtime->Machine && (!Runtime->Machine->Valid() || Runtime->Machine->Driver.Get()!=&PC ||
            Runtime->Machine->Mode!=WayfinderII::EDevicePhase::Idle)) return {};
        return Runtime->Spool->Read(PC,Runtime->Machine);
    }
    if (auto* Board=PC.GetWorld()->GetSubsystem<UWindwardWorkshop>(); Board && Board->WireBinding(PC))
    {
        WayfinderII::FDeviceView HeldView;
        if (Runtime->Machine && (!Runtime->Machine->Valid() || Runtime->Machine->Driver.Get()!=&PC ||
            Runtime->Machine->Mode!=WayfinderII::EDevicePhase::Idle))
        {Board->CancelWire(PC,Board->WireBinding(PC));return {};}
        Board->OfferControl(PC,HeldView);
        return HeldView;
    }
    if (Runtime->Machine)
    {
        auto& Host=*Runtime->Machine;
        if (Host.Driver.Get()!=&PC || !Host.Valid()) return {};
        Host.Last=Host.Query(true);
        Host.LastActiveFrame=GFrameCounter;
        if (Host.Last.V.Relevant || Host.Mode!=WayfinderII::EDevicePhase::Idle) return Host.Last.V;
    }
    if (Runtime->Spool)
    {
        const auto CableView=Runtime->Spool->Read(PC,Runtime->Machine);
        if (CableView.Relevant) return CableView;
    }
    WayfinderII::FDeviceView Out;
    if (auto* Board=PC.GetWorld()->GetSubsystem<UWindwardWorkshop>()) Board->OfferControl(PC,Out);
    return Out;
}
WayfinderII::FDeviceReply FFieldDevices::Send(APlayerController& PC,const WayfinderII::FDeviceView& Seen,
    WayfinderII::EDeviceInput Key,bool FromWorkshop)
{
    using namespace FieldDeviceDetail;
    auto* Runtime=FieldFor(PC);
    auto* Host=Cast<AHorizonController>(&PC);
    if (!Runtime || !Host || !Eligible(PC)) return Denied(TEXT("Stand on firm ground in solo play"));
    const auto State=Host->LocalWalkState();
    if (!State.bReady || State.bShowcase || State.CooldownSeconds>0.f) return Denied(TEXT("Finish arriving first"));
    if (Runtime->Spool && Runtime->Spool->Tool.Binding)
    {
        if (!CutterHeld(PC)) {StowCutter(PC);return Denied(TEXT("Cutter unavailable"));}
        if (Seen.Pin!=-5) return Denied(TEXT("Stow the cutter first"));
        return Runtime->Spool->Tool.Send(PC,*Runtime->Spool,Runtime->Machine,Seen,Key);
    }
    if (Seen.Pin==-5) return Denied(TEXT("Equip the cutter first"));
    if (Seen.Pin==-6 && Key!=Action::Start)
    {
        auto& Spool=Runtime->Spool;
        auto* Board=PC.GetWorld()->GetSubsystem<UWindwardWorkshop>();
        if (!Spool || !Spool->Reader.InspectOnly || Spool->Active || Spool->Hovered ||
            (Board && (Board->Active(PC) || Board->WireBinding(PC))) ||
            (Runtime->Machine && (!Runtime->Machine->Valid() || Runtime->Machine->Driver.Get()!=&PC ||
                Runtime->Machine->Mode!=Phase::Idle))) return Denied(TEXT("Aim at the laid cable"));
        return Spool->Reader.Send(PC,*Spool,Runtime->Machine,Seen,Key);
    }
    if (auto* Board=PC.GetWorld()->GetSubsystem<UWindwardWorkshop>(); Board && Board->WireBinding(PC))
    {
        if (Seen.Pin!=-3 || Key!=Action::Use || Seen.Phase!=Phase::Wire ||
            Seen.Binding!=Board->WireBinding(PC) || (Runtime->Machine &&
            (Runtime->Machine->Driver.Get()!=&PC || !Runtime->Machine->Valid() || Runtime->Machine->Mode!=Phase::Idle)))
            return Denied(TEXT("Finish the workshop wire or cancel"));
        return Result(Board->UseControl(PC,Seen));
    }
    if (Runtime->Spool && (Runtime->Spool->Active || (Seen.Pin==-4 && Key!=Action::Start)))
    {
        if (Seen.Pin!=-4 || Host->GrappleInHand() || Host->IsRefittingReel())
            return Denied(TEXT("Finish the cable or cancel"));
        return Runtime->Spool->Send(PC,Runtime->Machine,Seen,Key);
    }
    if (Seen.Pin==-3 && Key!=Action::Start)
    {
        if (Key!=Action::Use) return Denied(TEXT("Use the control from the front"));
        if (Runtime->Machine)
        {
            auto& GroundRig=*Runtime->Machine;
            if (GroundRig.Driver.Get()!=&PC || !GroundRig.Valid() || GroundRig.Mode!=Phase::Idle ||
                GroundRig.Query(false).V.Relevant) return Denied(TEXT("Control obscured"));
        }
        if (auto* Board=PC.GetWorld()->GetSubsystem<UWindwardWorkshop>())
            return Result(Board->UseControl(PC,Seen));
        return Denied(TEXT("Workshop unavailable"));
    }
    if (!Runtime->Machine)
    {
        if (Key!=Action::Start) return Denied(TEXT("Start a new installation"));
        auto New=MakeShared<FGroundMachine>();
        if (!New->Create(PC)) return Denied(TEXT("Field equipment unavailable"));
        Runtime->Machine=New;
    }
    auto& Machine=*Runtime->Machine;
    if (Machine.Driver.Get()!=&PC || !Machine.Valid()) return Denied(TEXT("Installation unavailable"));
    if (Runtime->Spool && Seen.Subject && Seen.Pin==-1 && Seen.Phase==Phase::Idle &&
        (Key==Action::Move || Key==Action::Use) && Runtime->Spool->Occupied(uint32(Seen.Subject)))
    {
        const int Slot=Machine.Group.Find(uint32(Seen.Subject));
        if (Slot<0 || Key==Action::Move || (Machine.Group.Installed[Slot].Type!=Kind::Switch &&
            Machine.Group.Installed[Slot].Type!=Kind::Crank)) return Denied(TEXT("Disconnect the cable first"));
    }
    if (Key==Action::Start) return Machine.Start(FromWorkshop);
    return Machine.Send(Seen,Key);
}
void FFieldDevices::Cancel(APlayerController& PC,uint64 Binding)
{
    auto* Runtime=FieldFor(PC);
    if (!Runtime) return;
    if (Runtime->Spool) Runtime->Spool->Cancel(PC,Binding);
    if (auto* Board=PC.GetWorld()->GetSubsystem<UWindwardWorkshop>(); Board && Board->CancelWire(PC,Binding)) return;
    if (!Runtime->Machine) return;
    auto& Host=*Runtime->Machine;
    if (Host.Driver.Get()==&PC && Binding && Host.Binding==Binding) Host.Reset();
}
void FFieldDevices::Retire(APlayerController& PC)
{
    auto* Runtime=FieldFor(PC);
    if (Runtime)
        if (auto* Board=PC.GetWorld()->GetSubsystem<UWindwardWorkshop>()) Board->CancelWire(PC,Board->WireBinding(PC));
    StowCutter(PC);
    if (Runtime && ((Runtime->Machine && Runtime->Machine->Driver.Get()==&PC) ||
        (Runtime->Spool && Runtime->Spool->Runs.Num() && Runtime->Spool->Runs[0]->Driver.Get()==&PC)))
        Runtime->EndSession();
}
