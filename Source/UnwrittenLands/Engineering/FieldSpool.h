#pragma once
// Included after the field equipment host. All coordinates here are world cm.
// This transient owner never writes an island, registration or waymark.
#include "../Character/ExplorerSpool.h"
#include "CableDrag.h"
#include "CableGround.h"
#include "CableCircuit.h"
#include "CableArt.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/CapsuleComponent.h"

namespace FieldCableTool
{
namespace C=Ingenuity::Forge::Cable;
namespace S=Ingenuity::Forge::Spatial;
namespace F=Ingenuity::Forge;
using P=Ingenuity::Flex::Point;
using Mode=WayfinderII::ECableMode;
using Phase=WayfinderII::EDevicePhase;
using View=WayfinderII::FDeviceView;
using Answer=WayfinderII::FDeviceReply;
using Action=WayfinderII::EDeviceInput;
using FieldDeviceDetail::Denied;
inline P CM(FVector V) {return {V.X,V.Y,V.Z};}
inline FVector World(P V) {return {V.X,V.Y,V.Z};}
inline uint64 Key() {return (uint64(1)<<62) | FieldDeviceDetail::Fresh();}

struct Contact
{
    C::Surface Seat{};
    TWeakObjectPtr<UPrimitiveComponent> Shape;
    FTransform Pose=FTransform::Identity;
    int32 Item=INDEX_NONE;
    bool Match(const FHitResult& H) const
    {
        return Shape.IsValid() && Shape.Get()==H.GetComponent() && Shape->IsRegistered() &&
            (!Cast<UInstancedStaticMeshComponent>(Shape.Get()) || H.Item==Item) && Pose.Equals(Shape->GetComponentTransform(),.001) &&
            World(Seat.Mount.At).Equals(H.ImpactPoint,.25) &&
            FVector::DotProduct(World(Seat.Normal),H.ImpactNormal)>.998;
    }
};

struct Run
{
    explicit Run(C::Path::Material Stock):Roll(Stock,2400.) {}
    C::Draft Roll;
    C::Ends Terminals;
    C::Art Model;
    C::Drag Grab;
    std::array<Ingenuity::Flex::Span<12>,16> Bodies{};
    std::array<Contact,17> Anchors{};
    Contact Pending,Observed;
    TWeakObjectPtr<AActor> Actor;
    TWeakObjectPtr<APlayerController> Driver;
    TWeakObjectPtr<ACharacter> Walker;
    TWeakObjectPtr<AIsland> Land;
    TWeakPtr<FGroundMachine> Ground;
    FGuid Island;
    uint32 Digest=0;
    int32 Edition=0;
    TWeakObjectPtr<UMaterialInterface> Finish;
    View Last;
    uint64 Binding=Key(),Painted=GFrameCounter,Id=Key();
    double PressedAt=0.;
    int Selected=-1,Number=1,Post=-1;
    S::Stamp LayoutSeen{};
    FVector GrabOrigin{};
    FVector2D PressOffset=FVector2D::ZeroVector;
    bool Closed=false,Editing=true;
    int FirstCore=0;
    C::Pivot Socket{};
    bool CurrentStud(const C::Pivot& Stud) const
    {
        const auto Rig=Ground.Pin();
        if (!Socket.Stud || Socket!=Stud || !Rig || !Rig->Valid() || Rig->Driver!=Driver ||
            Rig->WorldSite!=Land || Rig->Group.Access.Binding!=Stud.Hit.Mount.Revision ||
            Stud.PostPin<0 || Stud.PostPin>1 || Rig->Group.Find(Stud.Stud)<0) return false;
        const auto& L=Rig->Group.Bench.C.Built;
        const int I=L.Index(Stud.Stud);
        return I>=0 && F::WireDetail::Accessible(L.Parts[I]) &&
            CM(Rig->World(L.Parts[I].Post(Stud.PostPin)))==Stud.Hit.Mount.At;
    }
    bool FreeTip(const C::Pivot& Tip) const
    {
        return Tip.Hanging && !Tip.Clip && Tip.Hit.Mount.Id && !Tip.Hit.Mount.Revision;
    }
    double SurveyDebt=0.;
    bool Valid() const
    {
        return Actor.IsValid() && Finish.IsValid() && Driver.IsValid() && Walker.IsValid() &&
            Driver->GetPawn()==Walker.Get() && Driver->HasAuthority() && Driver->IsLocalController() &&
            Driver->GetNetMode()==NM_Standalone && Actor->GetOwner()==Driver.Get() &&
            Actor->GetWorld()==Driver->GetWorld() && Land.IsValid() && Land->GetWorld()==Actor->GetWorld() &&
            Land->Ready && Land->WorldId==Island && Land->Digest==Digest && Land->AuthoredRevision==Edition &&
            !Land->IsShowcase() && Actor->GetActorTransform().Equals(FTransform::Identity,.001);
    }
    bool Open(APlayerController& PC)
    {
        auto* Scene=PC.GetWorld();
        TActorIterator<AIsland> It(Scene);
        if (!It) return false;
        AIsland* Site=*It;
        ++It;
        if (It || !Site->WorldId.IsValid() || !Site->Ready || Site->IsShowcase()) return false;
        Finish=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/UnwrittenLands/Equipment/M_FieldFinish.M_FieldFinish"));
        if (!Finish.IsValid()) return false;
        FActorSpawnParameters Params;
        Params.ObjectFlags|=RF_Transient;
        Params.Owner=&PC;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Actor=Scene->SpawnActor<AActor>(AActor::StaticClass(),FTransform::Identity,Params);
        if (!Actor.IsValid()) return false;
        auto* Root=NewObject<USceneComponent>(Actor.Get());
        Actor->SetRootComponent(Root);
        Root->RegisterComponent();
        Land=Site; Island=Site->WorldId; Digest=Site->Digest; Edition=Site->AuthoredRevision;
        Driver=&PC; Walker=PC.GetCharacter();
        return Root->IsRegistered() && Valid();
    }
    bool Carrying=false;
    void PutAway()
    {
        if (Carrying && Driver.IsValid()) ExplorerSpool::Stow(*Driver.Get(),Id);
        Carrying=false;
    }
    void Destroy()
    {
        PutAway();
        Model.Clear();
        if (Actor.IsValid()) Actor->Destroy();
        Actor.Reset();
    }
    const C::Path& Route() const {return Closed ? *Terminals.Routed() : Roll.Read();}
    // Measured stock on the ground only. The reel owner adds the exposed
    // lead to the hand once. A rejected drag falls back to the laid path.
    bool FeedPoint(double& PaidCm,FVector& EndWorldCm) const
    {
        PaidCm=0.; EndWorldCm=FVector::ZeroVector;
        if (Closed || !Editing || !Valid()) return false;
        const auto* Preview=Grab.Preview();
        const auto& Path=Preview ? *Preview : Route();
        if (Path.Ticket!=Id || Path.Count<0 || Path.Count>C::Path::Max) return false;
        const auto End=World(Path.Pins[Path.Count].At);
        const double Total=Path.TotalCm();
        if (End.ContainsNaN() || !FMath::IsFinite(Total) || Total<0. || Total>2400.+1.e-8) return false;
        PaidCm=Total; EndWorldCm=End;
        return true;
    }
    int Count() const
    {
        const auto* Stock=std::get_if<C::Recipe>(&Route().Stock);
        return Stock ? int(Stock->Count) : 1;
    }
    FCollisionQueryParams Filter() const
    {
        FCollisionQueryParams Q(SCENE_QUERY_STAT(CablePlace),false);
        Q.AddIgnoredActor(Walker.Get());
        Q.AddIgnoredActor(Actor.Get());
        return Q;
    }
    bool Hit(FVector A,FVector B,FHitResult& H) const
    {
        auto* Scene=Actor->GetWorld();
        const auto Q=Filter();
        FHitResult Other;
        const bool One=Scene->LineTraceSingleByChannel(H,A,B,ECC_Visibility,Q);
        if (Scene->LineTraceSingleByChannel(Other,A,B,ECC_Pawn,Q) && (!One || Other.Time<H.Time)) H=Other;
        return H.bBlockingHit && !H.bStartPenetrating;
    }
    bool Sight(FVector Camera,FVector Point,bool Placement=false) const
    {
        const FVector Eye=Walker->GetPawnViewLocation();
        if (Point.ContainsNaN() || (!Placement && (Point-Eye).Size()>FieldDeviceDetail::Reach)) return false;
        if (Socket.Stud)
        {
            const auto Rig=Ground.Pin();
            return Rig && Rig->Valid() && Rig->Visible(Camera,Point);
        }
        for (FVector From:{Camera,Eye})
        {
            FHitResult H;
            if (Hit(From,Point,H) && !H.ImpactPoint.Equals(Point,.25)) return false;
            if (H.bStartPenetrating) return false;
        }
        return true;
    }
    bool Survey(FVector Camera,FVector Dir,Contact& Out) const
    {
        FHitResult H;
        if (!Hit(Camera,Camera+Dir*FieldDeviceDetail::SurveyCm,H) ||
            !H.GetComponent() || !H.GetComponent()->IsRegistered() || !H.ImpactNormal.IsNormalized() ||
            !Sight(Camera,H.ImpactPoint,true)) return false;
        auto* Body=H.GetComponent();
        const bool Tree=Body==Land->WildwoodCarrier();
        if (Tree && H.Item<0) return false;
        // A new anchor is a wiring saddle only. It is never a tether grant.
        if (!Tree && !Cast<UGenesisTerrain>(Body) && Body->GetOwner()!=Land.Get() &&
            (Body->Mobility!=EComponentMobility::Static || Cast<APawn>(Body->GetOwner()))) return false;
        Out.Shape=Body; Out.Item=H.Item; Out.Pose=Body->GetComponentTransform();
        Out.Seat={{Key(),Id,CM(H.ImpactPoint)},CM(H.ImpactNormal),Tree};
        return true;
    }
    const Contact* Find(uint64 Which) const
    {
        if (Pending.Seat.Mount.Id==Which) return &Pending;
        for (const auto& A:Anchors) if (A.Seat.Mount.Id==Which) return &A;
        return nullptr;
    }
    bool Current(const C::Support& Mount) const
    {
        const auto* Saved=Find(Mount.Id);
        if (!Saved || Saved->Seat.Mount!=Mount || !Saved->Shape.IsValid()) return false;
        const auto Point=World(Mount.At),Delta=World(Saved->Seat.Normal)*2.;
        FHitResult H;
        return Hit(Point+Delta,Point-Delta,H) && Saved->Match(H);
    }
    bool Current(const C::Surface& Seat) const
    {
        const auto* A=Find(Seat.Mount.Id);
        return A && A->Seat==Seat && Current(Seat.Mount);
    }
    bool Clear(P A,P B,double Radius) const
    {
        return SweepLink(A,B,Radius,SupportForSweep());
    }
private:
    // Valid only during a synchronous game-thread sweep. No cached support
    // between simulation steps, tool commands or changes of ownership.
    TSharedPtr<FGroundMachine> SupportForSweep() const
    {
        if (Socket.Stud && CurrentStud(Socket)) return Ground.Pin();
        return {};
    }
    bool SweepLink(P A,P B,double Radius,const TSharedPtr<FGroundMachine>& Rig) const
    {
        const auto Ball=FCollisionShape::MakeSphere(float(std::max(.05,Radius-.04)));
        auto* Scene=Actor->GetWorld();
        auto Q=Filter();
        if (Socket.Stud)
        {
            // A binding post is inside its stand's conservative placement
            // box. Exclude just that box, only forward of the physical case,
            // mast and live axle. Belt, other stands and world stay solid.
            if (!Rig) return false;
            const int Slot=Rig->Group.Find(Socket.Stud);
            const auto& L=Rig->Group.Bench.C.Built;
            const auto& Body=L.Parts[L.Index(Socket.Stud)];
            const double Face=Body.Pos.X-.5*Body.Length-Radius-.1;
            if (Rig->Local(World(A)).X>Face || Rig->Local(World(B)).X>Face) return false;
            if (Body.Type==F::Kind::Generator)
            {
                const auto From=Rig->Local(World(A))-Body.Pos;
                const auto To=Rig->Local(World(B))-Body.Pos;
                double Lo=0.,Hi=1.;
                if (F::WireDetail::Clip(From.Y,To.Y-From.Y,3.+Radius,Lo,Hi) &&
                    F::WireDetail::Clip(From.Z,To.Z-From.Z,3.+Radius,Lo,Hi)) return false;
            }
            Q.AddIgnoredComponent(Rig->Feet[Slot].Case.Get());
        }
        return !Scene->SweepTestByChannel(World(A),World(B),FQuat::Identity,ECC_Visibility,Ball,Q) &&
            !Scene->SweepTestByChannel(World(A),World(B),FQuat::Identity,ECC_Pawn,Ball,Q);
    }
public:
    const Ingenuity::Flex::Span<12>* Kept(const C::Path& Path,int I) const
    {
        return Model.RetainsSpan(Path,I) ? &Bodies[I] : nullptr;
    }
    using Pay=C::GroundLay::Pay;
    bool BedSpan(C::Path& Path,int I,Pay Mode0,const Contact* Tip=nullptr) const
    {
        if (!Path.Plain(I) || !Path.Plain(I+1)) return !Path.Beds[I];
        auto End=[&](int K)
        {
            const auto Id0=Path.Pins[K].Hit.Mount.Id;
            return Tip && Tip->Seat.Mount.Id==Id0 ? Tip : Find(Id0);
        };
        const auto* A=End(I);
        const auto* B=End(I+1);
        if (!A || !B || !A->Shape.IsValid() || !B->Shape.IsValid()) return false;
        auto Member=[](const Contact& Anchor,const UPrimitiveComponent* Shape,int32 Item)
        {
            return Shape && Shape==Anchor.Shape.Get() && Shape->IsRegistered() &&
                Anchor.Pose.Equals(Shape->GetComponentTransform(),.001) &&
                (!Cast<UInstancedStaticMeshComponent>(Shape) || Anchor.Item==Item);
        };
        const bool Terrain=Cast<UGenesisTerrain>(A->Shape.Get()) && Cast<UGenesisTerrain>(B->Shape.Get()) &&
            A->Shape->GetOwner()==Land.Get() && B->Shape->GetOwner()==Land.Get();
        // Across unlike supports keep the free-span solver and its two
        // channel sweeps. Never bridge onto an unrelated prop as a floor.
        if (!Terrain && !Member(*A,B->Shape.Get(),B->Item)) return !Path.Beds[I];
        auto Owned=[&](const FHitResult& H)
        {
            auto* Surface=H.GetComponent();
            return H.bBlockingHit && Surface && Surface->IsRegistered() && H.ImpactNormal.IsNormalized() &&
                H.ImpactNormal.Z>=.70711 && Surface!=Land->WildwoodCarrier() &&
                (Terrain ? Cast<UGenesisTerrain>(Surface) && Surface->GetOwner()==Land.Get() :
                    Member(*A,Surface,H.Item));
        };
        const double R=Path.RadiusCm();
        const double Search=FMath::Clamp(4.+.18*Path.LengthCm[I],6.,65.);
        auto ReadHeight=[&](P At,double& Z,P& Normal)
        {
            const FVector Raise=FVector::UpVector*Search;
            FHitResult H;
            if (!Hit(World(At)+Raise,World(At)-Raise,H) || !Owned(H)) return false;
            Z=H.ImpactPoint.Z+(R+.012)/H.ImpactNormal.Z;
            Normal=CM(H.ImpactNormal);
            return true;
        };
        const auto Sphere=FCollisionShape::MakeSphere(float(std::max(.05,R-.04)));
        const auto Q=Filter();
        auto Probe=[&](P From,P To,double& U)
        {
            U=1.;
            bool Free=true;
            for (auto Channel:{ECC_Visibility,ECC_Pawn})
            {
                FHitResult H;
                if (!Actor->GetWorld()->SweepSingleByChannel(H,World(From),World(To),FQuat::Identity,Channel,Sphere,Q))
                    continue;
                if (!Owned(H)) {U=-1.;return false;}
                Free=false;
                // Closest horizontal projection of the terrain witness.
                const P D=To-From;
                const double Den=D.X*D.X+D.Y*D.Y;
                const P Gap=CM(H.ImpactPoint)-From;
                U=std::min(U,Den>1.e-9 ? std::clamp((D.X*Gap.X+D.Y*Gap.Y)/Den,0.,1.) : .5);
            }
            return Free;
        };
        return C::GroundLay::Fit(Path,I,Mode0,ReadHeight,Probe);
    }
    bool Drape(C::Path& Path,int I,double Balance) const
    {
        const bool Free=I && Path.Beds[I-1] && Bodies[I-1].Nodes==Path.Beds[I-1]->Nodes;
        return C::GroundLay::Append(Path,I,Balance,Free,*this);
    }
    bool Reshape(C::Path& Path,int I,bool Holding) const
    {
        return C::GroundLay::Adjust(Path,I,Route().LengthCm[I],Holding,*this);
    }
    bool Install(uint64 Ticket,const C::Path& Cut)
    {
        if (Closed || Ticket!=Id || !Terminals.Lay(Id,Cut,*this)) return false;
        Closed=true;
        return true;
    }
    bool Refit(const C::Path& Path)
    {
        if (!Path.Count) return Model.Start(Actor->GetRootComponent(),Finish.Get(),Path);
        // A grip freezes integration. Preserve the actual motion of unaffected spans.
        for (int I=0;I<Path.Count;++I)
            if (!Model.RetainsSpan(Path,I) && !Path.Seed(I,Bodies[I]))
            {Model.Clear();return false;}
        return Model.Draw(Actor->GetRootComponent(),Finish.Get(),Path,Bodies,Closed ? &Terminals : nullptr);
    }
    void KeepAnchors()
    {
        std::array<Contact,17> Next{};
        const auto& Path=Route();
        for (int I=0;I<=Path.Count;++I)
            if (const auto* A=Find(Path.Pins[I].Hit.Mount.Id)) Next[I]=*A;
        Anchors=Next;
        Pending={};
    }
    P WorldPoint(F::Vec V) const
    {
        const auto Rig=Ground.Pin();
        return Rig ? CM(Rig->World(V)) : P{};
    }
    double SpliceCm(int Side,int Core,P Hub) const
    {
        C::Art::Trace Curve{};
        if (!Valid() || !Closed || !C::Art::TraceTail(Route(),Side,Core,Hub,Curve)) return -1.;
        const double Radius=F::Copper::StockFor(Terminals.Gauge(Core)).RadiusCm();
        double Cm=0.;
        for (int I=1;I<=10;++I)
        {
            if (!Clear(Curve[I-1],Curve[I],Radius)) return -1.;
            Cm+=(Curve[I]-Curve[I-1]).Size();
        }
        return Cm;
    }
    double MeasureCm(const C::Support& Bank,int Core,const F::Part& Part,int Pin,FString* Why=nullptr) const
    {
        const auto& Path=Route();
        const int Side=Path.Pins[0].Hit.Mount.Id==Bank.Id ? 0 : 1;
        const P Tip=WorldPoint(Part.Post(Pin));
        std::array<P,11> Curve;
        if (!C::Art::TraceTail(Path,Side,Core,Tip,Curve)) return -1.;
        // Footing boxes include the posts. Only the receiving stand is
        // exempt from its own broad-phase box on the final approach.
        const auto Rig=Ground.Pin();
        if (!Rig) return -1.;
        const int Slot=Rig->Group.Find(Part.Id);
        if (Slot<0 || !Rig->Feet[Slot].Case.IsValid()) return -1.;
        auto Q=Filter();
        Q.AddIgnoredComponent(Rig->Feet[Slot].Case.Get());
        const auto Ball=FCollisionShape::MakeSphere(float(F::Copper::StockFor(
            Terminals.Gauge(Core)).RadiusCm()-.04));
        for (int I=1;I<=10;++I)
        {
            const auto A=World(Curve[I-1]),B=World(Curve[I]);
            for (auto Channel:{ECC_Visibility,ECC_Pawn})
            {
                if (!Actor->GetWorld()->SweepTestByChannel(A,B,FQuat::Identity,Channel,Ball,Q)) continue;
                // Identify a blocker only on a failed candidate. Never
                // substitute this diagnostic for the physical veto.
                if (Why)
                {
                    *Why=TEXT("Something blocks the lead path");
                    FHitResult Hit;
                    if (Actor->GetWorld()->SweepSingleByChannel(Hit,A,B,FQuat::Identity,Channel,Ball,Q) &&
                        Hit.GetComponent())
                    {
                        if (Hit.GetComponent()==Rig->BeltGuard.Get()) *Why=TEXT("The drive belt blocks this lead");
                        else if (Cast<UGenesisTerrain>(Hit.GetComponent())) *Why=TEXT("The lead would pass through the ground");
                        for (int J=0;J<Rig->Group.Count;++J) if (Hit.GetComponent()==Rig->Feet[J].Case.Get())
                        {
                            const auto& Stand=Rig->Group.Installed[J];
                            *Why=FString::Printf(TEXT("%s %u blocks this lead"),
                                UTF8_TO_TCHAR(F::Name(Stand.Type)),Stand.Item);
                            break;
                        }
                    }
                }
                return -1.;
            }
        }
        return C::Art::TailCm(Path,Side,Core,Tip);
    }
    // The diagnostic belongs only to this attempted post, never the
    // installation or the next ticket. Use the same endpoint resolver.
    struct TrialLead
    {
        const Run& Wire;
        FString& Why;
        bool CurrentStud(const C::Pivot& S0) const {return Wire.CurrentStud(S0);}
        bool Current(const C::Support& S0) const {return Wire.Current(S0);}
        bool FreeTip(const C::Pivot& Tip) const {return Tip.Hanging && !Tip.Clip && Tip.Hit.Mount.Id && !Tip.Hit.Mount.Revision;}
        P WorldPoint(F::Vec V) const {return Wire.WorldPoint(V);}
        double MeasureCm(const C::Support& Bank,int Core,const F::Part& Part,int Pin) const
        {
            return Wire.MeasureCm(Bank,Core,Part,Pin,&Why);
        }
    };
    bool Ray(FVector& Camera,FVector& Direction) const
    {
        return Valid() && FieldDeviceDetail::Eligible(*Driver.Get()) &&
            GazeInteraction::Centre(*Driver.Get(),Camera,Direction) && Direction.IsNormalized() &&
            !Camera.ContainsNaN();
    }
    static void Allow(View& V,const TCHAR* Text) {V.Allowed=true;V.Verb=Text;V.Reason.Reset();}
    static void Describe(View& V,const C::Path& Path,int I)
    {
        const double Chord=(Path.Pins[I+1].At-Path.Pins[I].At).Size();
        V.Cable->SlackCm=FMath::Max(0.,Path.LengthCm[I]-Chord);
        V.Cable->LengthCm=Path.LengthCm[I];
    }
    C::Pixel Centre{};
    bool SpanAt(FVector Camera,FVector Direction,C::Drag& Pick)
    {
        if (!Route().Count) return false;
        FVector2D Cross;
        if (!Driver->ProjectWorldLocationToScreen(Camera+Direction*120.,Cross,true)) return false;
        Centre={Cross.X,Cross.Y};
        const FVector Up=Direction.Rotation().RotateVector(FVector::UpVector);
        auto Project=[&](P V,bool Measure)
        {
            FVector2D Pixel,Adjacent;
            const FVector A=World(V);
            const double Depth=(A-Camera).Dot(Direction);
            if (Depth<1. || !Driver->ProjectWorldLocationToScreen(A,Pixel,true)) return C::Projected{};
            if (!Measure) return C::Projected{Pixel.X,Pixel.Y,Depth,Depth,1.};
            if (!Driver->ProjectWorldLocationToScreen(A+Up,Adjacent,true)) return C::Projected{};
            return C::Projected{Pixel.X,Pixel.Y,Depth,Depth,1./FMath::Max(.001,(Adjacent-Pixel).Size())};
        };
        return Pick.PressScreen(Route(),Bodies,Centre,9.,Project) && Sight(Camera,World(Pick.Selection()->At),true);
    }
    double BankGap=0.,BankDepth=0.;
    int BankAt(FVector Camera,FVector Dir,int& Core)
    {
        int Index=-1;
        BankGap=6.; BankDepth=1.e10;
        for (int Side=0;Side<2;++Side) for (int N=0;N<=Count();++N)
        {
            if (Route().Pins[Side ? Route().Count : 0].Stud) continue;
            const auto A=N ? World(C::Art::Tip(Route(),Side,N)) : World(Terminals.Bank(Side)->At);
            const auto D=A-Camera;
            const double Along=D.Dot(Dir),Gap=(D-Dir*Along).Size();
            if (Along>0. && (Gap<BankGap || (Gap==BankGap && Along<BankDepth)) && Sight(Camera,A))
            {Index=Side;Core=N ? N : 1;BankGap=Gap;BankDepth=Along;}
        }
        return Index;
    }
    int BankHit=-1,CoreHit=1;
    View Read()
    {
        FVector Camera,Dir;
        const bool Ready=Ray(Camera,Dir);
        View V;
        V.Binding=Binding; V.Ticket=Key(); V.Pin=-4;
        V.Phase=Editing ? Phase::Wire : Phase::Idle;
        V.Revision=Closed ? Terminals.Seen().Revision : Route().Revision+1;
        V.Relevant=Editing;
        V.Part=Count()==1 ? TEXT("Field wire") : TEXT("Field cable");
        V.Cable.Emplace();
        auto& Info=V.Cable.GetValue();
        Info.Count=Count();
        Info.Mode=Closed ? Mode::Terminal : Grab.Selection() ? Mode::Adjust : Route().Ticket ? Mode::Run : Mode::Start;
        Info.LengthCm=Route().TotalCm();
        if (!Closed)
        {
            const auto* Draft=Grab.Preview();
            const double Additional=Draft ? Draft->TotalCm()-Route().TotalCm() : 0.;
            V.Part+=FString::Printf(TEXT("    %.2f m left"),.01*FMath::Max(0.,Roll.RemainingCm()-Additional));
        }
        if (!Ready) {V.Reason=TEXT("Stand still with a clear view");return V;}
        if (Closed)
        {
            Post=-1;
            BankHit=BankAt(Camera,Dir,CoreHit);
            if (BankHit>=0)
            {
                V.Relevant=true; V.Subject=uint64(BankHit+1);
                V.AimCm=World(C::Art::Tip(Route(),BankHit,CoreHit));
                const bool Chosen=Editing && Selected>=0;
                Info.Number=Chosen ? Number : CoreHit;
                Info.Endpoint=(Chosen ? Selected : BankHit) ? TEXT("B") : TEXT("A");
                Allow(V,TEXT("Select this end"));
                V.Verb=FString::Printf(TEXT("Select end %s, core %d"),BankHit ? TEXT("B") : TEXT("A"),CoreHit);
            }
            else if (!Editing) return {};
            else V.Reason=TEXT("Look at a coloured end");
            if (Selected>=0 && BankHit<0)
            {
                const auto* Tail=Terminals.Read(Selected,Number);
                Info.Connected=Tail->PartId!=0;
                const auto Start=World(C::Art::Tip(Route(),Selected,Number));
                V.OriginCm=Start;
                Info.Number=Number;
                Info.Endpoint=Selected ? TEXT("B") : TEXT("A");
                if (BankHit<0)
                {
                    V.Reason=Tail->PartId ? TEXT("Connected. Disconnect before moving") : TEXT("Aim at another cable end or a field post");
                    if (F::IsJoint(Tail->PartId))
                    {
                        V.Reason=FString::Printf(TEXT("Joint %u   Aim at another end to branch"),Tail->PartId-F::JointBase);
                        V.Subject=Tail->PartId; V.AimCm=World(Tail->Post);
                    }
                    auto Rig=Ground.Pin();
                    if (Rig && Rig->Valid() && Tail->PartId && !F::IsJoint(Tail->PartId))
                    {
                        LayoutSeen=Rig->Group.Bench.View.Seen;
                        V.Subject=Tail->PartId; V.AimCm=World(Tail->Post); Post=Tail->Pin;
                        V.Part=FString::Printf(TEXT("Connected to post %d"),Post);
                    }
                    const bool CanReach=!Tail->PartId && Sight(Camera,Start);
                    if (!Tail->PartId && !CanReach) V.Reason=TEXT("Keep the selected cable end in sight and within reach");
                    if (Rig && Rig->Valid() && Rig->Mode==Phase::Idle && CanReach)
                    {
                        const auto& Group=Rig->Group;
                        const auto& L=Group.Bench.C.Built;
                        const auto Pick=S::Nearest(L,Rig->Local(Camera),
                            FieldDeviceDetail::LocalPoint(Rig->Base.InverseTransformVectorNoScale(Dir)));
                        const int Slot=Group.Find(Pick.Item),I=L.Index(Pick.Item);
                        if (Pick.Pin>=0 && I>=0 && Slot>=0)
                        {
                            const auto A=Rig->World(L.Parts[I].Post(Pick.Pin));
                            if (Rig->Visible(Camera,A) && HomeField::ControlAccess(*Land.Get(),*Walker.Get(),
                                Rig->Supports[Slot],*Rig->Actor.Get(),350.)==HomeField::EBlock::None)
                            {
                                LayoutSeen=Group.Bench.View.Seen;
                                Post=Pick.Pin;
                                V.Subject=Pick.Item;V.AimCm=A;
                                auto Candidate=Terminals;
                                TrialLead Preview{*this,V.Reason};
                                V.Reason=TEXT("Check the selected end and post");
                                if (Group.Editing(LayoutSeen).Status!=S::Result::Available)
                                    V.Reason=TEXT("Stop the rig before connecting a lead");
                                else if (Candidate.Set(Candidate.Seen(),L,Selected,Number,Pick.Item,Post,Preview))
                                {
                                    Allow(V,TEXT("Connect conductor"));
                                    V.Part=FString::Printf(TEXT("%s   Post %d"),UTF8_TO_TCHAR(F::Name(L.Parts[I].Type)),Post);
                                }
                            }
                            else
                            {
                                V.Reason=TEXT("Move closer with a clear view of the post");
                            }
                        }
                    }
                }
            }
            if (Info.Number)
            {
                static const TCHAR* Colours[]={TEXT("Red"),TEXT("Blue"),TEXT("Green"),TEXT("Yellow"),
                    TEXT("Black"),TEXT("White"),TEXT("Orange"),TEXT("Violet")};
                Info.AreaMM2=F::Copper::StockFor(Terminals.Gauge(Info.Number)).AreaMM2;
                if (const auto* Spec=std::get_if<C::Recipe>(&Route().Stock))
                    Info.Colour=Colours[int(Spec->Cores[Info.Number-1].Color)];
                else if (Socket.Stud) Info.Colour=Socket.Signal ? TEXT("Red") : TEXT("Blue");
                else Info.Colour=TEXT("Single");
            }
            return V;
        }
        if (const auto* G=Grab.Selection())
        {
            V.Subject=G->Span+1;V.OriginCm=GrabOrigin;V.AimCm=GrabOrigin;
            Describe(V,Grab.Preview() ? *Grab.Preview() : Route(),G->Span);
            Allow(V,Grab.Holding() ? TEXT("Release to set slack") : TEXT("Hold to adjust"));
            return V;
        }
        Observed={};
        const bool GroundHit=Survey(Camera,Dir,Observed);
        C::Drag Pick;
        if (SpanAt(Camera,Dir,Pick))
        {
            const auto& G=*Pick.Selection();
            V.Subject=G.Span+1;V.AimCm=World(G.At);V.OriginCm=V.AimCm;
            Info.CanAdjust=true;
            Describe(V,Route(),G.Span);
            Allow(V,GroundHit ? TEXT("Insert point or hold to adjust") : TEXT("Hold to adjust slack"));
            return V;
        }
        if (Route().Ticket) V.OriginCm=World(Route().Pins[Route().Count].At);
        if (!GroundHit) {V.Reason=TEXT("Aim at visible ground, rock or a tree");return V;}
        V.AimCm=World(Observed.Seat.Mount.At);
        V.Subject=Observed.Seat.Mount.Id;
        C::Pivot Seat;
        if (!C::Seat(Observed.Seat,Route().RadiusCm(),Seat)) return V;
        if (Route().Count>=C::Path::Max) {V.Reason=TEXT("Span limit reached. Cut here");return V;}
        if (Route().Ticket && (Route().Pins[Route().Count].At-Seat.At).Size()>Roll.RemainingCm())
        {V.Reason=TEXT("Not enough cable left");return V;}
        Allow(V,Seat.Clip ? TEXT("Fit cable clip") : Route().Ticket ? TEXT("Lay ground point") : TEXT("Start roll"));
        return V;
    }
    void ShowRoll()
    {
#if UE_BUILD_DEVELOPMENT
        // Only open drafts presented to the owning player can draw a reel.
        // Splits and staged replacements never pass through this branch.
        if (Closed || !Editing || !Valid()) {PutAway();return;}
        auto& PC=*Driver.Get();
        if (!Carrying)
        {
            const auto Coat=Count()==1 ? FLinearColor(.89f,.199f,.022f,.60f) : FLinearColor(.027f,.055f,.061f,.66f);
            Carrying=ExplorerSpool::Equip(PC,Id,Route().RadiusCm(),Coat);
            if (!Carrying) return;
        }
        FVector End;
        double Paid=0.;
        const bool Point=FeedPoint(Paid,End);
        if ((!Point && Route().Ticket) || !ExplorerSpool::Feed(PC,Id,Paid,Point ? &End : nullptr))
            PutAway();
#endif
    }
    View Paint()
    {
        if (Painted==GFrameCounter && Last.Ticket && Last.Binding==Binding) return Last;
        Last=Read();
        if (!Closed) ShowRoll();
        Painted=GFrameCounter;
        return Last;
    }
    bool Matches(const View& Seen) const
    {
        if (!Valid() || GFrameCounter-Painted>1 || !FieldDeviceDetail::Same(Seen,Last) ||
            !Seen.Cable.IsSet() || !Last.Cable.IsSet()) return false;
        return Seen.Binding==Binding && Seen.Cable->Mode==Last.Cable->Mode &&
            Seen.Cable->CanAdjust==Last.Cable->CanAdjust && Seen.Cable->Number==Last.Cable->Number &&
            Seen.Cable->Count==Last.Cable->Count && Seen.Cable->Endpoint==Last.Cable->Endpoint &&
            Seen.Revision==(Closed ? Terminals.Seen().Revision : Route().Revision+1);
    }
    bool Anchored() const
    {
        const auto& Path=Route();
        if (Path.Ticket) for (int I=0;I<=Path.Count;++I) if (!Path.Present(*this,I)) return false;
        return true;
    }
    Answer Adjust(const View& Seen,bool Released)
    {
        FVector Camera,Dir;
        const auto* G=Grab.Selection();
        if (!G || !Matches(Seen) || Seen.Subject!=uint64(G->Span+1) || !Ray(Camera,Dir) ||
            !Sight(Camera,GrabOrigin,true) || !Anchored()) return Denied(TEXT("Cable grip lost"));
        Last={};
        FVector2D Cursor,Held;
        if (!Driver->ProjectWorldLocationToScreen(Camera+Dir*120.,Cursor,true) ||
            !Driver->ProjectWorldLocationToScreen(GrabOrigin,Held,true)) return Denied(TEXT("Grip left view"));
        const C::Pixel Pointer{Centre.X+Cursor.X-Held.X-PressOffset.X,Centre.Y+Cursor.Y-Held.Y-PressOffset.Y};
        const double Age=Driver->GetWorld()->GetTimeSeconds()-PressedAt;
        const C::Surface* Where=Pending.Shape.IsValid() ? &Pending.Seat : nullptr;
        if (Released)
        {
            const bool Changed=Grab.Release(Roll,Age,Pointer,Where,*this);
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
            UE_LOG(LogTemp,Display,TEXT("CABLE_RELEASE id=%llu age=%.8f held=%d changed=%d spans=%d"),
                Id,Age,int(Age>=C::Drag::HoldSeconds),int(Changed),Route().Count);
#endif
            if (Changed) KeepAnchors();
            Pending={};
            if (!Refit(Route())) return Denied(TEXT("Cannot display the cable"));
            return {true,Changed ? TEXT("Cable set") : TEXT("Route unchanged")};
        }
        if (Grab.Update(Roll,Age,Pointer,Where,*this))
        {
            if (!Refit(*Grab.Preview())) return Denied(TEXT("Cannot preview the cable"));
        }
        else if (!Refit(Route())) return Denied(TEXT("Cannot display the cable"));
        return {true,TEXT("Adjusting"),true};
    }
    Answer Lay(const View& Seen,Action Cmd)
    {
        FVector Camera,Dir;
        if (!Ray(Camera,Dir) || !Anchored()) return Denied(TEXT("Surface lost"));
        if (Cmd==Action::Wire)
        {
            if (!Route().Count || !Sight(Camera,World(Route().Pins[Route().Count].At),true))
                return Denied(TEXT("Keep the last point in sight"));
            if (!Roll.Finish(Id,*this)) return Denied(TEXT("Lay a clear span first"));
            PutAway();
            Selected=1; Number=1;
            Binding=Key();
            if (!Refit(Route())) return Denied(TEXT("Could not display ends"));
            return {true,TEXT("Run finished. Aim at a cable tip or a post")};
        }
        if (!Seen.Allowed || Cmd!=Action::Use) return Denied(TEXT("Aim at a clear surface"));
        if (Seen.Cable->CanAdjust)
        {
            if (!SpanAt(Camera,Dir,Grab) || Seen.Subject!=uint64(Grab.Selection()->Span+1) ||
                !Seen.AimCm.Equals(World(Grab.Selection()->At),2.))
            {Grab.Cancel();return Denied(TEXT("Aim at the same span"));}
            Pending={};
            Contact Live;
            if (Survey(Camera,Dir,Live) && Observed.Shape.IsValid() && Live.Shape==Observed.Shape &&
                Live.Item==Observed.Item && World(Observed.Seat.Mount.At).Equals(World(Live.Seat.Mount.At),2.) &&
                CurrentCandidate(Observed)) Pending=Observed;
            GrabOrigin=Seen.AimCm;
            FVector2D Anchor;
            if (!Driver->ProjectWorldLocationToScreen(GrabOrigin,Anchor,true))
            {Grab.Cancel();Pending={};return Denied(TEXT("Grip out of view"));}
            PressOffset=FVector2D(Centre.X,Centre.Y)-Anchor;
            PressedAt=Driver->GetWorld()->GetTimeSeconds();
            return {true,TEXT("Grip secured"),true};
        }
        Contact Live;
        if (!Survey(Camera,Dir,Live) || !Observed.Shape.IsValid() || Live.Shape!=Observed.Shape ||
            Live.Item!=Observed.Item || Seen.Subject!=Observed.Seat.Mount.Id ||
            !Seen.AimCm.Equals(World(Live.Seat.Mount.At),2.)) return Denied(TEXT("Aim at the same point"));
        Pending=Observed;
        const bool Accepted=Route().Ticket ? Roll.Place(Id,Pending.Seat,0.,*this) :
            Roll.Begin(Id,Pending.Seat,*this);
        if (!Accepted) {Pending={};return Denied(TEXT("Clear the span or place a closer point"));}
        KeepAnchors();
        if (!Refit(Route())) return Denied(TEXT("Cannot display the cable"));
        return {true,TEXT("Point set")};
    }
    bool CurrentCandidate(const Contact& A) const
    {
        const auto Point=World(A.Seat.Mount.At),Delta=World(A.Seat.Normal)*2.;
        FHitResult H;
        return Hit(Point+Delta,Point-Delta,H) && A.Match(H);
    }
    void ReleaseGrip()
    {
        if (!Grab.Selection()) return;
        Grab.Cancel();Pending={};
        if (Valid()) Refit(Route());
    }
    bool Connected(uint32 Which=0,bool IncludeJoints=false) const
    {
        if (Closed) for (int I=1;I<=Count();++I) for (int Side=0;Side<2;++Side)
        {
            const auto Item=Terminals.Read(Side,I)->PartId;
            if (Item && (IncludeJoints || !F::IsJoint(Item)) && (!Which || Which==Item)) return true;
        }
        return false;
    }
    bool Append(const F::Layout& L,std::array<F::Wire,F::Train::MaxCores>& Out,int& N)
    {
        if (!Connected(0,true)) return true;
        std::array<F::Wire,6> Wires{};
        int Used=0;
        if (!C::Collect(Terminals,L,*this,Wires,Used) || N+Used>F::Train::MaxCores) return false;
        int K=0;
        for (int I=1;I<=Count();++I)
        {
            if (!Terminals.Read(0,I)->PartId || !Terminals.Read(1,I)->PartId) continue;
            if (K>=Used) return false;
            Out[N]=Wires[K++];
            // Sibling cuts retain the same stock slots. A reconnected
            // sibling needs a distinct live branch in this graph build.
            unsigned Slot=unsigned(FirstCore+I);
            for (int Retry=0;Retry<F::Train::MaxCores;++Retry)
            {
                bool UsedHere=false;
                for (int J=0;J<N;++J) if (Out[J].Id==F::Train::CoreBase+Slot) UsedHere=true;
                if (!UsedHere) break;
                Slot=Slot%F::Train::MaxCores+1;
            }
            Out[N++].Id=F::Train::CoreBase+Slot;
        }
        return K==Used;
    }
    // A single simulation per jacket. A cosmetic displacement can never
    // alter paid length, endpoint continuity or the circuit's resistance.
    double Debt=0.;
    void Move(double Dt)
    {
        const auto& Path=Route();
        if (Grab.Selection() || !Path.Count) return;
        Debt+=Dt;
        if (Debt<1./30.) return;
        const double Step=std::min(.05,Debt);
        Debt=0.;
        const auto* Capsule=Walker->GetCapsuleComponent();
        const auto Radius=Capsule->GetScaledCapsuleRadius();
        const auto Half=Capsule->GetScaledCapsuleHalfHeight()-Radius;
        const auto CentreCm=CM(Capsule->GetComponentLocation());
        const double R=Path.RadiusCm();
        P Air{};
        if (const auto Rig=Ground.Pin())
            Air=CM(Rig->Base.TransformVectorNoScale(World(Rig->Breeze)));
        bool Changed=false;
        for (int I=0;I<Path.Count;++I)
        {
            auto& Body=Bodies[I];
            const auto& A=Path.Pins[I];const auto& B=Path.Pins[I+1];
            const auto Mid=(A.At+B.At)*.5;
            const double Dist=(CentreCm-Mid).Size()-.5*Path.LengthCm[I];
            if (Dist>1500.) continue;
            Ingenuity::Flex::ContactSet Solids;
            if (Dist<Half+Radius+R+3.)
                Solids.AddCapsule(CentreCm-P{0.,0.,Half},CentreCm+P{0.,0.,Half},Radius+R);
            if (Path.Beds[I] && Body.Sleeping)
            {
                bool Touched=false;
                if (Solids.Size()) for (int J=1;J<=Path.Links && !Touched;++J)
                    Touched=Solids.TouchesLink(Body.Nodes[J-1],Body.Nodes[J]);
                if (!Touched) continue;
            }
            auto Next=Body;
            Next.SetContacts(Solids);
            if (!A.Clip && !B.Clip && !A.Stud && !B.Stud)
            {
                const auto N=A.Hit.Normal+B.Hit.Normal;
                Next.PlaneNormal=N*(1./N.Size());
                Next.PlaneOffset=std::min(A.At.Dot(Next.PlaneNormal),B.At.Dot(Next.PlaneNormal));
            }
            const auto* Grade=std::get_if<F::Copper::Grade>(&Path.Stock);
            Next.Bend=Grade ? F::Copper::StockFor(*Grade).Bend : .58;
            const double Area=Grade ? F::Copper::StockFor(*Grade).WindAreaPerKg : .06;
            const auto Accel=Ingenuity::Flex::LineAcceleration(Air,B.At-A.At,Area);
            if (const auto& Rest=Path.Beds[I])
            {
                if (!Next.AdvanceResting(Step,Rest->Nodes,Accel)) continue;
            }
            else if (!Next.Advance(Step,A.At,B.At,Path.LengthCm[I],Accel)) continue;
            bool OK=true;
            if (Next.Nodes!=Body.Nodes)
            {
                // A moving foot can lift a resting leg. Preserve the local
                // terrain floor under each station instead of flattening
                // a ridge to one endpoint plane. Sweeps below remain final.
                if (const auto& Bed=Path.Beds[I])
                {
                    for (int J=1;J<Path.Links;++J)
                    {
                        const double Dz=Bed->Nodes[J].Z-Next.Nodes[J].Z;
                        if (Dz>0.) Next.ShiftNode(J,{0.,0.,Dz});
                    }
                    if (Next.ArcCm()>Path.LengthCm[I]+std::max(.05,Path.LengthCm[I]*.002))
                        continue;
                }
                const auto SupportRig=SupportForSweep();
                for (int J=1;J<=Path.Links && OK;++J)
                    if (Next.Nodes[J-1]!=Body.Nodes[J-1] || Next.Nodes[J]!=Body.Nodes[J])
                        OK=SweepLink(Next.Nodes[J-1],Next.Nodes[J],R,SupportRig);
                Changed|=OK;
            }
            if (OK) Body=Next;
        }
        if (Changed) Model.Draw(Actor->GetRootComponent(),Finish.Get(),Path,Bodies,Closed ? &Terminals : nullptr);
    }
};
}

#include "FieldCut.h"

// Independent of whether the player has mounted a field device yet.
// A field rig, if present, remains the only circuit and clock owner.
struct FFieldSpool
{
    using Run=FieldCableTool::Run;
    using View=FieldCableTool::View;
    using Answer=FieldCableTool::Answer;
    using Action=FieldCableTool::Action;
    FieldCableTool::Scissors Tool,Reader;
    TArray<TSharedPtr<Run>> Runs;
    TSharedPtr<Run> Active,Hovered;
#include "FieldSplice.inl"
    bool Begin(APlayerController& PC,FieldCableTool::C::Path::Material Stock)
    {
        if (Active || Tool.Binding || Runs.Num()>=16) return false;
        auto Candidate=MakeShared<Run>(Stock);
        unsigned Used=0;
        int Spans=0;
        for (const auto& Item:Runs)
        {
            if (!Item->Valid() || Item->Driver.Get()!=&PC) return false;
            // Stock salvaged from a direct lead never consumed a roll slot.
            if (!Item->Socket.Stud) Used|=((1u<<Item->Count())-1u)<<Item->FirstCore;
            Spans+=Item->Route().Count;
        }
        if (Spans>5*FieldCableTool::C::Path::Max) return false;
        const unsigned Mask=(1u<<Candidate->Count())-1u;
        while (Candidate->FirstCore<Ingenuity::Forge::Train::MaxCores && (Used&(Mask<<Candidate->FirstCore))) ++Candidate->FirstCore;
        if (Candidate->Count()+Candidate->FirstCore>Ingenuity::Forge::Train::MaxCores || Candidate->Route().RadiusCm()<=0.) return false;
        if (!Candidate->Open(PC)) {Candidate->Destroy();return false;}
        Runs.Add(Candidate);Active=Candidate;Hovered.Reset();
        return true;
    }
    void Cancel(APlayerController& PC,uint64 Binding)
    {
        if (Binding && Binding==Reader.Binding && Reader.Owner.Get()==&PC) {Reader.Stow();return;}
        if (Binding && Binding==Tool.Binding && Tool.Owner.Get()==&PC) {Tool.Stow();return;}
        if (!Active || Active->Driver.Get()!=&PC || !Binding || Binding!=Active->Binding) return;
        if (!Active->Closed) {Active->Destroy();Runs.RemoveSingle(Active);}
        else
        {
            Active->Editing=false;Active->Binding=FieldCableTool::Key();
            Active->Selected=-1; Active->Last={};
        }
        Active.Reset();
        Hovered.Reset();
    }
    bool Occupied(uint32 Item) const
    {
        for (const auto& R:Runs) if (R->Connected(Item)) return true;
        return false;
    }
    bool Owns(const APlayerController& PC) const
    {
        return Active && Active->Driver.Get()==&PC;
    }
    View Read(APlayerController& PC,const TSharedPtr<FGroundMachine>& Rig)
    {
        Hovered.Reset();
        if (Active)
        {
            if (!Owns(PC) || !Active->Valid()) return {};
            Active->Ground=Rig;
            if (!Active->Closed || Active->Selected<0) {Target={};return Active->Paint();}
            if (Active->Painted!=GFrameCounter || !Active->Last.Ticket || Active->Last.Binding!=Active->Binding)
            {
                Active->Last=OfferJoint(*Active,Rig);
                Active->Painted=GFrameCounter;
            }
            return Active->Last;
        }
        for (const auto& R:Runs)
        {
            if (!R->Closed || !R->Valid() || R->Driver.Get()!=&PC) continue;
            R->Ground=Rig;
            const auto V=R->Paint();
            if (V.Relevant && (!Hovered || R->BankGap<Hovered->BankGap ||
                (R->BankGap==Hovered->BankGap && R->BankDepth<Hovered->BankDepth))) Hovered=R;
        }
        // The centre of a post still wins. At the edge of a terminal's
        // pick radius an accurately aimed jacket can be inspected instead.
        if ((Hovered && Hovered->BankGap<=.001) || Runs.IsEmpty())
        {
            Reader.Stow();
            return Hovered ? Hovered->Last : View{};
        }
        if (Reader.Owner.Get()!=&PC || Reader.Pawn.Get()!=PC.GetPawn() || GFrameCounter-Reader.Painted>1)
        {
            Reader.Stow();
            Reader.InspectOnly=true;
            Reader.Owner=&PC; Reader.Pawn=PC.GetCharacter(); Reader.Binding=FieldCableTool::Key();
        }
        const auto JacketView=Reader.Paint(PC,*this,Rig);
        if (JacketView.Relevant) Hovered.Reset();
        return Hovered ? Hovered->Last : JacketView;
    }
    bool Apply(FGroundMachine& Rig)
    {
        std::array<Ingenuity::Forge::Wire,Ingenuity::Forge::Train::MaxCores> Measured{};
        int Count=0;
        auto& Group=Rig.Group;
        for (const auto& R:Runs)
            if (!R->Valid() || !R->Append(Group.Bench.C.Built,Measured,Count)) return false;
        // A loose splice can be made before mounting any post. Keep
        // floating-only groups off the dynamo until a real post is fitted.
        bool HasPost=false;
        for (int I=0;I<Count;++I)
            HasPost|=!Ingenuity::Forge::IsJoint(Measured[I].A) || !Ingenuity::Forge::IsJoint(Measured[I].B);
        if (!HasPost) Count=0;
        const auto Old=Group.Bench.C.Cores();
        if (int(Old.size())==Count && std::equal(Old.begin(),Old.end(),Measured.begin())) return true;
        const auto Reply=Group.PatchCores(Group.Bench.View.Seen,{Measured.data(),std::size_t(Count)});
        return Reply.Status==FieldCableTool::S::Result::Committed;
    }
    Answer Send(APlayerController& PC,const TSharedPtr<FGroundMachine>& Rig,const View& Seen,Action Cmd)
    {
        using namespace FieldCableTool;
        auto Chosen=Active ? Active : Hovered;
        if (!Chosen || Chosen->Driver.Get()!=&PC || !Chosen->Matches(Seen) ||
            (Rig && (!Rig->Valid() || Rig->Mode!=Phase::Idle || Rig->Driver.Get()!=&PC)))
            return Denied(TEXT("Aim at the current cable"));
        auto& R=*Chosen;
        R.Last={};
        if (!R.Closed)
        {
            if (R.Grab.Selection()) return Denied(TEXT("Release the cable first"));
            return R.Lay(Seen,Cmd);
        }
        const auto Side=R.BankHit,Number=R.CoreHit,Pin=R.Post;
        const auto Stamp=R.LayoutSeen;
        const auto Previous=Target;
        const auto Now=OfferJoint(R,Rig);
        if (R.Editing && R.Selected>=0 && Target!=Previous)
            return Denied(TEXT("Cable target changed. Aim again"));
        if (!R.Anchored() || !Now.Relevant || R.Ground.Pin()!=Rig ||
            Seen.Subject!=Now.Subject || !Now.AimCm.Equals(Seen.AimCm,.1) ||
            Now.OriginCm!=Seen.OriginCm || Side!=R.BankHit || Number!=R.CoreHit || Pin!=R.Post)
            return Denied(TEXT("Cable end changed"));
        if (Cmd==Action::Use && Seen.Allowed && Now.Allowed && Side>=0)
        {
            R.Selected=Side;R.Number=Number;R.Editing=true;R.Binding=Key();
            Active=Chosen;Hovered.Reset();
            return {true,TEXT("Choose a conductor")};
        }
        if (!R.Editing || R.Selected<0) return Denied(TEXT("Choose an end first"));
        if (Cmd==Action::Previous || Cmd==Action::Next)
        {
            R.Number=1+(R.Number-1+(Cmd==Action::Next ? 1 : R.Count()-1))%R.Count();
            return {true,TEXT("Core selected")};
        }
        const bool Lift=Cmd==Action::Wire;
        if (Lift && Side<0 && F::IsJoint(R.Terminals.Read(R.Selected,R.Number)->PartId))
            return EditJoint(R,Rig,true);
        if (Cmd==Action::Use && Target.Peer)
        {
            if (!Seen.Allowed || !Now.Allowed || Stamp!=R.LayoutSeen)
                return Denied(TEXT("Check the highlighted ends"));
            return EditJoint(R,Rig,false);
        }
        if (!Rig || !Rig->Valid() || Side>=0 || (Cmd!=Action::Use && !Lift) ||
            Stamp!=R.LayoutSeen || (!Lift && (!Seen.Allowed || !Now.Allowed || Pin<0)))
            return Denied(TEXT("Choose a cable end or field post"));
        FVector Camera,Dir;
        const auto* Tail=R.Terminals.Read(R.Selected,R.Number);
        const auto Tip=World(C::Art::Tip(R.Route(),R.Selected,R.Number));
        if (!R.Ray(Camera,Dir) || !R.Sight(Camera,Tip) || (Lift && (!Tail->PartId ||
            !Rig->Visible(Camera,World(Tail->Post))))) return Denied(TEXT("Keep both ends in reach"));
        auto& Group=Rig->Group;
        const auto Item=Lift ? Tail->PartId : uint32(Now.Subject);
        const int Slot=Group.Find(Item);
        if (Slot<0 || Stamp!=Group.Bench.View.Seen ||
            HomeField::ControlAccess(*R.Land.Get(),*R.Walker.Get(),Rig->Supports[Slot],
                *Rig->Actor.Get(),350.)!=HomeField::EBlock::None)
            return Denied(TEXT("Field post changed or obstructed"));
        if (Group.Editing(Group.Bench.View.Seen).Status!=S::Result::Available)
            return Denied(TEXT("Stop the rig first"));
        auto Before=R.Terminals;
        if (!R.Terminals.Set(Before.Seen(),Group.Bench.C.Built,R.Selected,R.Number,
            Lift ? 0 : uint32(Now.Subject),Lift ? 0 : Pin,R))
            return Denied(TEXT("Check the measured lead path"));
        if (!R.Refit(R.Route()) || !Apply(*Rig))
        {
            R.Terminals=Before;
            R.Refit(R.Route());
            return Denied(TEXT("Check cable clearance and the field circuit"));
        }
        return {true,Lift ? TEXT("Disconnected") : TEXT("Connected")};
    }
    void Step(const TSharedPtr<FGroundMachine>& Rig,double Dt)
    {
        if (Tool.Binding && (!Tool.Owner.IsValid() || GFrameCounter-Tool.Painted>4 ||
            !Tool.Ready(*Tool.Owner.Get()))) Tool.Stow();
        if (Active && Active->Valid() && (GFrameCounter-Active->Painted>2 ||
            (!FieldDeviceDetail::Eligible(*Active->Driver.Get()) && GFrameCounter>Active->Painted+1)))
            Cancel(*Active->Driver.Get(),Active->Binding);
        bool Lost=false;
        for (int I=Runs.Num()-1;I>=0;--I)
        {
            auto R=Runs[I];
            R->SurveyDebt-=Dt;
            const bool CheckNow=R->SurveyDebt<=0.;
            if (CheckNow) R->SurveyDebt=.2;
            if (!R->Valid() || (CheckNow && !R->Anchored()) || (R->Connected() && (!Rig || !Rig->Valid() || R->Ground.Pin()!=Rig)))
            {
                Lost|=R->Connected(0,true);
                if (R==Active) Active.Reset();
                if (R==Hovered) Hovered.Reset();
                R->Destroy();Runs.RemoveAt(I);
            }
            else if (Dt>0.) R->Move(Dt);
        }
        if (Lost && Rig && Rig->Valid())
        {
            // A lost contact cannot leave an invisible current path. Stop
            // the crank before changing the circuit, accounting for spin.
            Rig->Group.Bench.C.Halt();
            Rig->Group.Bench.Refresh(Rig->Group.Access);
            if (!Apply(*Rig))
            {
                auto& Bench=Rig->Group.Bench;
                Bench.C.RoutedCount=0;
                Bench.C.Change(Bench.C.Built,Bench.C.Active,false);
                Bench.Refresh(Rig->Group.Access);
            }
        }
    }
    void Destroy()
    {
        Tool.Stow(); Reader.Stow();
        for (auto& R:Runs) R->Destroy();
        Runs.Reset();Active.Reset();Hovered.Reset();
    }
};
