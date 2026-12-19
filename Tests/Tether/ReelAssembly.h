#pragma once

// Review candidate for the shared Engineering owner. No pawn, rope solver or UE registration.
#include "../../Source/UnwrittenLands/Engineering/Spur.h"
#include "../../Source/UnwrittenLands/Engineering/Transmission.h"
#include <cstdint>

namespace TetherBench
{
using Id = std::uint32_t;
struct Pair { Id Key; Ingenuity::Forge::Tooth Driver, Driven; double Efficiency; };
struct Drum { Id Key; double CoreM, RimM, WidthM, InertiaKgM2; };
struct Cord { Id Key; double DiameterM, LengthM, LimitN; };

struct Catalog
{
    std::span<const Pair> Gears;
    std::span<const Drum> Drums;
    std::span<const Cord> Lines;
    Id Version;
};

// Persist identities only. Derive all measurements anew from the trusted catalog.
struct Build
{
    Id Device, Revision, CatalogVersion, Gears, Spool, Line;
    bool operator==(const Build&) const = default;
};
struct Frame
{
    double ShaftSpacingCm, DriveInertiaKgM2, StallNm, FreeRadSec, BrakeNm;
};
enum class Result
{
    Ready, Invalid, Fit, Capacity, Range, GearLimit, LineLimit, BrakeLimit,
    Stall, Energy, Busy, Stale
};
struct Report
{
    Result State=Result::Invalid;
    double RadiusM=0., ReachM=0., Reduction=0., InertiaKgM2=0.;
    double DriveN=0., GearN=0., HoldN=0., AllowedN=0., FreeMps=0.;
    double SpeedMps=0., InputJ=0., UsefulJ=0., HeatJ=0.;
};

template<class Part>
inline const Part* Unique(std::span<const Part> List, Id Key)
{
    if (!Key) return nullptr;
    const Part* Found=nullptr;
    for (const auto& P : List)
    {
        if (P.Key!=Key) continue;
        if (Found) return nullptr;
        Found=&P;
    }
    return Found;
}

// A single wound layer with one dead turn. Travel is the proposed pull from rest
// at that extension. Speed is a steady-state estimate, not a movement command.
// Energy is a quote for constant resistance, excluding startup and braking.
inline Report Inspect(const Catalog& C, const Frame& F, Build B,
                      double LoadN, double TravelM, double BudgetJ)
{
    using namespace Ingenuity;
    const auto* G=Unique(C.Gears,B.Gears);
    const auto* D=Unique(C.Drums,B.Spool);
    const auto* L=Unique(C.Lines,B.Line);
    if (!G || !D || !L || !B.Device || !B.Revision || !C.Version ||
        B.CatalogVersion!=C.Version) return {};
    auto Positive=[](double X){return X>=1.e-6 && X<=1.e4;};
    if (!Positive(F.ShaftSpacingCm) || !Positive(F.DriveInertiaKgM2) ||
        !Positive(F.StallNm) || !Positive(F.FreeRadSec) || !Positive(F.BrakeNm) ||
        !Positive(D->InertiaKgM2) || !Positive(D->CoreM) || !Positive(D->RimM) ||
        !Positive(D->WidthM) || !Positive(L->DiameterM) || !Positive(L->LengthM) ||
        !Positive(L->LimitN) || !(LoadN>=0. && LoadN<=1.e6) ||
        !(TravelM>=0. && TravelM<=1.e4) || !(BudgetJ>=0. && std::isfinite(BudgetJ))) return {};

    const auto Mesh=Forge::Evaluate(G->Driver,G->Driven,F.ShaftSpacingCm,0.,0.,0.);
    if (!Mesh.Engaged || D->CoreM+L->DiameterM>D->RimM) return {Result::Fit};
    const std::array Shafts={ShaftSpec{RotorShaft,F.DriveInertiaKgM2},
                             ShaftSpec{DrumShaft,D->InertiaKgM2}};
    const std::array Links={ShaftLink{RotorShaft,DrumShaft,Coupling::Gear,
        unsigned(G->Driver.Count),unsigned(G->Driven.Count),G->Efficiency}};
    const Transmission Train(Shafts,Links);
    if (!Train.Valid()) return {};

    Report R;
    auto End=[&](Result S){R.State=S; return R;};
    R.RadiusM=D->CoreM+.5*L->DiameterM;
    const double TurnM=2.*std::numbers::pi*R.RadiusM;
    const double Turns=std::floor(D->WidthM/L->DiameterM);
    if (Turns<2. || L->LengthM<=TurnM || L->LengthM>Turns*TurnM) return End(Result::Capacity);
    R.ReachM=L->LengthM-TurnM;
    R.Reduction=1./std::abs(Train.Ratio(DrumShaft));
    R.InertiaKgM2=Train.Inertia();
    const double InputPerN=Train.ReflectedLoad(DrumShaft,R.RadiusM);
    R.DriveN=F.StallNm/InputPerN;
    R.GearN=Mesh.ForceN*Forge::Pitch(G->Driver)*.01/InputPerN;
    R.HoldN=F.BrakeNm/R.RadiusM;
    R.AllowedN=(std::min)({R.DriveN,R.GearN,R.HoldN,L->LimitN});
    R.FreeMps=std::abs(Train.Rotation(DrumShaft,F.FreeRadSec))*R.RadiusM;

    if (TravelM>R.ReachM) return End(Result::Range);
    if (LoadN>L->LimitN) return End(Result::LineLimit);
    if (LoadN>R.GearN) return End(Result::GearLimit);
    if (LoadN>R.HoldN) return End(Result::BrakeLimit);
    // Roundoff at exact stall must not permit infinitesimal motion.
    if (LoadN>=R.DriveN*(1.-1.e-12)) return End(Result::Stall);
    const std::array Loads={ShaftLoad{DrumShaft,LoadN*R.RadiusM}};
    if (Loads[0].Nm>1.e6) return End(Result::Invalid);
    const double Angle=TravelM*R.Reduction/R.RadiusM;
    if (Angle>1.e6) return End(Result::Invalid);
    const auto W=Train.Work(Angle,BudgetJ,Loads);
    if (!W.Valid) return End(Result::Energy);
    R.InputJ=W.InputJ;
    R.UsefulJ=W.UsefulJ;
    R.HeatJ=W.LossJ;
    // Ideal linear torque-speed curve. Zero speed at stall.
    R.SpeedMps=R.FreeMps*(1.-W.InputNm/F.StallNm);
    return End(Result::Ready);
}

// The caller supplies actual authoritative rest and attachment state.
// A bad edit never partly replaces the previous assembly. Ratings constrain use,
// so merely fitting a lower-rated rope does not authorize an unsafe pull.
struct Change { Id Device, ExpectedRevision, Gears, Spool, Line; };
inline Result Refit(const Catalog& C, const Frame& F, Build& B,
                    Change Edit, bool AtRest, bool Detached)
{
    if (!AtRest || !Detached) return Result::Busy;
    if (Edit.Device!=B.Device || Edit.ExpectedRevision!=B.Revision) return Result::Stale;
    if (!B.Revision || B.Revision==UINT32_MAX) return Result::Invalid;
    Build Next{B.Device,B.Revision+1,B.CatalogVersion,Edit.Gears,Edit.Spool,Edit.Line};
    const auto Check=Inspect(C,F,Next,0.,0.,0.);
    if (Check.State==Result::Ready) B=Next;
    return Check.State;
}
}
