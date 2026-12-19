#include "WorkshopOrbit.h"
#include "WorkshopDrive.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Ingenuity::Forge;
    constexpr Vec Centre{0.,0.,140.},Front{-590.,0.,163.};
    WorkshopOrbit View;
    assert((View.Eye()-Front).Norm()<1.e-8);
    const Vec Anchor{0.,105.,193.};
    View.Zoom(4.,Anchor);
    assert(((Anchor-View.Eye())-(Anchor-Front)*(View.Distance/WorkshopOrbit::Range())).Norm()<1.e-8);
    View.Zoom(-4.,Anchor);
    assert((View.Pivot-Centre).Norm()<1.e-8 && (View.Eye()-Front).Norm()<1.e-8);
    Layout Board;
    auto Hub=Make(Kind::Flywheel);
    Hub.Pos=Centre;
    assert(Board.Put(Hub));
    int Checked=0;
    for (int A=-7;A<=7;++A) for (int B=-6;B<=8;++B)
    for (int Step=0;Step<=12;++Step)
    {
        WorkshopOrbit Arm;
        Arm.Turn(A*.22,B*.19);
        Arm.Zoom(Step,Centre);
        const auto Eye=Arm.Eye();
        const auto Pick=Spatial::Nearest(Board,Eye,Centre-Eye);
        assert(Pick.Item==Board.Parts[0].Id);
        assert((Eye-Centre).Norm()<=WorkshopOrbit::Range()+1.e-8);
        for (double Pan : {-512.,1024.})
        {
            Arm.Slide(Pan,Pan);
            Arm.Zoom(11.,Arm.Pivot);
            assert(std::abs(Arm.Pivot.Y)<=245. && Arm.Pivot.Z>=3. && Arm.Pivot.Z<=277.);
            assert(Arm.Eye().X<=-155.999 && Arm.Eye().Z>=37.999 && std::isfinite(Arm.Eye().Norm()));
        }
        ++Checked;
    }
    std::printf("%d camera poses, picked hub and bounded pan PASS\n",Checked);
}
