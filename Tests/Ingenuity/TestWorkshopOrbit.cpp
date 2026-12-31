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
    // An ordinary AdjustView commits Turn then Slide before an optional
    // Zoom. No extra zoom or next-frame zero turn repairs a pure pan.
    // Check the actual intermediate eye, as the native camera ignores its
    // own stand in collision sweeps and relies on the front/shoe bounds.
    int PanCases=0,Failed=0,NeutralMoved=0;
    double Closest=-156.;
    for (double Az:{0.,.5,.8,.98}) for (double El:{-.4,-.2,0.,.1,.3})
    for (double Zoom:{5.,10.,15.,20.}) for (double Pan:{-.1,-.2,-.4,-.8,-1.})
    {
        WorkshopOrbit Arm;
        Arm.Turn(Az,El-Arm.Elevation);
        Arm.Slide(0.,0.);
        Arm.Zoom(Zoom,Arm.Pivot);
        Arm.Turn(0.,0.);
        Arm.Slide(0.,Pan*Arm.Distance);
        const auto Eye=Arm.Eye();
        Closest=std::max(Closest,Eye.X);
        if (Eye.X>-156.+1.e-8 || Eye.Z<38.-1.e-8) ++Failed;
        // On the next pure neutral update the camera must not suddenly
        // back away from the crank to repair a missed constraint.
        Arm.Turn(0.,0.);
        Arm.Slide(0.,0.);
        if ((Arm.Eye()-Eye).Norm()>1.e-8) ++NeutralMoved;
        ++PanCases;
    }
    std::printf("%d ordinary pans, blocked-clearance violations=%d neutral corrections=%d max eye x=%.8f cm\n",
        PanCases,Failed,NeutralMoved,Closest);
    assert(!Failed && !NeutralMoved);
    // Repeated native-order inputs, including diagonal pan at the
    // low pivot and both sides of the cabinet. Check every committed pose.
    int Sequences=0;
    for (double Az:{-.98,-.5,0.,.5,.98}) for (double El:{-.42,0.,.7})
    for (double X:{-.8,0.,.8}) for (double Y:{-.8,.0,.8})
    for (double Zoom:{-5.,0.,5.,10.})
    {
        WorkshopOrbit Arm;
        for (int Step=0;Step<8;++Step)
        {
            const double Sign=Step%2 ? -1. : 1.;
            Arm.Turn(Sign*Az,Sign*El);
            Arm.Slide(Sign*X*Arm.Distance,Sign*Y*Arm.Distance);
            if (Zoom!=0.) Arm.Zoom(Sign*Zoom,{0.,Sign*105.,193.});
            const auto Eye=Arm.Eye();
            assert(Eye.X<=-156.+1.e-8 && Eye.Z>=38.-1.e-8);
            assert(std::abs(Arm.Pivot.Y)<=245. && Arm.Pivot.Z>=3. && Arm.Pivot.Z<=277.);
            assert(std::isfinite(Eye.Norm()) && Arm.Distance<=WorkshopOrbit::Range()+1.e-8);
            const auto Before=Eye;
            Arm.Turn(0.,0.); Arm.Slide(0.,0.);
            assert((Arm.Eye()-Before).Norm()<1.e-8);
            ++Sequences;
        }
    }
    std::printf("%d repeated diagonal/orbit/reset-neutral poses held both clearance bounds\n",Sequences);
    std::printf("%d camera poses, picked hub and bounded pan PASS\n",Checked);
}
