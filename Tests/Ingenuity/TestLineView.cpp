#include "SharedLine.h"
#include "LineView.h"
#include <cstdio>
#include <limits>

int main()
{
    using namespace Ingenuity::LineV1;
    constexpr Point Eye{2.e8,-3.e8,50.};
    const auto Near=[](double A,double B){return std::abs(A-B)<1.e-10;};
    MeshView V{Eye,{1.,0.,0.},1.6/1280.,2.5};
    if (MeshView{}.DrawRadius(.05,Eye,{2000.,0.,0.})!=.05 ||
        V.DrawRadius(.05,Eye,{10.,0.,0.})!=.05 ||
        V.DrawRadius(.05,Eye,{-2000.,0.,0.})!=.05 ||
        !Near(V.DrawRadius(.05,Eye,{1000.,0.,0.}),1.25) ||
        !Near(V.DrawRadius(.06,Eye,{1000.,700.,0.}),1.50) ||
        !Near(V.DrawRadius(.06,Eye,{2400.,0.,0.}),3.00)) return 1;
    Line Rope;
    const Sample S{{{1,2,3,4,5},1,1},{1,2,3,{},Eye},{2,3,4,{},Eye+Point{1500.,0.,0.}},16.};
    if (!Rope.Create(S,24.).Ok) return 2;
    const auto Original=Rope.Read();
    Ingenuity::Flex::Span<12> Body;
    bool Changed=false;
    if (!Shape(Body,Original,Eye,0.,Changed).Ok) return 3;
    const auto Pose=Body.Nodes;
    const double R=V.DrawRadius(.05,Eye,Pose.back());
    V.EyeWorldCm.X+=500.;
    if (!Near(R,1.875) || !Near(V.DrawRadius(.05,Eye,Pose.back()),1.25)) return 4;
    V.Forward.X=std::numeric_limits<double>::quiet_NaN();
    if (V.DrawRadius(.05,Eye,Pose.back())!=.05 || Rope.Read()!=Original || Body.Nodes!=Pose) return 5;
    std::puts("PASS physical width, projected diameter, braid ratio, clip, origin, near and rear, camera, invalid hint, unchanged span");
}
