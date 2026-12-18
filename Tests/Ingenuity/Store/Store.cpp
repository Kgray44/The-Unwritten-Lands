// Compile standalone as C++20 with Tests/Ingenuity/Store on the include path.
// Uses the actual Confluence::PortV1::Commit with minimal Unreal type stand-ins.
#include "../../../Source/UnwrittenLands/Engineering/StoreReview.h"
#include "../../../Source/UnwrittenLands/Engineering/Record.h"
#include <cstdlib>
#include <type_traits>

using namespace Ingenuity;
using Store=FStoreDrive::Store;

static void Check(bool Pass,const char* Why)
{
    if (Pass) return;
    std::fprintf(stderr,"FAIL %s\n",Why);
    std::exit(1);
}

int main()
{
    static_assert(!std::is_copy_constructible_v<FStoreDrive>);
    Check(ReviewExchange(),"native review route");
    const FGuid World{1,2,3,4}, Device{5,1,1,1}, Installation{7,1,1,1}, Other{9,1,1,1};
    Store A{World,{2,2,2,2},0,900000000,1000000000,1.5,1.};
    Store B{World,{3,3,3,3},0,100000000,1000000000,0.,1.};
    Machine M;
    for (int I=0;I<4;++I) Check(M.Command(Action::Snap),"assemble");
    for (int I=0;I<4;++I) Check(M.Command(Action::Open),"engage");
    const auto Trial=StoreDetail::Stage(A,B,1.,M.Step);
    Check(bool(Trial),"staged");
    FTanks Initial;
    const auto Rating=Turbine(Initial,1.,M.Step);
    const Confluence::PortV1::FRequest Demand{World,A.Id,B.Id,0,0,M.Step,Rating.FlowM3s,.025,
        Rating.HeadM-Rating.NetHeadM,.7};
    auto Valid=[&](const auto& X) { return StoreDetail::Consistent(A,B,Demand,X); };
    Check(Valid(*Trial),"receipt");
    auto Bad=*Trial;
    Bad.Accepted.AvailableJ+=.01;
    Check(!Valid(Bad),"forged work");
    Bad=*Trial;
    Bad.Accepted.NetHeadM*=.9;
    Check(!Valid(Bad),"forged head");
    Bad=*Trial;
    ++Bad.Accepted.SignedUL;
    Check(!Valid(Bad),"invented microlitre");
    Bad=*Trial;
    Bad.Accepted.SignedM3s*=-1.;
    Check(!Valid(Bad),"wrong flow sign");
    Bad=*Trial;
    Bad.Accepted.SignedM3=std::numeric_limits<double>::quiet_NaN();
    Check(!Valid(Bad),"nonfinite");
    Bad=*Trial;
    ++Bad.B.VolumeUL;
    Check(!Valid(Bad),"unmatched receiver");
    Bad=*Trial;
    ++Bad.A.Revision;
    Check(!Valid(Bad),"wrong revision");
    Bad=*Trial;
    Bad.Accepted.B=A.Id;
    Check(!Valid(Bad),"wrong port");
    const auto Sealed=StoreDetail::Stage(A,B,0.,M.Step);
    Check(Sealed && Sealed->Accepted.SignedUL==0 && Sealed->Accepted.AvailableJ==0.,"zero");
    Bad=*Sealed;
    Bad.Accepted.AvailableJ=.01;
    Check(!Valid(Bad),"zero-flow power");

    // Invalid host bindings fail even if the request agrees with its host.
    FStoreDrive Alias(World,A.Id,Installation,A,B,M);
    FStoreDrive Exhausted(World,Device,Installation,A,B,M,MAX_uint64);
    Check(!Alias.Advance(Alias.Current()) && !Exhausted.Advance(Exhausted.Current()),"invalid host");
    FStoreDrive Drive(World,Device,Installation,A,B,M);
    auto X=A,Y=B;
    auto Copy=M;
    FStoreDrive Another(World,Other,Installation,X,Y,Copy);
    const auto First=Drive.Current();
    Check(!Another.Advance(First) && Copy.Angle==0. && !X.Revision && !Y.Revision,"foreign device");
    // Reach an invalid candidate only after staging accepted flow. The
    // last representable angle below the limit leaves no room to rotate.
    M.Angle=std::nextafter(1.e10,0.);
    Check(M.Valid() && !Drive.Advance(First) && A.VolumeUL==900000000 && B.VolumeUL==100000000 &&
          A.Revision==0 && B.Revision==0 && M.Speed==0. && Drive.Current()==First,"late rollback");
    M.Angle=0.;
    Check(Drive.Advance(First) && M.Speed>0. && !Drive.Advance(First),"retry once");
    for (int I=0;I<60;++I) Check(Drive.Advance(Drive.Current()),"accelerate");
    for (int I=0;I<4;++I) Check(M.Command(Action::Close),"close");
    const auto Closed=Drive.Current();
    const double Before=M.Speed;
    Check(Drive.Advance(Closed) && M.Speed>0. && M.Speed<Before && M.Meter.Water.ShaftJ==0. &&
          A.Revision==Closed.RevisionA && B.Revision==Closed.RevisionB,"coast once");
    const double After=M.Speed;
    Check(!Drive.Advance(Closed) && M.Speed==After,"zero receipt replay");
    Check(M.Command(Action::Brake),"stop");
    for (int I=0;I<3;++I) Check(M.Command(Action::Select),"select pump");
    const auto Held=Drive.Current();
    Check(M.Mode==ReturnPump && !Drive.Advance(Held) && Drive.Current()==Held,"no unmetered pump");
    // Switch back to generation and exercise each selector position.
    // Rewiring does not consume a hydraulic ticket or grant a second debit.
    for (int I=0;I<4;++I) Check(M.Command(Action::Open),"reopen");
    double Worst=0.;
    for (auto Layout : {Wiring::Single,Wiring::Series,Wiring::Parallel,Wiring::Fault,Wiring::Off})
    {
        const auto BeforeSelector=Drive.Current();
        Check(M.Command(Action::Circuit) && M.Mode==Charge && M.Circuit==Layout &&
              Drive.Current()==BeforeSelector,"circuit control");
        const double PreviousLight=M.LightJ;
        for (int I=0;I<60;++I)
        {
            const auto Ticket=Drive.Current();
            const double BatteryBefore=M.Cell.StoredJ,LightBefore=M.LightJ;
            Check(Drive.Advance(Ticket) && !Drive.Advance(Ticket),"circuit replay");
            const auto& E=M.Meter.Electric;
            const double Error=E.InputJ-(M.Cell.StoredJ-BatteryBefore)-(M.LightJ-LightBefore)-E.HeatJ;
            Worst=std::max(Worst,std::abs(M.ResidualJ()));
            Check(M.Valid() && E.Valid && E.Tripped==(Layout==Wiring::Fault) &&
                  A.VolumeUL+B.VolumeUL==1000000000 && std::abs(Error)<1.e-9 &&
                  std::abs(E.LampJ-M.Meter.Board.A.LampJ-M.Meter.Board.B.LampJ)<1.e-9,"DC closure");
        }
        Check((M.LightJ>PreviousLight)==(Layout!=Wiring::Off && Layout!=Wiring::Fault),"load response");
    }
    Check(Worst<1.e-7 && M.Cell.StoredJ>0.,"paired energy closure");
    std::printf("Charge 300 ticks, light_J=%.6f battery_J=%.6f peak_residual_J=%.4g\n",
                M.LightJ,M.Cell.StoredJ,Worst);
    // Reconstruct from an atomic host checkpoint of the two Core stores,
    // step and packed device. Old tickets must fail even with the same
    // device, world, exact volumes, revisions and next sequence number.
    Check(M.Command(Action::Alternator),"engage alternator");
    for (int I=0;I<100;++I) Check(Drive.Advance(Drive.Current()),"start alternator");
    Check(M.Meter.Alternating.Energized && M.LampW(0)>0.,"powered pair");
    const auto Old=Drive.Current();
    X=A;
    Y=B;
    const Identity W{World.A,World.B,World.C,World.D},D{Device.A,Device.B,Device.C,Device.D};
    Payload Packed;
    Check(Encode(M,W,D,Packed),"pack active AC train");
    Machine Resumed;
    Check(Decode(Packed,W,D,Resumed) && !Resumed.Meter.Alternating.Valid,"restore no live reading");
    const FGuid NewInstallation{8,1,1,1};
    FStoreDrive Reload(World,Device,NewInstallation,X,Y,Resumed,Old.Step);
    Check(!Reload.Advance(Old) && X.VolumeUL==A.VolumeUL && Y.VolumeUL==B.VolumeUL &&
          X.Revision==A.Revision && Y.Revision==B.Revision && Reload.Current().Step==Old.Step,
          "exact pre-reload ticket");
    const auto Current=Reload.Current();
    ++X.VolumeUL;
    --Y.VolumeUL;
    Check(!Reload.Advance(Current) && Reload.Current()==Current,"inconsistent checkpoint");
    --X.VolumeUL;
    ++Y.VolumeUL;
    const double Prior=Resumed.LightJ;
    for (int Tick=0;Tick<360;++Tick)
    {
        if (Tick==120 || Tick==240)
            Check(M.Command(Action::Alternator) && Resumed.Command(Action::Alternator),"switch bank");
        const auto Next=Reload.Current();
        Check(Drive.Advance(Drive.Current()) && Reload.Advance(Next) && !Reload.Advance(Next),"advance once");
        Payload Reference,Actual;
        Check(Encode(M,W,D,Reference) && Encode(Resumed,W,D,Actual) && Reference==Actual &&
              X.Revision==A.Revision && Y.Revision==B.Revision && X.VolumeUL==A.VolumeUL &&
              Y.VolumeUL==B.VolumeUL && Resumed.LampW(0)==M.LampW(0) &&
              Resumed.Cell.StoredJ==M.Cell.StoredJ && !Resumed.Meter.Electric.Valid,"continuous match");
        Worst=std::max(Worst,std::abs(Resumed.ResidualJ()));
    }
    Check(Resumed.LightJ>Prior && Worst<1.e-7,"resumed AC work");
    std::printf("Resumed 360 AC ticks, additional light_J=%.6f peak_residual_J=%.4g\n",
        Resumed.LightJ-Prior,Worst);
    Check(Resumed.Command(Action::PumpDrive) && !Reload.Advance(Reload.Current()),"no paired DC pump");
    std::puts("PASS signed receipts, invalid binding, late rollback, coasting, restored AC and replay");
}
