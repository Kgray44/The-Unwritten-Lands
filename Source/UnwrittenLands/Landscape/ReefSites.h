#pragma once
#include "Mosaic.h"

// Shared immutable transform proposal. No actors, view, climate, live water,
// random stream or submitted meshes needed. Call only after a supported
// island is ready. Height takes island XY metres and returns relative metres
// from FloorAt (or -100 outside). Publish the authority's accepted integer
// records with the matching world, recipe, authored revision and digest.
namespace Mosaic
{
struct ReefSite
{
    std::uint64_t Key=0;
    int Xcm=0,Ycm=0,YawMilliDegrees=0,ScaleThousandths=0;
    bool Arch=false;
    bool operator==(const ReefSite&) const=default;
};

struct ReefSet
{
    std::array<ReefSite,4> Sites{};
    int Count=0;
    bool operator==(const ReefSet&) const=default;
};

struct ReefSearch
{
    static constexpr int Rays=96;
    static constexpr double Pi=3.14159265358979323846;
    std::array<Outlook,Rays*5> Candidates{};
    int Next=0;

    template<class Height>
    bool Advance(const Coast::Field& f,int version,const Height& ground,int budget)
    {
        if (version!=7 || !(f.Radius>=256. && f.Radius<=1024.) ||
            !(f.Relief>=10. && f.Relief<=150.) || budget<=0) return false;
        for (int k=0;k<budget && Next<Rays;++k,++Next)
        {
            const double angle=(Next+.36*Unit(f.Seed,Next,0,977))*2.*Pi/Rays;
            const double x=std::cos(angle),y=std::sin(angle);
            double d=.91*f.Radius;
            while (d>30. && ground(x*d,y*d)<0.) d-=6.;
            const int yaw=int(std::round((angle-Pi)*180000./Pi));
            for (int j=0;j<5;++j)
            {
                const double r=d+20.+j*7.;
                auto gate=SeaGate(f,std::round(x*r*100.)*.01,std::round(y*r*100.)*.01,yaw*Pi/180000.,ground);
                if (!(gate.Score>.22)) continue;
                gate.Score=std::round((gate.Score+Reveal(gate,ground))*1000000.);
                gate.Key=0x4c4c010700000000ull | (std::uint64_t(Next)<<8) | std::uint64_t(j);
                Candidates[Next*5+j]=gate;
            }
        }
        return Next==Rays;
    }

    ReefSet Finish() const
    {
        ReefSet result;
        if (Next!=Rays) return result;
        while (result.Count<4)
        {
            const Outlook* best=nullptr;
            for (const auto& g:Candidates)
            {
                if (!g.Key || (best && best->Score>=g.Score)) continue;
                bool clear=true;
                for (int i=0;i<result.Count;++i)
                {
                    const double dx=std::round(g.X*100.)-result.Sites[i].Xcm;
                    const double dy=std::round(g.Y*100.)-result.Sites[i].Ycm;
                    if (dx*dx+dy*dy<12800.*12800.) clear=false;
                }
                if (clear) best=&g;
            }
            if (!best) break;
            result.Sites[result.Count]={best->Key,int(std::round(best->X*100.)),int(std::round(best->Y*100.)),
                int(std::round(best->Heading*180000./Pi)),int(std::round(best->Scale*1000.)),result.Count==0};
            ++result.Count;
        }
        return result;
    }
};
}
