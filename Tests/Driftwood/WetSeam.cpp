#include "../../Source/UnwrittenLands/Driftwood/FallSheet.h"
#include <cassert>
#include <cstdio>

namespace F=Driftwood::Falls;
using F::P;
struct Id
{
    int High=1,Low=7;
    bool IsValid() const { return High || Low; }
    bool operator==(const Id&) const=default;
};
struct Height
{
    double Value;
    bool Known=true;
    bool IsSet() const {return Known;}
    double operator*() const {return Value;}
};
enum class Body { Dry,Channel,Coast };
struct Reading
{
    Id World;
    double ServerSeconds;
    ::Body Body;
    Height SurfaceM;
    double BedM,DepthM;
};
struct Pin {F::Key Frame;P PositionCm;Reading Query;};

int main()
{
    const F::Key k{7,2,3,4,0};
    const F::Site s{k,5,6,8,12,{},{300.,0.,0.},{700.,0.,0.},{1400.,0.,0.},200.,200.};
    F::Feed f{k,2.,.7,1.,{{0.,-150.,490.5},{0.,150.,490.5}},
              {{300.,-150.,0.},{300.,150.,0.}},{300.,0.,0.},{300.,0.,-981.},true,true,true};
    struct Contact {bool Valid,IsCreek; P ParticleVelocity,Normal; double SurfaceZ;};
    const Contact pool{true,true,{50.,0.,0.},{0.,0.,1.},-5.};
    Pin pins[2][F::Columns]{};
    for (int r=0;r<2;++r)
    {
        const F::Edge& e=r ? f.Impact:f.Lip;
        for (int i=0;i<F::Columns;++i)
        {
            const double u=double(i)/F::Across;
            P p=F::blend(e.MinusCm,e.PlusCm,u);
            p.X+=4.*u*(1.-u)*3.;
            p.Y+=4.*u*(1.-u)*(2.*u-1.)*2.;
            p.Z+=(r ? -5.:4.)*4.*u*(1.-u);
            pins[r][i]={k,p,{Id{},2.,Body::Channel,{p.Z*.01},p.Z*.01-.9,.9}};
        }
    }
    F::Sheet sheet;
    int received=0;
    const auto run=[&](){
        return F::presentWet(s,k,2.,f,pool,sheet,P{},.5,
            [&](double,P,P lip,P toe,P,double,double,const Contact&)
            {
                assert(lip.Z==494.5 && toe.Z==-5.);
                ++received;
            },Id{},[&](bool upper,int i)->const Pin& {return pins[upper ? 0:1][i];});
    };
    assert(run() && sheet.Ready && received==1);
    for (int r=0;r<2;++r) for (int i=0;i<F::Columns;++i)
    {
        Pin& pin=pins[r][i];
        const auto& p=sheet.Vertices[F::Down*F::Columns*r+i];
        assert((p.PositionCm-pin.PositionCm).length()==0.);
        const Pin clean=pin;
        for (int j=0;j<9;++j)
        {
            switch(j)
            {
            case 0: pin.Query.DepthM=.001; break;
            case 1: ++pin.Query.World.High; break;
            case 2: pin.Query.ServerSeconds+=.01; break;
            case 3: pin.Query.Body=Body::Coast; break;
            case 4: pin.Query.SurfaceM.Known=false; break;
            case 5: pin.PositionCm.Y+=45.; break;
            case 6: ++pin.Frame.Reach; break;
            case 7: pin.Query.BedM+=.01; break;
            case 8: ++pin.Frame.WaterRevision; break;
            }
            assert(!run() && !sheet.Ready && received==1);
            pin=clean;
        }
    }
    auto wide=f;
    wide.Impact.MinusCm.Y=-300.;
    wide.Impact.PlusCm.Y=300.;
    auto flat=pool;
    flat.SurfaceZ=0.;
    assert(!F::build(s,k,2.,wide,flat,sheet));
    // A slow jet should not accelerate in mid-air to span three metres.
    f.ReleaseCmS.X=f.IncomingCmS.X=50.;
    assert(!run() && received==1);
    assert(F::bounded(150.,100.,125.) && F::bounded(-90.,-120.,-105.));
    assert(!F::bounded(20.,40.,20.1));
    assert(!F::bounded(0.,0.,6.));
    std::printf("Curved wet seam, 18 pins, 162 invalid pin cases and short throw.\n");
}
