#pragma once
#include "Spur.h"
#include "Transmission.h"
#include "LineDrive.h"

// Component mechanics for direct reels. Catalog views are immutable for
// the transaction. Core supplies the device, instance and inventory records.
// The slot names also fix the mounts. Axles are parallel to local +Y, tooth
// zero sweeps from +X about +Y, and the driver is behind the driven axle.
namespace Ingenuity::Reel
{
using Id=std::uint64_t;
inline constexpr double TrialN=2100.,TrialM=.5;
struct Part
{
    Id Instance=0,Definition=0,Version=0;
    double AngleRad=0.;
    bool operator==(const Part&) const=default;
};
struct Build
{
    Id Device=0,Revision=0,Owner=0,CatalogVersion=0;
    Part Driver{},Driven{},Spool{},Line{};
    double EnergyJ=0.;
    bool operator==(const Build&) const=default;
};
enum class Slot { Pair,Drum,Cord };
struct Selection
{
    Slot Kind=Slot::Pair;
    Part First{},Second{};
    bool operator==(const Selection&) const=default;
};
struct Gear
{
    Id Definition,Version;
    Forge::Tooth Teeth;
    double BoreCm,InertiaKgM2,WorkingNcm2;
};
struct Drum
{
    Id Definition,Version;
    double CoreM,RimM,WidthM,InertiaKgM2,BoreCm;
};
struct Cord
{
    Id Definition,Version;
    double DiameterM,LengthM,LimitN;
};
struct Frame
{
    // The device fixes the chassis, drive and brake. One catalog version
    // names these values as well as the compatible component definitions.
    double SpacingCm,ShaftCm,FaceCm,MaxRimM,MaxWidthM,FairleadM;
    double RotorKgM2,StallNm,FreeRadS,PowerW,Efficiency,BrakeNm,HookN;
    double CatchNs,Acceleration,DescentMs,MinimumM,EnergyCapacityJ;
    double HeadShankRadiusCm=0.;
};
struct Catalog
{
    Id Version;
    Frame Chassis;
    std::span<const Gear> Gears;
    std::span<const Drum> Drums;
    std::span<const Cord> Lines;
};
enum class Result
{
    Ready,Invalid,Fit,Capacity,Range,GearLimit,LineLimit,BrakeLimit,
    Stall,Energy,Busy,Stale,HookLimit
};
struct Report
{
    Result State=Result::Invalid;
    const char* Why="Invalid assembly";
    Id Device=0,Revision=0;
    Part Line{};
    Forge::Tooth Driver{},Driven{};
    double DriverRad=0.,DrivenRad=0.,SpacingCm=0.,CoreM=0.,WidthM=0.,RimM=0.,RadiusM=0.;
    double DiameterM=0.,LengthM=0.,ReachM=0.,LimitN=0.,CapacityM=0.,RetainedM=0.;
    double Ratio=0.,Reduction=0.,InertiaKgM2=0.,DriveN=0.,GearN=0.,HoldN=0.;
    double AllowedN=0.,FreeMps=0.,SpeedMps=0.,InputJ=0.,UsefulJ=0.,HeatJ=0.;
    double DistanceM=0.,Seconds=0.;
    LineV1::Profile Motor{};
    // Up to eight seconds of measured displacement, at 15 samples/s.
    // Engineering is never advanced by the display clock.
    std::array<std::uint16_t,121> Trace{};
    unsigned Samples=0;
    Id CatalogVersion=0;
    double TravelAt(double ElapsedSeconds) const
    {
        if (!Flex::ContactDetail::FiniteCm(ElapsedSeconds) || ElapsedSeconds<=0. || !Samples) return 0.;
        if (ElapsedSeconds>=Seconds) return DistanceM;
        const double Time=ElapsedSeconds*15.;
        const unsigned I=std::min({unsigned(Time),Samples-1,120u});
        const bool Last=I+1>=Samples || I>=120;
        const double Span=Last ? Seconds*15.-I : 1.;
        const double A=DistanceM*Trace[I]/65535.;
        const double B=Last ? DistanceM : DistanceM*Trace[I+1]/65535.;
        return A+(B-A)*std::clamp((Time-I)/std::max(1.e-12,Span),0.,1.);
    }
};

inline Part Make(Id Instance,Id Definition)
{
    const double Phase=(Definition==60 || Definition==72) ? std::numbers::pi/Definition : 0.;
    return {Instance,Definition,1,Phase};
}
inline const Catalog& Field()
{
    // Game stock. Stress and working limits are authored simulation
    // ratings. A single winding layer retains one full turn on the core.
    static constexpr Gear Gears[]={
        {30,1,{30,.2,3.},.6,.000035,18000.},{60,1,{60,.2,3.},.6,.00028,18000.},
        {18,1,{18,.2,3.},.6,.000012,18000.},{72,1,{72,.2,3.},.6,.00048,18000.}};
    static constexpr Drum Drums[]={{10,1,.0275,.035,.140,.00042,.6},{11,1,.0295,.035,.140,.00051,.6}};
    static constexpr double Tail=2.*std::numbers::pi*.028;
    static constexpr Cord Lines[]={{20,1,.001,24.+Tail,4000.},{23,1,.0012,18.+Tail,4600.},
                                    {21,1,.0011,12.+Tail,35.}};
    static constexpr Catalog C{1,{9.,.6,3.,.035,.14,.002,.00034,30.8,3./.014,1500.,
        .8,89.6,4000.,450.,2.4,1.,.52,12000.,.86},Gears,Drums,Lines};
    return C;
}
inline Build Stock(Id Device,Id Owner,std::array<Id,4> Instances,double EnergyJ)
{
    return {Device,1,Owner,Field().Version,Make(Instances[0],30),Make(Instances[1],60),
        Make(Instances[2],10),Make(Instances[3],20),EnergyJ};
}
inline const char* Label(Id Definition)
{
    switch (Definition)
    {
    case 30:return "30-tooth pinion";
    case 60:return "60-tooth wheel";
    case 18:return "18-tooth pinion";
    case 72:return "72-tooth wheel";
    case 10:return "55 mm core";
    case 11:return "59 mm core";
    case 20:return "1 mm field line";
    case 23:return "1.2 mm braid";
    case 21:return "Light cord (35 N)";
    default:return "Unknown fitting";
    }
}
namespace Detail
{
inline bool Number(double X,double Min=0.,double Max=1.e6)
{
    return Flex::ContactDetail::FiniteCm(X) && X>=Min && X<=Max;
}
template<class T>
inline const T* Find(std::span<const T> List,Part Item)
{
    if (!Item.Instance || !Item.Definition || !Item.Version || List.size()>1024) return nullptr;
    const T* Found=nullptr;
    for (const auto& P:List)
    {
        if (P.Definition!=Item.Definition || P.Version!=Item.Version) continue;
        if (Found) return nullptr;
        Found=&P;
    }
    return Found;
}
inline bool Parts(const Build& B)
{
    const Part Active[]={B.Driver,B.Driven,B.Spool,B.Line};
    for (int I=0;I<4;++I)
    {
        if (!Active[I].Instance || !Number(Active[I].AngleRad,-100.,100.)) return false;
        for (int J=0;J<I;++J) if (Active[I].Instance==Active[J].Instance) return false;
    }
    return B.Spool.AngleRad==0. && B.Line.AngleRad==0.;
}
}

// Constant resistance quote. No debit or mutation here. The common drive
// owns acceleration, accepted movement and braking during an actual pull.
inline Report Inspect(const Catalog& C,const Build& B,double LoadN=0.,double TravelM=0.)
{
    using Detail::Number;
    Report R;
    R.Device=B.Device;
    R.Revision=B.Revision;
    R.Line=B.Line;
    auto End=[&](Result Status,const char* Why){R.State=Status;R.Why=Why;return R;};
    const auto& F=C.Chassis;
    if (!C.Version || B.CatalogVersion!=C.Version) return End(Result::Stale,"Catalog changed");
    if (!B.Device || !B.Owner || !B.Revision || !Detail::Parts(B))
        return End(Result::Invalid,"Missing, duplicate or misplaced fitting");
    const auto* A=Detail::Find(C.Gears,B.Driver);
    const auto* Z=Detail::Find(C.Gears,B.Driven);
    const auto* D=Detail::Find(C.Drums,B.Spool);
    const auto* L=Detail::Find(C.Lines,B.Line);
    if (!A || !Z || !D || !L) return End(Result::Invalid,"Part version missing or ambiguous");
    if (!Number(LoadN) || !Number(TravelM,0.,10000.) || !Number(B.EnergyJ,0.,F.EnergyCapacityJ))
        return End(Result::Invalid,"Invalid load, travel or energy");
    for (const double X:{F.SpacingCm,F.ShaftCm,F.FaceCm,F.MaxRimM,F.MaxWidthM,F.FairleadM,
            F.RotorKgM2,F.StallNm,F.FreeRadS,F.PowerW,F.Efficiency,F.BrakeNm,F.HookN,F.CatchNs,
            F.Acceleration,F.DescentMs,F.EnergyCapacityJ,A->WorkingNcm2,Z->WorkingNcm2,
            D->InertiaKgM2,D->CoreM,D->RimM,D->WidthM,L->DiameterM,L->LengthM,L->LimitN})
        if (!Number(X,1.e-7)) return End(Result::Invalid,"Invalid physical definition");
    R.SpacingCm=F.SpacingCm;
    R.Driver=A->Teeth;
    R.Driven=Z->Teeth;
    R.DriverRad=B.Driver.AngleRad;
    R.DrivenRad=B.Driven.AngleRad;
    R.CoreM=D->CoreM;
    R.RimM=D->RimM;
    R.WidthM=D->WidthM;
    R.DiameterM=L->DiameterM;
    R.LengthM=L->LengthM;
    R.LimitN=L->LimitN;
    for (const auto* G:{A,Z})
    {
        const auto& T=G->Teeth;
        if (!Number(G->InertiaKgM2) || !Number(T.Module) || !Number(T.Width) || !Number(T.Pressure))
            return End(Result::Invalid,"Invalid gear blank");
        if (G->BoreCm!=F.ShaftCm || Forge::Pitch(T)-1.25*T.Module<=.5*G->BoreCm || T.Width>F.FaceCm)
            return End(Result::Fit,"Gear does not seat on the shaft");
    }
    constexpr double Pi=std::numbers::pi;
    const double Phase=(R.DriverRad*R.Driver.Count+(R.DrivenRad-Pi)*R.Driven.Count)/(2.*Pi)-.5;
    const auto Mesh=Forge::Evaluate(R.Driver,R.Driven,F.SpacingCm,0.,0.,Phase);
    if (!Mesh.Engaged) return End(Result::Fit,Mesh.Why);
    if (D->BoreCm!=F.ShaftCm || D->CoreM<=.005*D->BoreCm ||
        D->RimM>F.MaxRimM || D->WidthM>F.MaxWidthM)
        return End(Result::Fit,"Spool does not clear the frame");
    if (D->CoreM+L->DiameterM>D->RimM || L->DiameterM>F.FairleadM)
        return End(Result::Fit,"Line fouls the flange or fairlead");
    R.RadiusM=D->CoreM+.5*L->DiameterM;
    R.RetainedM=2.*Pi*R.RadiusM;
    R.CapacityM=std::floor(D->WidthM/L->DiameterM)*R.RetainedM;
    R.ReachM=R.LengthM-R.RetainedM;
    if (R.CapacityM<2.*R.RetainedM || R.LengthM>R.CapacityM || R.ReachM<=F.MinimumM || R.ReachM>10000.)
        return End(Result::Capacity,"Check spool capacity and retained turn");
    const std::array Shafts={ShaftSpec{RotorShaft,F.RotorKgM2+A->InertiaKgM2},
        ShaftSpec{DrumShaft,D->InertiaKgM2+Z->InertiaKgM2}};
    const std::array Links={ShaftLink{RotorShaft,DrumShaft,Coupling::Gear,
        unsigned(R.Driver.Count),unsigned(R.Driven.Count),F.Efficiency}};
    const Transmission Train(Shafts,Links);
    if (!Train.Valid()) return End(Result::Invalid,"Invalid transmission");
    R.Ratio=Train.Ratio(DrumShaft);
    R.Reduction=1./std::abs(R.Ratio);
    R.InertiaKgM2=Train.Inertia();
    const double InputNm=Train.ReflectedLoad(DrumShaft,R.RadiusM);
    R.DriveN=F.StallNm/InputNm;
    // Spur evaluates a 200 N/cm² reference stock. Scale its Lewis limit
    // by the weaker material, retaining actual overlap and pressure angle.
    const double ToothN=Mesh.ForceN*std::min(A->WorkingNcm2,Z->WorkingNcm2)/200.;
    R.GearN=ToothN*Forge::Pitch(R.Driver)*.01/InputNm;
    R.HoldN=F.BrakeNm/R.RadiusM;
    const double Rating=std::min({R.GearN,R.LimitN,R.HoldN,F.HookN});
    R.AllowedN=std::min(Rating,R.DriveN);
    R.FreeMps=std::abs(Train.Rotation(DrumShaft,F.FreeRadS))*R.RadiusM;
    R.Motor={R.RadiusM,F.StallNm*R.Reduction,F.FreeRadS/R.Reduction,F.PowerW,F.Efficiency,
        Rating,std::min(F.CatchNs,Rating*F.CatchNs/F.HookN),F.Acceleration,F.DescentMs,F.MinimumM};
    R.Motor.InertiaKgM2=R.InertiaKgM2*R.Reduction*R.Reduction;
    R.Motor.Device=B.Device;
    R.Motor.Revision=B.Revision;
    R.Motor.Owner=B.Owner;
    if (!R.Motor.Valid()) return End(Result::Invalid,"Drive outside operating range");
    R.CatalogVersion=C.Version;
    if (TravelM>R.ReachM) return End(Result::Range,"Not enough usable line");
    if (LoadN>R.LimitN) return End(Result::LineLimit,"Line working limit exceeded");
    if (LoadN>R.GearN) return End(Result::GearLimit,"Tooth load exceeded");
    if (LoadN>R.HoldN) return End(Result::BrakeLimit,"Brake cannot hold this load");
    if (LoadN>F.HookN) return End(Result::HookLimit,"Hook working limit exceeded");
    if (LoadN>=R.DriveN*(1.-1.e-12)) return End(Result::Stall,"Drive stalled. Fit lower gearing");
    const std::array Loads={ShaftLoad{DrumShaft,LoadN*R.RadiusM}};
    const double TravelRad=TravelM*R.Reduction/R.RadiusM;
    if (TravelRad>1.e6 || Loads[0].Nm>1.e6) return End(Result::Invalid,"Work outside operating range");
    const auto Work=Train.Work(TravelRad,1.e12,Loads);
    if (!Work.Valid) return End(Result::Invalid,"Cannot resolve shaft work");
    R.InputJ=Work.InputJ;
    R.UsefulJ=Work.UsefulJ;
    R.HeatJ=Work.LossJ;
    if (R.InputJ>B.EnergyJ) return End(Result::Energy,"Not enough stored energy");
    R.SpeedMps=R.FreeMps*(1.-Work.InputNm/F.StallNm);
    if (LoadN>0.) R.SpeedMps=std::min(R.SpeedMps,F.PowerW*F.Efficiency/LoadN);
    return End(Result::Ready,"Ready");
}

// A projection, never an inventory writer. Only Core can bind the
// replacement instances to the owner and return removed parts atomically.
inline Report Preview(const Catalog& C,const Build& B,Selection Choice,Build& Next)
{
    const auto Current=Inspect(C,B);
    if (Current.State!=Result::Ready) return Current;
    auto Deny=[](const char* Reason){Report R;R.Why=Reason;return R;};
    if (B.Revision==~Id(0)) return Deny("Revision exhausted");
    Build Proposed=B;
    switch (Choice.Kind)
    {
    case Slot::Pair:Proposed.Driver=Choice.First;Proposed.Driven=Choice.Second;break;
    case Slot::Drum:Proposed.Spool=Choice.First;break;
    case Slot::Cord:Proposed.Line=Choice.First;break;
    default:return Deny("Unknown fitting");
    }
    if (Choice.Kind!=Slot::Pair && Choice.Second!=Part{}) return Deny("One fitting required");
    if (&B==&Next) return Deny("Preview requires separate storage");
    if (Proposed==B) return Deny("Already fitted");
    for (Part P:{Choice.First,Choice.Second})
        for (Part Old:{B.Driver,B.Driven,B.Spool,B.Line})
            if (P.Instance && P.Instance==Old.Instance) return Deny("Part is already installed");
    ++Proposed.Revision;
    const auto Checked=Inspect(C,Proposed);
    if (Checked.State==Result::Ready) Next=Proposed;
    return Checked;
}

// A private, resettable proof mass on a vertical guide. No extra inventory,
// camera, world actors, free energy source or authority here. Evaluate the
// same drive and line as a shot. The host commits a successful debit once.
// The independent reset of the passive test weight returns no shaft work.
inline Report Trial(const Catalog& C,const Build& B,double LoadN=TrialN,double TravelM=TrialM)
{
    const auto Quote=Inspect(C,B,LoadN,TravelM);
    auto Stop=[&](Result Code,const char* Why)
    {
        auto R=Quote;
        R.State=Code;
        R.Why=Why;
        R.SpeedMps=R.InputJ=R.UsefulJ=R.HeatJ=0.;
        return R;
    };
    if (Quote.State!=Result::Ready && Quote.State!=Result::Stall) return Stop(Quote.State,Quote.Why);
    if (LoadN<.01 || TravelM<.001) return Stop(Result::Invalid,"Set a load and travel");
    // The load stop is ahead of the drum stop. Solve the final partial
    // step against carriage position rather than consuming an extra frame.
    const double EndM=std::max(.01,Quote.Motor.MinimumM)+.05;
    const double StartM=EndM+TravelM;
    if (StartM>Quote.ReachM) return Stop(Result::Range,"Leave clearance at the end stop");
    namespace L=LineV1;
    constexpr double G=9.80665;
    const auto Target=B.Owner==1 ? 2u : 1u;
    L::Sample S{{{B.Owner,B.Device,B.CatalogVersion,B.Device,B.Revision},1,1},
        {B.Owner,B.Device,B.Revision,{},{}},{Target,1,1,{},{0.,0.,-StartM*100.}},StartM};
    L::Line Rope;
    L::Drive Drive;
    if (!Rope.Create(S,Quote.ReachM).Ok) return Stop(Result::Invalid,"Cannot install line");
    ++S.Tag.Step;
    const auto Motor=Quote.Motor;
    if (!Rope.Latch(S).Ok || !Drive.Attach(Rope,Motor).Ok)
        return Stop(Result::Invalid,"Cannot seat test load");
    L::Body Anchor{},Mass{};
    Anchor.Motion=L::Mobility::Fixed;
    Mass.Motion=L::Mobility::Free;
    Mass.InverseKg=G/LoadN;
    Mass.AccelerationMs2.Z=-G;
    Report Run=Quote;
    Run.Samples=1;
    for (int Step=0;Step<960;++Step)
    {
        const auto& Current=Rope.Read().Current;
        Anchor.Mount=Current.A;
        Mass.Mount=Current.B;
        auto Tag=Current.Tag;
        ++Tag.Step;
        const double Budget=B.EnergyJ-Drive.Read().InputJ;
        if (Budget<=1.e-9) return Stop(Result::Energy,"Not enough energy to finish");
        const double Before=StartM+Current.B.WorldCm.Z*.01;
        auto Attempt=[&](double H)
        {
            return Drive.Propose(Rope,{Tag,Anchor,Mass,H,Budget,L::Command::Wind,true});
        };
        auto P=Attempt(L::MaxStepS);
        if (!P.Ticket || P.EndsLine()) return Stop(Result::BrakeLimit,"Working limit at take-up");
        if (P.Status==L::Response::Stalled)
        {
            if (Step==0 && (P.InputJ!=0. || P.B.TravelM.Size()>1.e-9 ||
                std::abs(P.TensionN-LoadN)>1.e-5))
                return Stop(Result::Invalid,"Brake failed to hold the test load");
            return Stop(Budget<.001 ? Result::Energy : Result::Stall,"Drive stalled. Fit lower gearing");
        }
        if (Quote.State==Result::Stall) return Stop(Result::Invalid,"Drive disagrees with rated stall");
        if (Before+P.B.TravelM.Z>TravelM+1.e-10)
        {
            double Lo=0.,Hi=P.Seconds;
            for (int Pass=0;Pass<32;++Pass)
            {
                if (!Drive.Cancel(Tag,P.Ticket).Ok) return Stop(Result::Invalid,"Lost end stop ticket");
                const double StepS=std::max(1.e-6,.5*(Lo+Hi));
                P=Attempt(StepS);
                if (!P.Ticket || P.EndsLine()) return Stop(Result::Invalid,"End stop unavailable");
                const double Gap=TravelM-(Before+P.B.TravelM.Z);
                if (std::abs(Gap)<1.e-10) break;
                if (Gap>0.) Lo=StepS; else Hi=StepS;
            }
            if (std::abs(Before+P.B.TravelM.Z-TravelM)>1.e-7)
                return Stop(Result::Invalid,"End stop unresolved");
        }
        if (!Drive.Commit(Rope,{P.Tag,P.Ticket,P.A,P.B,P.InputJ}).Ok)
            return Stop(Result::Invalid,"Travel rejected");
        Mass.VelocityMs.Z+=P.B.ImpulseNs.Z*Mass.InverseKg-G*P.Seconds;
        const double After=StartM+Rope.Read().Current.B.WorldCm.Z*.01;
        const double Time=Run.Seconds+P.Seconds;
        if (Run.Samples<Run.Trace.size() && double(Run.Samples)/15.<=Time)
        {
            const double Fraction=std::clamp((double(Run.Samples)/15.-Run.Seconds)/P.Seconds,0.,1.);
            const double M=Before+(After-Before)*Fraction;
            Run.Trace[Run.Samples++]=std::uint16_t(std::clamp(M/TravelM,0.,1.)*65535.+.5);
        }
        Run.Seconds=Time;
        if (After>=TravelM-1.e-9)
        {
            if (!Drive.Release(Rope,P.Tag).Ok) return Stop(Result::Invalid,"Brake not released");
            // Publish the exact mechanical stop coordinate only after
            // the integrated displacement agrees to 0.1 micrometre.
            if (std::abs(After-TravelM)>1.e-7) return Stop(Result::Invalid,"Missed the mark");
            Run.DistanceM=TravelM;
            Run.InputJ=Drive.Read().InputJ;
            // The carriage comes to rest at the stop. Any residual
            // translation or drum rotation is dissipated in the brake.
            Run.UsefulJ=After*LoadN;
            Run.HeatJ=Drive.Read().HeatJ+.5*Mass.VelocityMs.Dot(Mass.VelocityMs)/Mass.InverseKg;
            if (Run.HeatJ<0. || Run.InputJ>B.EnergyJ || std::abs(Run.InputJ-Run.HeatJ-Run.UsefulJ)>1.e-5)
                return Stop(Result::Invalid,"Work mismatch");
            Run.Why="Reached the mark";
            return Run;
        }
    }
    return Stop(Result::Stall,"Could not reach the mark in eight seconds");
}
}
