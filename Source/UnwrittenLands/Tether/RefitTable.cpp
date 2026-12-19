#include "RefitTable.h"
#include "FieldThrower.h"
#include "Ratchet.h"

namespace Tether
{
struct FRefitTable::FLayout
{
    using FReport = Ingenuity::Reel::Report;
    using FMesh = UProceduralMeshComponent;
    using FPart = Ingenuity::Millwright::FJoinery;
    TWeakObjectPtr<USceneComponent> Anchor;
    TWeakObjectPtr<UMaterialInterface> Finish;
    TWeakObjectPtr<FMesh> Stand,Load,Cable,Fixed,Pawl;
    FFieldThrower Tool;
    FRatchet Click;
    ECue Note=ECue::Blocked;
    uint64 Strike=0, TrialRevision=0;
    bool AwaitStop=false;
    double Spring=0.;
    FTransform Datum,Instrument;
    FReport Current{};
    double Lid = 0.;
    static constexpr double TrackZ=-14.;
    static constexpr double Stop=-22.;
    static constexpr double Guide=-30.;

    ~FLayout()
    {
        Click.Clear();
        Tool.Clear();
        for (auto* Piece : {&Stand,&Load,&Cable,&Fixed,&Pawl})
            if (auto* Mesh=Piece->Get()) Mesh->DestroyComponent();
    }

    bool Live() const
    {
        return Anchor.IsValid() && Anchor->IsRegistered() && Finish.IsValid() && Stand.IsValid() &&
            Load.IsValid() && Cable.IsValid() && Fixed.IsValid() && Pawl.IsValid() && Tool.Valid();
    }

    void Rack()
    {
        using namespace Ingenuity::Millwright;
        FPart Table,Sled,Lever;
        // A horizontal fifty-centimetre pull against the host's test brake.
        // The two guide wheels redirect a single fall. No moving block.
        Table.Rail({1.,-34.,TrackZ-4.},{1.,34.,TrackZ-4.},8.,2.6,Heart);
        Table.Rail({0.,-34.,TrackZ-2.5},{0.,34.,TrackZ-2.5},4.,.55,Gunmetal);
        Table.Rail({-3.,-33.,TrackZ-4.},{-3.,33.,TrackZ-4.},.45,1.64,Oak);
        for (int I=0; I<=50; ++I)
        {
            const double Y=Stop+I;
            const double H=I%10 ? (I%5 ? .44 : .81) : 1.37;
            Table.Rail({-3.29,Y,TrackZ-3.24},{-3.29,Y,TrackZ-3.24-H},
                .08,.12,(I==0 || I==50) ? Vermilion : Cream);
        }
        for (double Y : {-12.,16.})
        {
            Table.Rail({5.,Y,TrackZ-4.},{5.,Y,3.},1.6,1.6,Oak);
            Table.Rail({5.,Y,3.},{0.,Y,3.},1.2,1.45,Bronze);
        }
        Table.Rail({2.,Guide,TrackZ-4.},{2.,Guide,2.},1.2,2.,Enamel);
        for (double Z : {1.,TrackZ+2.})
        {
            Table.Rim({0.,Guide,Z},.36,2.,1.35,Bronze,28);
            Table.Rim({-.8,Guide,Z},.31,2.22,.24,Gunmetal,28);
            Table.Rim({-1.,Guide,Z},.018,.63,.44,Copper,6);
        }
        Sled.Rail({0.,-1.45,0.},{0.,3.6,0.},4.2,4.32,Enamel);
        Sled.Rail({-2.25,-1.48,0.},{-2.25,3.63,0.},.32,2.8,Bronze);
        Sled.Rail({-2.48,0.,1.62},{-2.48,0.,-2.46},.18,.51,Vermilion);
        for (double Y : {-1.15,3.25}) Sled.Rim({-2.49,Y,0.},.02,.26,.23,Gunmetal,6);
        // Spring flag on the redirect bracket. It indicates whether the
        // catch seated. Neither the carriage nor either shaft is its child.
        Table.Rim({.2,Guide,-5.5},.11,1.3,2.8,Gunmetal,20);
        Lever.Rim({},.1,.84,.45,Bronze,16);
        Lever.Rail({0.,0.,0.},{0.,4.7,0.},.36,.7,Bronze);
        Lever.Rail({0.,3.1,0.},{0.,5.3,0.},.64,1.68,Vermilion);
        Lever.Rim({-.28,0.,0.},.02,.41,.18,Cream,6);
        Pawl=Lever.FinishOn(Anchor.Get(),Finish.Get());
        Pawl->SetAbsolute(true,true,true);
        Click.Build(Anchor.Get());
        Stand=Table.FinishOn(Anchor.Get(),Finish.Get());
        Load=Sled.FinishOn(Anchor.Get(),Finish.Get());
        Stand->SetAbsolute(true,true,true);
        Load->SetAbsolute(true,true,true);
        Stand->SetWorldTransform(Datum);
    }

    void Signal(const FReport& Run)
    {
        using EResult=Ingenuity::Reel::Result;
        if (!Live() || Run.Device!=Current.Device || !Run.Revision ||
            Run.CatalogVersion!=Current.CatalogVersion) return;
        if (Run.State==EResult::Ready && Run.DistanceM==Ingenuity::Reel::TrialM &&
            Run.Seconds>0. && Run.Samples>0)
        {
            Note=ECue::Released;
            AwaitStop=true;
            Spring=0.;
        }
        else if (Run.State==EResult::Stall && Run.DistanceM==0.)
        {
            Note=ECue::Blocked;
            AwaitStop=false;
            Spring=.58;
        }
        else return;
        TrialRevision=Run.Revision;
        ++Strike;
    }

    void Indicate(double PaidM, double Seconds)
    {
        // Match the next displayed installation. A quick sequence of inputs
        // can commit a fitting and request a pull before the next draw.
        if (TrialRevision!=Current.Revision)
        {
            AwaitStop=false;
            Spring=0.;
            Click.Heard=Strike;
        }
        if (AwaitStop && PaidM<=1.e-7)
        {
            AwaitStop=false;
            Note=ECue::Caught;
            ++Strike;
        }
        Click.Update(Note,Strike,Seconds);
        const double Lift=AwaitStop ? .54 : -1.04*FMath::SmoothStep(0.,.32,Spring);
        Pawl->SetWorldTransform(FTransform(Datum.GetRotation()*FQuat(FVector::ForwardVector,Lift),
            Datum.TransformPosition({-1.43,Guide,-5.5})));
        Spring=FMath::Max(0.,Spring-Seconds);
    }

    bool Install(const FReport& R)
    {
        // Valid previews may share the same proposed revision. Compare
        // the physical parts as well, so a second choice repaints the tool.
        if (Tool.Valid() && Current.Revision==R.Revision && Current.Line==R.Line &&
            Current.Driver.Count==R.Driver.Count && Current.Driven.Count==R.Driven.Count &&
            Current.CoreM==R.CoreM && Current.WidthM==R.WidthM && Current.RimM==R.RimM &&
            Current.DriverRad==R.DriverRad && Current.DrivenRad==R.DrivenRad) return true;
        if (auto* Old=Fixed.Get()) Old->DestroyComponent();
        Tool.Clear();
        if (!Tool.Build(Anchor.Get(),Finish.Get(),R)) return false;
        Current=R;
        if (auto* Old=Cable.Get()) Old->DestroyComponent();
        FPart Route;
        // A unit-length section follows the carriage. The fixed part of
        // the line uses the same diameter and braid tint on both guides.
        const double D=Tool.Works.Diameter;
        const auto Color=Tool.Works.Tint;
        Route.Rail({0,0,0},{0,1,0},D,D,Color);
        Cable=Route.FinishOn(Anchor.Get(),Finish.Get());
        Cable->SetAbsolute(true,true,true);
        FPart Leader;
        Leader.Rail({0.,-12.,3.},{0.,Guide,3.},D,D,Color);
        Leader.Rail({0.,Guide-2.,1.},{0.,Guide-2.,TrackZ+2.},D,D,Color);
        for (int I=0; I<16; ++I)
        {
            auto Bend=[](int J)
            {
                const double A=J*UE_DOUBLE_PI/16.;
                return FVector(0.,Guide-2.*FMath::Sin(A),(J<=8 ? 1. : TrackZ+2.)+2.*FMath::Cos(A));
            };
            FVector Begin=Bend(I);
            if (I==8) Begin.Z=TrackZ+2.;
            Leader.Rail(Begin,Bend(I+1),D,D,Color);
        }
        Fixed=Leader.FinishOn(Anchor.Get(),Finish.Get());
        Fixed->SetAbsolute(true,true,true);
        Fixed->SetWorldTransform(Datum);
        return Live();
    }

    bool Render(const FReport& R, bool Open, double PaidM, double Seconds)
    {
        if (R.Device!=Current.Device || !FReelWorks::FitsView(R) || !Anchor.IsValid() ||
            !Anchor->IsRegistered() || !Finish.IsValid() || !FMath::IsFinite(Seconds) || Seconds<0. ||
            !(PaidM>=0. && PaidM<=Ingenuity::Reel::TrialM+1.e-7) || !Install(R) || !Live()) return false;
        Lid=FMath::FInterpConstantTo(Lid,Open ? 1. : 0.,Seconds,4.);
        Indicate(PaidM,Seconds);
        const double Index=Stop+PaidM*100.;
        const FVector Tip=Datum.TransformPosition({0.,Index,TrackZ});
        // The trace contains measured travel only. No inferred tension.
        Tool.PoseParts(Instrument,Tip,Datum.GetUnitAxis(EAxis::Y),EStage::Seated,Seconds,PaidM,Lid,0.,AwaitStop);
        Load->SetWorldTransform(FTransform(Datum.GetRotation(),Tip));
        Cable->SetWorldTransform(FTransform(Datum.GetRotation(),Datum.TransformPosition({0.,Guide,TrackZ}),
            {1.,Index-Guide-5.1,1.}));
        return true;
    }
};

FRefitTable::FRefitTable() = default;
FRefitTable::~FRefitTable() = default;
void FRefitTable::Clear() { Layout.Reset(); }

bool FRefitTable::Build(USceneComponent* Root, UMaterialInterface* Finish, const FTransform& StationFrame,
    const Ingenuity::Reel::Report& Installed)
{
    if (!IsInGameThread() || !IsValid(Root) || !Root->IsRegistered() || !IsValid(Root->GetOwner()) ||
        !IsValid(Finish) || StationFrame.ContainsNaN() || !StationFrame.GetScale3D().Equals(FVector::OneVector) ||
        !FReelWorks::FitsView(Installed)) return false;
    auto New=MakeUnique<FLayout>();
    New->Anchor=Root;
    New->Finish=Finish;
    New->Datum=FTransform(StationFrame.GetRotation(),StationFrame.TransformPosition({-480.,0.,159.}));
    New->Instrument=FTransform(New->Datum.GetRotation()*FRotator(0.,-90.,43.).Quaternion(),
        New->Datum.TransformPosition({0.,-12.,3.}));
    New->Current=Installed;
    New->Rack();
    if (!New->Render(Installed,false,Ingenuity::Reel::TrialM,0.)) return false;
    Layout=MoveTemp(New);
    return true;
}

bool FRefitTable::Present(const Ingenuity::Reel::Report& Shown, bool Open, double PaidM, double Seconds)
{
    return IsInGameThread() && Layout && Layout->Render(Shown,Open,PaidM,Seconds);
}

void FRefitTable::Trial(const Ingenuity::Reel::Report& Run)
{
    if (IsInGameThread() && Layout) Layout->Signal(Run);
}

FVector FRefitTable::Centre(ERefitPiece Piece) const
{
    if (!Layout || !Layout->Live()) return FVector::ZeroVector;
    const auto& W=Layout->Tool.Works;
    switch (Piece)
    {
    case ERefitPiece::Cover: return W.Cover->GetComponentTransform().TransformPosition({-17.8,-.3,0.});
    case ERefitPiece::Driver: return W.Driver->GetComponentTransform().TransformPosition({-1.7,0.,.35});
    case ERefitPiece::Driven: return W.Driven->GetComponentTransform().TransformPosition({-1.7,0.,.35});
    case ERefitPiece::Drum: return Layout->Instrument.TransformPosition(W.Axle+FVector(0.,W.Half+.2,-W.Radius));
    case ERefitPiece::Cord: return Layout->Instrument.TransformPosition(W.Axle+FVector(0.,-1.,-W.Radius));
    case ERefitPiece::Load: return Layout->Load->GetComponentLocation();
    default: return FVector::ZeroVector;
    }
}

ERefitPiece FRefitTable::Pick(FVector Eye, FVector Direction) const
{
    if (!IsInGameThread() || !Layout || !Layout->Live() || Eye.ContainsNaN() || Direction.ContainsNaN() ||
        !Direction.Normalize()) return ERefitPiece::None;
    // Query only the few visible sections in the rack, never the world.
    // A seated tooth, axle opening and cord have different hit silhouettes.
    const auto& W=Layout->Tool.Works;
    double Nearest=400.;
    ERefitPiece Choice=ERefitPiece::None;
    auto Test=[&](UProceduralMeshComponent* Mesh, ERefitPiece Part)
    {
        if (!Mesh || !Mesh->IsVisible()) return;
        const auto* S=Mesh->GetProcMeshSection(0);
        if (!S || !S->bSectionVisible) return;
        const auto& Pose=Mesh->GetComponentTransform();
        const auto A=Pose.InverseTransformPosition(Eye);
        const auto B=Pose.InverseTransformPosition(Eye+Direction*Nearest);
        if (!FMath::LineBoxIntersection(S->SectionLocalBox,A,B,B-A)) return;
        const auto& V=S->ProcVertexBuffer;
        const auto& Idx=S->ProcIndexBuffer;
        for (int I=0; I+2<Idx.Num(); I+=3)
        {
            FVector Hit,Normal;
            if (!FMath::SegmentTriangleIntersection(A,B,V[Idx[I]].Position,V[Idx[I+1]].Position,
                V[Idx[I+2]].Position,Hit,Normal)) continue;
            const double Along=(Pose.TransformPosition(Hit)-Eye)|Direction;
            if (Along>=0. && Along<Nearest) { Nearest=Along; Choice=Part; }
        }
    };
    Test(Layout->Load.Get(),ERefitPiece::Load);
    Test(Layout->Tool.Nose.Get(),ERefitPiece::Load);
    for (const auto& Talon:Layout->Tool.Claws) Test(Talon.Get(),ERefitPiece::Load);
    Test(W.Cover.Get(),ERefitPiece::Cover);
    const bool Exposed=Layout->Lid>.95;
    Test(W.Driver.Get(),Exposed ? ERefitPiece::Driver : ERefitPiece::Cover);
    Test(W.Driven.Get(),Exposed ? ERefitPiece::Driven : ERefitPiece::Cover);
    Test(W.Drum.Get(),Exposed ? ERefitPiece::Drum : ERefitPiece::Cover);
    Test(W.Coil.Get(),Exposed ? ERefitPiece::Cord : ERefitPiece::Cover);
    Test(W.Feed.Get(),Exposed ? ERefitPiece::Cord : ERefitPiece::Cover);
    if (Choice!=ERefitPiece::None || !Exposed) return Choice;

    // The running cord is about one pixel wide at 720p. Let the player
    // pick it between the guides or up to the moving hook. This tolerance
    // applies only to the pointer and never competes with a solid fitting.
    const auto& Datum=Layout->Datum;
    const FVector Start=Datum.InverseTransformPosition(Eye);
    const FVector Ray=Datum.InverseTransformVectorNoScale(Direction);
    if (FMath::Abs(Ray.X)<1.e-6) return Choice;
    const double Along=-Start.X/Ray.X;
    if (Along<0. || Along>Nearest) return Choice;
    const FVector At=Start+Along*Ray;
    const double EndY=FLayout::Guide+Layout->Cable->GetComponentScale().Y;
    constexpr double Allowance=.56;
    if ((FMath::Abs(At.Z-FLayout::TrackZ)<=Allowance && At.Y>=FLayout::Guide && At.Y<=EndY) ||
        (FMath::Abs(At.Z-3.)<=Allowance && At.Y>=FLayout::Guide && At.Y<=-12.) ||
        (FMath::Abs(At.Y-FLayout::Guide+2.)<=Allowance && At.Z>=FLayout::TrackZ+2. && At.Z<=1.))
        return ERefitPiece::Cord;
    return Choice;
}
}
