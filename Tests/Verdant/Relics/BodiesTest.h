#include "Verdant/Relics/Bodies.h"
#include <cassert>
#include "ExportFittedBodies.h"
#include <iomanip>
#include <iostream>
#ifdef NDEBUG
#error Keep checks enabled
#endif

namespace Deadwood=Verdant::Relics::Bodies;
using Verdant::Relics::Point;

// Geometry exported to FittedBodies.py. Test the same shapes we hand to
// the native simple-body authoring helper, including all feet and rings.
static void Geometry()
{
    assert(!Deadwood::For(453) && !Deadwood::For(205));
    for (const unsigned code:{451u,452u,454u})
    {
        assert(Deadwood::Covered(code));
        const auto& shape=*Deadwood::For(code);
        if (code!=452)
        {
            const auto lip=Verdant::Arbor::Blowdown::Find(code)->Mouth;
            for (double y:{-.06,0.,.06})
                assert(shape.Clearance({{lip.X-1.60,lip.Y+y,.19},{lip.X+.52,lip.Y+y,.19},.15})>.02);
            assert(shape.Clearance({{lip.X+.52,lip.Y,.21},{lip.X+.52,lip.Y,.24},.23})>.01);
            assert(shape.Clearance({{lip.X+.52,lip.Y,.19},{lip.X+1.4,lip.Y,.19},.15})<0.);
            assert(shape.Clearance({{lip.X+.12,lip.Y,.34},{lip.X+.12,lip.Y,1.46},.34})<0.);
        }
        else
        {
            assert(shape.Clearance({{-.4,0.,.23},{.50,0.,.23},.13})>.005);
            assert(shape.Clearance({{.01,0.,.23},{.80,0.,.23},.08})<0.);
        }
        if (code!=454)
            for (int i=1;i<=59;++i)
            {
                const double x=i*.1;
                for (double radius:{.30,.34,.42})
                {
                    const auto player=[&](double y,double height){
                        return Deadwood::Capsule{{x,y,height+radius},{x,y,height+1.80-radius},radius};
                    };
                    assert(shape.Clearance(player(0.,0.))<0.);
                    assert(shape.Clearance(player(0.,x<1.5 && code==451 ? 1.4 : .76))>0.);
                    if (x>1.6) assert(shape.Clearance(player(.86,0.))>0.);
                }
            }
    }
    ExportFittedBodies();
}

static void Grounded(const Terra::Valley::World& w,const Deadwood::Item& item)
{
    const auto& f=item.Pose;
    const auto& shape=*Deadwood::For(item.Form);
    for (const auto& c:shape.All())
    {
        const auto placed=Deadwood::Place(f,c);
        const auto err=Deadwood::Delta(Deadwood::LocalPoint(f,placed.A),c.A);
        assert(Deadwood::Dot(err,err)<1.e-20);
    }
    if (item.Shelter)
    {
        const auto& den=*item.Shelter;
        assert(den.Token!=den.SourceToken && den.Pose==f && den.Key!=1103724533);
        // A world-vertical centre above actual terrain, not the tilted
        // local Z axis. Span each straight leg with a complete swept ball.
        const double inv=1./std::hypot(f.Forward.X,f.Forward.Y);
        double clearance=1.;
        Point prev{};
        for (int j=0;j<=32;++j)
        {
            const double t=-1.60+2.12*j/32.;
            const double x=f.Origin.X+t*inv*f.Forward.X,y=f.Origin.Y+t*inv*f.Forward.Y;
            const auto ground=w.At(x,y);
            assert(ground);
            const auto q=Deadwood::LocalPoint(f,{x,y,ground->ElevationM+.19});
            if (j) clearance=std::min(clearance,shape.Clearance({prev,q,.15}));
            prev=q;
        }
        assert(clearance>.02);
        std::cout<<"den="<<den.Key<<" sphere gap="<<clearance<<"\n";
    }
    if (item.Event==9537249463940356182ull || item.Event==11056045501478813831ull)
    {
        std::cout<<"uproot "<<item.Event<<std::setprecision(17);
        for (const auto& p:{f.Origin,f.Forward,f.Side,f.Up}) std::cout<<" {"<<p.X<<","<<p.Y<<","<<p.Z<<"}";
        std::cout<<std::endl;
    }
    if (item.Form==454 || item.Form==452)
    {
        const auto eye=f.At(item.Form==454 ? -2.7 : -2.25,item.Form==454 ? -.75 : .86,.94);
        const auto look=f.At(-.12,0.,item.Form==454 ? .36 : .23);
        std::cout<<std::setprecision(10)<<"route "<<item.Event<<" "<<item.Form<<" eye "<<eye.X<<" "<<eye.Y<<" "
                 <<eye.Z<<" look "<<look.X<<" "<<look.Y<<" "<<look.Z<<"\n";
    }
}
