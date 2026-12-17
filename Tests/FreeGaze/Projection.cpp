#include "../../Source/UnwrittenLands/Camera/GazeProjection.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace FreeGaze;
    using namespace Unwritten::Perception;
    // Forward +X, right +Y, up +Z. Eye at X=4m. 10 cm near plane.
    FProjection::FMatrix M{{{0.,0.,0.,1.},{1.,0.,0.,0.},{0.,1.777,0.,0.},{0.,0.,10.,-400.}}};
    FViewPair Pair;
    assert(Pair.Current.Set(M,{400.,0.,0.}));
    assert(Pair.Current.EyeMetres.X==4.);
    const auto Sees = [](const FCameraFrustum& View, double X, double Y, double Z=0.)
    {
        return View.Frustum.Potential({{X,Y,Z},{.001,.001,.001},0.});
    };
    assert(!Sees(Pair.Current,4.04,0.) && Sees(Pair.Current,4.11,0.));
    assert(!Sees(Pair.Current,0.,0.) && Sees(Pair.Current,100000.,0.));
    assert(Sees(Pair.Current,6.,1.99) && !Sees(Pair.Current,6.,2.1));
    assert(Sees(Pair.Current,6.,0.,1.1) && !Sees(Pair.Current,6.,0.,1.16));
    const double Zoom=ZoomScale(90.,36.);
    assert(Zoom>3.07 && Zoom<3.08);
    M[1][0]*=Zoom;
    M[2][1]*=Zoom;
    assert(Pair.Predicted.Set(M,{400.,0.,0.}));
    assert(!Sees(Pair.Predicted,6.,1.) && Sees(Pair.Predicted,6.,.6));
    // A lens shift must displace the accepted region without shifting the eye.
    M[0][0]=.5;
    M[3][0]=-200.;
    assert(Pair.Predicted.Set(M,{400.,0.,0.}));
    assert(!Sees(Pair.Predicted,6.,.45) && Sees(Pair.Predicted,6.,-.45));
    // A 90-degree turn faces +Y. The view must not inherit the old frustum.
    FProjection::FMatrix Turn{{{-1.,0.,0.,0.},{0.,0.,0.,1.},{0.,1.777,0.,0.},{400.,0.,10.,0.}}};
    assert(Pair.Predicted.Set(Turn,{400.,0.,0.}));
    assert(Sees(Pair.Predicted,4.,2.) && !Sees(Pair.Predicted,6.,0.));
    assert(!Sees(Pair.Current,4.,2.) && Sees(Pair.Current,6.,0.));
    assert(ZoomScale(90.,180.)==0. && ZoomScale(0.,50.)==0.);
    assert(!Pair.Predicted.Set(FProjection::FMatrix{},{400.,0.,0.}));
    assert(!Pair.Predicted.Frustum.Valid && Sees(Pair.Predicted,-6.,4.));
    M[0][1]=std::numeric_limits<double>::quiet_NaN();
    assert(!Pair.Predicted.Set(M,{400.,0.,0.}));
    assert(!Pair.Current.Set(Turn,{M[0][1],0.,0.}) && !Pair.Current.Frustum.Valid);
    std::puts("GAZE_PROJECTION PASS");
}
