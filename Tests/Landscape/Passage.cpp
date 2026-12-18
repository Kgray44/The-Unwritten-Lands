// Isolated check against Core's separate Expedition/ReefPassage.h proposal.
// Build only with that approved include root. No game or authority activation.
#include "Expedition/ReefPassage.h"
#include "../../Source/UnwrittenLands/Landscape/ReefSites.h"
#include "../../Source/UnwrittenLands/Landscape/ReefClearance.h"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <string_view>
#include <cstdlib>
#include <vector>

namespace
{
using namespace Expedition::Reef;
using namespace Mosaic;

ReefSet simulated(unsigned seed)
{
    Coast::Field field{seed,512.,84.};
    std::vector<double> mesh(257*257);
    for (int j=0;j<=256;++j)
    for (int i=0;i<=256;++i)
        mesh[i+j*257]=Coast::TerrainHeight(field,7,4.*(i-128),4.*(j-128));
    auto floor=[&](double x,double y)
    {
        const double a=x*.25+128.,b=y*.25+128.;
        if (a<8. || b<8. || a>=248. || b>=248.) return -100.;
        const int k=int(a)+int(b)*257;
        const double u=a-int(a),v=b-int(b);
        return u+v<=1. ? mesh[k]*(1.-u-v)+mesh[k+1]*u+mesh[k+257]*v :
            mesh[k+258]*(u+v-1.)+mesh[k+1]*(1.-v)+mesh[k+257]*(1.-u);
    };
    ReefSearch all,phased;
    assert(all.Advance(field,7,floor,96));
    for (int i=0;i<24;++i) phased.Advance(field,7,floor,4);
    assert(all.Finish()==phased.Finish());
    return all.Finish();
}

struct Envelope
{
    double HalfLength,HalfBeam,Below,Above;
};

template<class Sweep=Passage>
void check(const ReefSet& data,Envelope occupied)
{
    assert(data.Count>0 && data.Count<=4);
    const std::span<const ReefSite> sites(data.Sites.data(),data.Count);
    const auto& arch=sites.front();
    assert(arch.Arch);
    const double scale=arch.ScaleThousandths*.001;
    constexpr bool WithArc=requires(Sweep path) { path.PathErrorCm; };
    auto run=[&](const ReefSite& site,double offset,double yaw,double rotation,Envelope hull,bool reverse,double curve=0.)
    {
        const double bearing=site.YawMilliDegrees*.001;
        const double theta=bearing*ReefSearch::Pi/180.;
        const auto at=[&](double along)
        {
            return Point{site.Xcm+along*std::cos(theta)-offset*std::sin(theta),
                         site.Ycm+along*std::sin(theta)+offset*std::cos(theta),0.};
        };
        const double start=reverse ? 2300. : -2300.;
        Sweep path{at(start),at(-start),std::remainder(bearing+yaw+(reverse ? 180. : 0.),360.),
                           rotation,hull.HalfLength,hull.HalfBeam,hull.Below,hull.Above};
        // Arc of the keel is independent of steering angle. Legacy 097
        // trials retain a linear chord and their original measurements.
        if constexpr (WithArc)
            path.PathErrorCm=ArcErrorCm(path.StartKeelCm,path.EndKeelCm,curve);
        else assert(curve==0.);
        return PassageHit<ReefSite,ReefPrism>(sites,ArchPrisms,StackPrisms,path);
    };
    int clear=0;
    for (bool reverse:{true,false})
    {
        const Envelope gauge{170.,100.,25.,220.};
        assert(run(arch,0.,0.,0.,gauge,reverse).Impact.Result==State::Clear);
        for (const auto& s:sites)
        {
            const auto touch=run(s,s.Arch ? 800.*scale : 0.,0.,0.,gauge,reverse);
            assert(touch.Impact.Result==State::Blocked && touch.SiteKey==s.Key);
            assert(touch.Impact.Time>0. && touch.Impact.Time<1.);
        }
        const auto roof=run(arch,0.,0.,0.,{180.,80.,20.,710.*scale},reverse);
        assert(roof.Impact.Result==State::Blocked && roof.SiteKey==arch.Key);
        for (int turn=-45;turn<=45;++turn)
        {
            const auto hit=run(arch,0.,0.,turn,occupied,reverse);
            assert(hit.Impact.Result!=State::Invalid);
            if (hit.Impact.Result==State::Clear) ++clear;
            else assert(hit.SiteKey==arch.Key);
        }
    }
    int tenths=-1;
    if constexpr (WithArc)
    {
        bool blocked=false;
        for (int i=0;i<=180;++i)
        {
            const auto left=run(arch,0.,0.,0.,occupied,false,.1*i);
            const auto right=run(arch,0.,0.,0.,occupied,true,-.1*i);
            assert(left.Impact.Result!=State::Invalid && left.Impact.Result==right.Impact.Result);
            if (left.Impact.Result==State::Blocked) blocked=true;
            else { assert(!blocked); tenths=i; }
        }
        const auto invalid=run(arch,0.,0.,0.,occupied,false,181.);
        assert(invalid.Impact.Result==State::Invalid);
    }
    int straight=0;
    for (int cm=0;cm<=400;++cm)
    {
        if (run(arch,cm,0.,0.,occupied,false).Impact.Result!=State::Clear ||
            run(arch,-cm,0.,0.,occupied,false).Impact.Result!=State::Clear) break;
        straight=cm+1;
    }
    std::printf("sites=%d scale=%d straight_margin_cm=%d clear_center_sweeps=%d/182",
                data.Count,arch.ScaleThousandths,straight-1,clear);
    if constexpr (WithArc) std::printf(" arc_tenths=%d",tenths);
    std::puts("");
}
}

int main(int argc,char** argv)
{
    if (argc!=5 && argc!=6) return 2;
    const Envelope hull{std::atof(argv[1]),std::atof(argv[2]),std::atof(argv[3]),std::atof(argv[4])};
    if (argc==6 && std::string_view(argv[5])=="--capture")
    {
        // Input only from one developer walk, already checked for one
        // digest. This does not confer server authority on the capture.
        ReefSet set;
        if (!(std::cin>>set.Count) || set.Count<1 || set.Count>4) return 2;
        for (int i=0;i<set.Count;++i)
        {
            auto& s=set.Sites[i];
            if (!(std::cin>>s.Key>>s.Xcm>>s.Ycm>>s.YawMilliDegrees>>s.ScaleThousandths)) return 2;
            s.Arch=i==0;
        }
        check(set,hull);
    }
    else if (argc==6) check(simulated(unsigned(std::strtoul(argv[5],nullptr,10))),hull);
    else for (unsigned s:{31u,267u,1922u,5129u,16u}) check(simulated(s),hull);
}
