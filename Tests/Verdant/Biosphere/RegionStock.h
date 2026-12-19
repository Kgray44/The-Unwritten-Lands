#pragma once
#include "UplandFixture.h"
#include "Verdant/Arbor/DisplayInputs.h"
#include "OpeningPermit.h"
#include <chrono>
#include <numeric>

namespace Review=R::OpeningReview;
using Clock=std::chrono::steady_clock;
inline double ElapsedMs(Clock::time_point from)
{
    return std::chrono::duration<double,std::milli>(Clock::now()-from).count();
}

// 114-Uplands{205,207,222}A LANDSCAPE early. Index by stock slot,
// never nearest neighbour. Coincident roots may genuinely be distinct.
inline bool PrefixMatches(const PassageStand& s,const PassageStand::EarlyRows& early)
{
    constexpr int slots[]={16,6,13,14,15,5,9,11};
    constexpr int counts[][8]={{385,377,94,30,89,25,67,5},
                               {291,206,47,33,109,59,84,4},
                               {550,405,154,42,136,49,60,0}};
    const unsigned seed=s.Field.Seed;
    const int row=seed==205 ? 0 : seed==207 ? 1 : seed==222 ? 2 : -1;
    if (row<0) return false;
    std::array<int,31> expected{};
    for (int i=0;i<8;++i) expected[slots[i]]=counts[row][i];
    const auto same=[](FVector a,FVector b){return a.X==b.X && a.Y==b.Y && a.Z==b.Z;};
    for (int k=0;k<31;++k)
    {
        if (early[k].Num()!=expected[k] || expected[k]>s.Plants[k].Num()) return false;
        for (int n=0;n<expected[k];++n)
        {
            const auto& uploaded=early[k][n];
            const auto& retained=s.Plants[k][n];
            if (uploaded.ContainsNaN() || !same(uploaded.Location,retained.Location) ||
                !same(uploaded.Scale,retained.Scale)) return false;
        }
    }
    return true;
}

// One immutable pre-append inventory. ConnectedPlan builds its plant
// RootIndex from Plants only, including each already-submitted root once.
// Reconstruct the two other native lookups here for the offline replay.
class RegionStock final:public PassageStand
{
    static constexpr int Side=132;
    std::vector<int> Firs,Heads,Next;
    static int Bucket(int i,int j)
    {
        assert(i>=-Side/2 && i<Side/2 && j>=-Side/2 && j<Side/2);
        return (j+Side/2)*Side+i+Side/2;
    }
    static int Cell(double x){return int(std::floor(x/8.));}
public:
    double BuildMs{};
    std::size_t ExtraBytes() const {return sizeof(int)*(Firs.capacity()+Heads.capacity()+Next.capacity());}
    RegionStock(const V::World& w,EarlyRows& early):PassageStand(w,
        [](const auto& terrain,const auto& river,const auto& q){
            return V::Uplands::Inspect(terrain.Field,8,terrain,river,q).has_value();
        },&early)
    {
        const auto start=Clock::now();
        assert(PrefixMatches(*this,early));
        Firs.assign(280*280,-1);
        for (int k=0;k<int(Trees.size());++k)
        {
            const auto& t=Trees[k];
            int& slot=Firs.at((t.J+140)*280+t.I+140);
            assert(slot==-1);
            slot=k;
        }
        Heads.assign(Side*Side,-1);
        Next.reserve(Stones.size());
        for (int k=0;k<int(Stones.size());++k)
        {
            const auto& p=Stones[k];
            assert(p.R>0. && p.R<=12.);
            int& head=Heads.at(Bucket(Cell(p.X),Cell(p.Y)));
            Next.push_back(head);
            head=k;
        }
        BuildMs=ElapsedMs(start);
    }
    bool OnStone(double x,double y,double pad) const
    {
        assert(pad>0. && pad<=1.25);
        const int i=Cell(x),j=Cell(y);
        for (int u=i-2;u<=i+2;++u)
        for (int v=j-2;v<=j+2;++v)
        for (int n=Heads[Bucket(u,v)];n>=0;n=Next[n])
        {
            const auto& p=Stones[n];
            if ((p.X-x)*(p.X-x)+(p.Y-y)*(p.Y-y)<(p.R+pad)*(p.R+pad)) return true;
        }
        return false;
    }
    double Cover(double x,double y,double& gap) const
    {
        const int i=int(std::floor(x/3.65)),j=int(std::floor(y/3.65));
        double shade=0.;
        gap=1000.;
        for (int b=j-2;b<=j+2;++b)
        for (int a=i-2;a<=i+2;++a)
        {
            const int k=Firs.at((b+140)*280+a+140);
            if (k<0) continue;
            const auto& p=Trees[k];
            const double dx=p.X*100.*.01-x,dy=p.Y*100.*.01-y;
            const double d=std::sqrt(dx*dx+dy*dy);
            shade+=.56*(1.-Coast::Ramp(1.,6.6,d));
            gap=std::min(gap,d);
        }
        return Mosaic::Sat(shade);
    }
};
