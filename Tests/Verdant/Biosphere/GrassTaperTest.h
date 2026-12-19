#pragma once
#include "Verdant/Biosphere/GrassTaper.h"
#include "Verdant/GroundGrass.h"
#include "CoastRoots.h"
#include <set>

// Bounded signed bank study. Core Meadow.cpp, main candidates only, before
// stone pruning, extra stone fringe and final root-plane adjustment.
// This does not predict all displayed centres or claim pixel coverage.
namespace TaperTest
{
namespace Bank=W::FreshBank;
using Tile=std::pair<int,int>;
struct Tuft {double X,Y,Height;};
inline std::optional<Tuft> Meadow(const InitialFloor& s,const W::World& w,const W::Canopy& canopy,int i,int j)
{
    const auto& f=w.Field;
    const auto draw=[&](unsigned k){return Coast::Unit(f.Seed,i,j,15670+k);};
    const double bend=.42*f.Noise(i,j,6.4,15701);
    const double x=i+.5+.29*(draw(0)-.5)+.72*bend,y=j+.5+.61*(draw(1)-.5)-.37*bend;
    if (x*x+y*y>.85*f.Radius*f.Radius) return {};
    const auto face=Coast::RillFace(x*.25,y*.25);
    const int k=257*(face.Y+128)+face.X+128;
    const double grade=std::max(std::abs(s.Grid[k+face.Step]-s.Grid[k]),
                                std::abs(s.Grid[k+257*face.Step]-s.Grid[k]))/400.;
    const auto z=s.Ground(x,y);
    if (z<1.3 || (z<4.8 && draw(12)<Coast::LandformAt(f,x,y,z).Sand)) return {};
    const auto soil=w.MaterialAt(x,y);
    if (!soil || soil->Bedrock>.72) return {};
    const auto h=Verdant::Wildwood::Habitat(f,x,y,z,grade,soil->Moisture);
    const auto sample=canopy.At(w,x,y);
    assert(sample);
    const auto swale=Verdant::Wildwood::Swale(f,x,y,*sample);
    if (draw(2)>=2.35f*.52*h.Cover*swale.Density) return {};
    return Tuft{x,y,h.Height*swale.Stature*(.74+.52*draw(4))};
}

inline void Test(const InitialFloor& s,const W::World& w,const W::Canopy& c,std::uint64_t token,
                 const Bank::Reader& bank,std::uint64_t ids)
{
    using Mask=Bank::GrassTaper;
    const auto n=*bank.Count(w,c,token);
    assert(n && !Mask::Build(w,c,token+1,bank,n,ids) && !Mask::Build(w,c,token,bank,n-1,ids));
    assert(!Mask::Build(w,c,token,bank,n,ids^1) && !Mask::Build(w,c,token,bank,65,ids));
    const auto mask=Mask::Build(w,c,token,bank,n,ids);
    assert(mask && !mask->At(w,c,token+1,0.,0.,1.) && !mask->At(w,c,token,0.,0.,0.));
    assert(!mask->At(w,c,token,512.,0.,1.) && !mask->At(w,W::Canopy{},token,0.,0.,1.));
    assert(mask->At(w,c,token,0.,0.,1.)->HeightScale==1.);
    std::set<Tile> survey;
    std::vector<W::Bud> roots;
    const auto tile=[](double x){return int(std::floor(x/12.));};
    for (std::size_t k=0;k<n;++k)
    {
        const auto b=bank.Get(w,c,token,k)->Plant;
        roots.push_back(b);
        assert(std::abs(mask->At(w,c,token,b.X,b.Y,1.)->HeightScale-.47)<1.e-12);
        for (int j=tile(b.Y-1.7);j<=tile(b.Y+1.7);++j)
        for (int i=tile(b.X-1.7);i<=tile(b.X+1.7);++i) survey.emplace(i,j);
    }
    std::vector<std::vector<Tuft>> cells;
    for (const auto& [ix,iy]:survey)
    {
        auto& row=cells.emplace_back();
        for (int j=iy*12;j<iy*12+12;++j)
        for (int i=ix*12;i<ix*12+12;++i)
            if (const auto blade=Meadow(s,w,c,i,j)) row.push_back(*blade);
    }
    std::vector<double> scales;
    int changed=0,seams=0;
    double peak=0.,elapsed=0.,ratio=0.;
    for (const auto& row:cells)
    {
        std::array<Mask::Adjustment,144> answers{};
        const auto start=Clock::now();
        for (std::size_t i=0;i<row.size();++i)
        {
            const auto& p=row[i];
            answers[i]=mask->At(w,c,token,p.X,p.Y,p.Height).value();
        }
        const auto cost=Milliseconds(start);
        peak=std::max(peak,cost);
        elapsed+=cost;
        for (std::size_t i=0;i<row.size();++i)
        {
            const auto& p=row[i];
            const auto& hint=answers[i];
            const double h=hint.HeightScale;
            assert(h>=.47*p.Height-1.e-12 && h<=p.Height);
            scales.push_back(h);
            // Anchor, both sides of the actual broad root hull, two grades.
            for (const auto& normal:{FVector(0.,0.,1.),FVector(-.46,.2,1.).GetSafeNormal()})
            {
                const auto side=(normal^FVector(1.,0.,0.)).GetSafeNormal();
                const auto across=side^normal;
                const auto pivot=FVector(p.X*100.,p.Y*100.,100.*s.Ground(p.X,p.Y));
                const auto oldBase=pivot-normal*(6.*p.Height);
                const auto newBase=(pivot+normal*hint.ShiftAlongUpCm)-normal*(6.*h);
                const auto error=(newBase-oldBase).GetAbs();
                assert(error.X+error.Y+error.Z<1.e-9);
                if (h<p.Height)
                {
                    const auto floor=[&](double x,double y){return 100.*s.Ground(.01*x,.01*y);};
                    assert(std::abs(Coast::MarramSeat(oldBase,across,side,25.,floor)-
                                    Coast::MarramSeat(newBase,across,side,25.,floor))<1.e-8);
                }
            }
            if (h==p.Height) continue;
            ++changed;
            ratio+=h/p.Height;
            bool close=false,cross=false;
            for (const auto& r:roots)
            {
                if (std::hypot(r.X-p.X,r.Y-p.Y)>=r.RadiusM+.70) continue;
                close=true;
                cross|=tile(p.X)!=tile(r.X) || tile(p.Y)!=tile(r.Y);
            }
            assert(close);
            seams+=cross;
        }
    }
    assert(changed && seams);
    for (auto it=cells.rbegin();it!=cells.rend();++it)
        for (auto q=it->rbegin();q!=it->rend();++q)
        {
            assert(mask->At(w,c,token,q->X,q->Y,q->Height)->HeightScale==scales.back());
            scales.pop_back();
        }
    assert(scales.empty());
    std::printf("taper tiles=%zu affected=%d across=%d ratio=%.5f bytes=%zu ms=%.5f peak=%.5f\n",
        cells.size(),changed,seams,ratio/changed,sizeof(Mask),elapsed,peak);
    for (const auto& r:roots)
    {
        if (r.Id!=879193228074ull && r.Id!=879193227978ull && r.Id!=999452312454ull && r.Id!=999452312134ull)
            continue;
        int affected=0;
        double minRatio=1.;
        for (const auto& row:cells)
        for (const auto& p:row)
        {
            if (std::hypot(r.X-p.X,r.Y-p.Y)>=r.RadiusM+.70) continue;
            const auto h=mask->At(w,c,token,p.X,p.Y,p.Height)->HeightScale;
            minRatio=std::min(minRatio,h/p.Height);
            affected+=h<p.Height;
        }
        std::printf("photo code=%u affected=%d min=%.4f\n",r.Code,affected,minRatio);
    }
}
}
