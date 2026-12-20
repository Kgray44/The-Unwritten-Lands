#include "../../Source/UnwrittenLands/Driftwood/BankDirection.h"
#include <cassert>
#include <cstdio>

namespace B=Driftwood::Bar;

int main()
{
    const B::Frame now{8,7,91,44,9,10.};
    unsigned checked=0;
    for (double side:{-1.,1.})
    {
        const B::Row a{now,12,2,{1,0,0.,0.,0.,.85,.6,.0},{2,0,0.,side*12.,0.,.8,.4,.0},8.,6.,2.};
        const B::Row b{now,13,3,{3,1,4.,1.,0.,.85,.6,.0},{4,2,4.,1.+side*12.,0.,.8,.4,.0},8.,6.,2.};
        const B::Cut ca{now,1,2,B::Shape::DryBar,4.2,2.4};
        const B::Cut cb{now,3,4,B::Shape::DryBar,4.2,2.4};
        for (int reach:{0,3})
        {
            B::Evidence permit{now,1,2,3,4,B::Boundary::InnerDryBank,reach};
            const auto edge=B::inner(now,reach,a,b,ca,cb,permit);
            assert(edge && edge->Ny*side*(reach==0?1.:-1.)>0.);
            assert(!B::inner(now,3-reach,a,b,ca,cb,permit));
            const B::Evidence spill{now,1,2,3,4,B::Boundary::OpenLip,3-reach};
            assert(!B::inner(now,3-reach,a,b,ca,cb,spill));
            const auto& e=*edge;
            for (double along:{-1.3,0.,1.3}) for (double into:{-1.4,-.3,0.,.3,.6,1.4,3.})
            for (int gap=1;gap<=1750;gap+=3)
            {
                const double d=gap*.001;
                B::Tap p{6,0,e.X+e.Tx*2.-e.Nx*d,e.Y+e.Ty*2.-e.Ny*d,0.,.3,
                         e.Tx*along+e.Nx*into,e.Ty*along+e.Ny*into};
                auto out=e.detail(now,reach,p);
                assert(out && std::abs(out->U*e.Tx+out->V*e.Ty-along)<1.e-10);
                const double n=out->U*e.Nx+out->V*e.Ny;
                assert(n*.4<=d+1.e-10 && std::hypot(out->U,out->V)<=std::hypot(p.U,p.V)+1.e-10);
                if (into<0. || d>1.125*.4*into+1.e-10)
                    assert(out->U==p.U && out->V==p.V);
                if (gap==1)
                {
                    auto stale=now;stale.Water++;
                    assert(!e.detail(stale,reach,p) && !e.detail(now,3-reach,p));
                    p.DepthM=0.;
                    assert(!e.detail(now,reach,p));
                }
                ++checked;
            }
            for (const auto role:{B::Boundary::OpenLip,B::Boundary::Joined,
                                  B::Boundary::OpenWater,B::Boundary::Unknown})
            {
                permit.Kind=role;
                assert(!B::inner(now,reach,a,b,ca,cb,permit));
            }
            permit.Kind=B::Boundary::InnerDryBank;
            permit.SideA++;
            assert(!B::inner(now,reach,a,b,ca,cb,permit));
        }
    }
    std::printf("%u synthetic forward direction checks\n",checked);
}
