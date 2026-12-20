// Compile separately from the editor. Uses the actual shared surface.
#include "../../Source/UnwrittenLands/CoastSwash.h"
#include <cassert>
#include <cstdio>

int main()
{
    const Coast::Plume river{119.,-16.,.6,.8,.28};
    int checks=0;
    assert(Coast::MouthContact({},119.,-16.)==0.);
    assert(Coast::MouthContact(river,119.,-16.)==1.);
    assert(Coast::MouthContact(river,119.-9.6,-16.+7.2)==0.);
    assert(Coast::MouthContact(river,119.+12.,-16.+16.)<1.e-12);
    for (double side:{-1.,1.})
    {
        double previous=1.;
        for (int cm=0;cm<=900;++cm)
        {
            const double y=side*cm*.01;
            const double joint=Coast::MouthContact(river,119.-.8*y,-16.+.6*y);
            assert(joint>=0. && joint<=previous+1.e-10 && previous-joint<.08);
            previous=joint;
        }
        assert(previous==0.);
    }
    for (double wet:{0.,.5,1.}) for (double gain:{0.,.8,1.8})
    for (int frame=0;frame<120;++frame)
    {
        const auto flow=river.WithRunoff(wet);
        const double t=frame/24.;
        for (double x:{119.,122.,192.})
        {
            const double y=-16.+(x-119.)*4./3.;
            double drift=-1.;
            const auto raw=Coast::AtPoint(x,y,t,1.45,gain,.65,true);
            const auto plain=Coast::ShorePoint(x,y,t,1.45,gain,.65,true,0.,0.,flow,&drift);
            assert(plain.Height==raw.Height && plain.SlopeX==raw.SlopeX && plain.SlopeY==raw.SlopeY);
            assert(plain.Wet && plain.VZ==raw.VZ && drift>=0. && drift<=.48);
            assert(x<130. ? drift>.1 : drift==0.);
            assert(std::abs(plain.VX-raw.VX-.6*drift)<1.e-10);
            assert(std::abs(plain.VY-raw.VY-.8*drift)<1.e-10);
            const auto shown=Coast::ShorePoint(x,y,t,1.45,gain,.65,true,1.,0.,flow);
            assert(shown.Wet && shown.VX==plain.VX && shown.VY==plain.VY);
            ++checks;
        }
    }
    // Two metres downstream and 3.5 m off axis lie outside the dry
    // jet. During runoff, the same point is inside the shared plume.
    for (const double side:{-3.5,3.5})
    {
        const double x=river.X+2.*river.U-side*river.V;
        const double y=river.Y+2.*river.V+side*river.U;
        double previous=0.;
        for (int i=0;i<=100;++i)
        {
            const auto flow=river.WithRunoff(.01*i);
            const double weight=Coast::MouthContact(flow,x,y);
            double transport=0.;
            Coast::ShorePoint(x,y,0.,1.45,0.,.65,true,0.,0.,flow,&transport);
            assert(weight>=previous-1.e-10 && weight<=1.);
            assert(std::abs(weight-Coast::Ramp(0.,.08,transport/.48))<1.e-9);
            if (!i) assert(weight==0.);
            previous=weight;
        }
        assert(previous==1.);
    }
    for (double reach:{0.,1.})
    {
        double previous=-1.;
        for (int mm=3000;mm<=4000;++mm)
        {
            double drift=-1.;
            const auto q=Coast::ShorePoint(119.,-16.,0.,.001*mm,0.,.65,true,reach,0.,river,&drift);
            assert(q.Wet && drift>=0. && drift<=.48);
            if (previous>=0.) assert(previous>=drift && previous-drift<.00081);
            previous=drift;
        }
        assert(previous==0.);
    }
    double drift=-1.;
    assert(!Coast::ShorePoint(119.,-16.,0.,-.3,0.,0.,false,0.,0.,river,&drift).Wet && drift==0.);
    assert(Coast::ShorePoint(119.,-16.,0.,-.3,0.,0.,false,0.,.45,river,&drift).Wet && drift>.47);
    std::printf("Disabled swash, matching horizontal transport, dry bed and contour taper passed, %d cases.\n",checks);
}
