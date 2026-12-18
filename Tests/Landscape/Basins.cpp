#include "../../Tools/Landscape/Basins.h"
#include "../../Source/UnwrittenLands/Landscape/Mosaic.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>

using namespace Mosaic::Basins;

int main(int argc,char** argv)
{
    for (int i=0;i<3;++i)
    {
        double a=i==0?100.:-100.,b=i==1?100.:-100.,c=i==2?100.:-100.;
        const auto wedge=Clip(12.,a,b,c), allBut=Clip(12.,-a,-b,-c);
        assert(wedge.first==3. && wedge.second==1.);
        assert(allBut.first==9. && allBut.second==5.);
    }
    assert(Clip(3.,0.,0.,-10.).first==0.);
    assert(Clip(3.,0.,100.,0.).second==1.);
    std::array<int,25> box;
    box.fill(240);
    for (int i:{6,7,8,11,12,13,16,17,18}) box[i]=90;
    box[14]=190;
    const auto a=Survey(box,5,2.);
    assert(a.Valid && a.Hollows.size()==1);
    const auto& bowl=a.Hollows[0];
    assert(bowl.Low==6 && bowl.Interior==9 && bowl.AreaM2==16.);
    assert(bowl.FloorCm==90 && bowl.SpillCm==190 && bowl.VolumeM3==16.);
    assert(bowl.WettedM2>bowl.AreaM2 && bowl.CapacityM3>bowl.VolumeM3);
    assert(bowl.CapacityM3<=bowl.WettedM2);
    // This diagonal does not join the centre to the edge. The other does.
    box.fill(240);
    box[12]=box[6]=box[5]=0;
    assert(Survey(box,5,1.).Hollows.size()==1);
    box[8]=box[9]=0;
    assert(Survey(box,5,1.).Hollows.empty());
    assert(!Survey(box,4,1.).Valid && !Survey(box,5,NAN).Valid);
    box[8]=-1000001;
    assert(!Survey(box,5,1.).Valid);

    int inland=0;
    for (unsigned k=0;k<(argc==2 ? 1u : 5u);++k)
    {
        const unsigned seed=argc==2 ? unsigned(std::strtoul(argv[1],nullptr,10)) : 31+97*k;
        Coast::Field field{seed,512.,84.};
        constexpr int side=239;
        std::vector<int> floor;
        for (int y=-119;y<=119;++y)
        for (int x=-119;x<=119;++x)
            floor.push_back(int(std::round(100.*Coast::TerrainHeight(field,7,4.*x,4.*y))));
        const auto survey=Survey(floor,side,4.);
        assert(survey.Valid);
        int high=0,shelf=0,clipped=0;
        double widest=0.;
        for (const auto& h:survey.Hollows)
        {
            assert(h.FloorCm<h.SpillCm && h.Interior>0 && h.VolumeM3>=0.);
            assert(h.WettedM2>=h.AreaM2 && h.CapacityM3>=h.VolumeM3);
            assert(h.CapacityM3<=h.WettedM2*.01*(h.SpillCm-h.FloorCm)+1.e-8);
            if (h.SpillCm-h.FloorCm<15 || h.WettedM2<8.) continue;
            const int x=h.Low%side-119,y=h.Low/side-119;
            const auto geo=Coast::LandformAt(field,x*4.,y*4.,h.FloorCm*.01);
            if (h.FloorCm>200 && h.AreaM2>=32.)
            {
                ++high;
                widest=std::max(widest,h.AreaM2);
            }
            if (h.SpillCm<=120 && h.SpillCm>=0 && geo.Shelf>.4)
            {
                ++clipped;
                if (h.AreaM2>=8.) ++shelf;
            }
        }
        inland+=high;
        std::printf("study %u inland=%d widest_interior_m2=%.1f tidal_shelf=%d with_partial=%d\n",k+1,high,widest,shelf,clipped);
    }
    if (argc!=2) assert(inland>0);
}
