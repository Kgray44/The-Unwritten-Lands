#include "../../Source/UnwrittenLands/Engineering/Record.h"
#include <cassert>
#include <cstdio>

using namespace Ingenuity;
int main()
{
    constexpr Identity World{1,1,1,1}, Id{2,2,2,2};
    using Tool=Reciprocator;
    assert(std::abs(Tool::Distance(2*Tool::Pi)-4.*Tool::Radius)<1.e-12);
    Machine M;
    for (int I=0; I<4; ++I) assert(M.Command(Action::Snap));
    for (int I=0; I<4; ++I) assert(M.Command(Action::Open));
    assert(M.Command(Action::Select));
    for (int I=0; I<360; ++I) M.Advance(M.Step);
    for (int I=0; I<4; ++I) assert(M.Command(Action::Close));
    for (int I=0; I<3; ++I) assert(M.Command(Action::Select));
    assert(M.Mode==Saw && M.Speed==0.);
    const double Water=M.Tanks.UpperM3;
    const double ChargeJ=M.Cell.StoredJ;
    int Reversals=0;
    for (int I=0; I<600; ++I)
    {
        const double Old=M.Tool.Angle, Before=M.Tool.WorkJ();
        M.Advance(M.Step);
        assert(M.Valid() && M.Tanks.UpperM3==Water);
        const double New=M.Tool.Angle;
        if (int(New/Tool::Pi)!=int(Old/Tool::Pi)) ++Reversals;
        const double Work=M.Tool.WorkJ()-Before;
        assert(New>=Old && New-Old<=Tool::MaxRadS*M.Step+1.e-10);
        assert(Work>=0. && Work+Tool::DragNm*(New-Old)<=M.Meter.Electric.MotorJ*Tool::BeltEfficiency+1.e-9);
        const double RodY=Tool::Position(New)-Tool::Radius*std::cos(New);
        const double RodZ=Tool::Radius*std::sin(New);
        assert(std::abs(std::hypot(RodY,RodZ)-Tool::Rod)<1.e-10);
        if (I==83)
        {
            Machine Restored;
            Payload Data{};
            assert(Encode(M,World,Id,Data) && Decode(Data,World,Id,Restored));
            assert(Restored.Tool.Angle==New);
            M=Restored;
        }
    }
    assert(M.Quiet() && M.Cell.StoredJ==0. && Reversals>5);
    assert(M.Tool.WorkJ()>0 && M.Tool.WorkJ()<ChargeJ);
    std::printf("Dry saw %.4f J from %.4f J, %.5f m travel, %d reversals, residual %.4g J\n",
        M.Tool.WorkJ(),ChargeJ,Tool::Distance(M.Tool.Angle),Reversals,M.ResidualJ());
}
