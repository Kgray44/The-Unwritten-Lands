#pragma once
#include "PassageStand.h"
#include "Verdant/Biosphere/Arrival.h"
#include <cstdio>

// Offline comparisons. Check the same stock limits as the live job,
// including the two independent rock groups. Counts are from the
// corresponding 112-Passage31A and 112-Passage109A native controls.
struct PassageReference
{
    unsigned Seed,Terrain;
    int Fir,Boulder,Shingle,Course,Tidal,Retained;
    std::array<int,26> Stock;
    int Trees,Physical,Herbs;
    Key Ids,Trunks,Full;
};
constexpr PassageReference References[]={
    {31,0xd18624af,5186,1329,1405,129,145,1296,
     {914,844,124,887,888,12,89,60,717,518,1075,3313,180,118,609,462,0,0,12,1200,14,10,8,83,82,87},
     48,41,761,0x73aab1c448ce0a5dull,0xdbcfbb8c1e1edb5eull,0x34d16217f1c865fcull},
    {109,0x0aeba0a3,5117,1339,1246,137,152,1417,
     {1015,845,196,832,1058,13,195,55,629,373,743,3097,153,125,485,445,0,0,12,1200,9,9,6,69,65,70},
     26,24,776,0x75e8bfa4b82b13aaull,0xfd56f9286e843ce5ull,0xcdc549b1e6e04569ull}
};

namespace R=Verdant::Biosphere::Regional;

struct RouteGaps
{
    // Minimum projected distance after subtracting both radii. A
    // positive value separates all heights along the entire segment.
    double Origin=1e6,Starts=1e6,Road=1e6,Turn=1e6,Lateral=1e6,Strip=1e6;
    static constexpr double Way=47.718,End=Way+8.84,North=3.463;
    void Add(double x,double y,double r)
    {
        const auto gap=[&](double a,double b){return std::hypot(x-a,y-b)-(.44+r);};
        Origin=std::min(Origin,gap(0.,0.));
        for (int i=0;i<8;++i) Starts=std::min(Starts,gap(-2.5*(i/3),2.5*((i+1)%3-1)));
        const double u=std::clamp(x,0.,End);
        Road=std::min(Road,gap(u,0.));
        Turn=std::min(Turn,gap(Way,std::clamp(y,0.,North)));
        Lateral=std::min(Lateral,gap(std::clamp(x,Way,End),North));
        Strip=std::min(Strip,gap(u,std::clamp(y,0.,3.5)));
    }
    void Print(const char* label) const
    {
        std::fprintf(stderr,"%s origin=%.6f starts=%.6f centre=%.6f turn=%.6f lateral=%.6f strip=%.6f\n",
            label,Origin,Starts,Road,Turn,Lateral,Strip);
    }
};

// Independent brute-force replay of the disk masks. Also check outside
// the clipped index, so a missing neighbour at the edge cannot escape.
inline void AuditMasks(const PassageStand& s,const R::PilotBatch& b,int indexed)
{
    double floor=1e6,rock=1e6,shingle=1e6,trunk=1e6,bank=1e6;
    int inBounds=0,scarps=0;
    const auto check=[&](double x,double y,double radius,double& gap){
        for (const auto& p:b.Trees()) gap=std::min(gap,std::hypot(p.X-x,p.Y-y)-p.Root-radius);
        for (const auto& h:b.Plants()) gap=std::min(gap,std::hypot(h.X-x,h.Y-y)-h.Space-radius);
    };
    for (int k=5;k<31;++k)
    {
        if (k==21 || k==22) continue;
        for (const auto& t:s.Plants[k])
        {
            const auto v=t.GetLocation()*.01;
            const double r=RetainedRadius(k,t.GetScale3D().GetAbs());
            if (v.X>=-24. && v.X<168. && v.Y>=-72. && v.Y<72.)
            {
                ++inBounds;
                scarps+=int(k==24);
            }
            check(v.X,v.Y,r,floor);
        }
    }
    for (int i=0;i<int(s.Stones.size());++i)
    {
        const auto& p=s.Stones[i];
        check(p.X,p.Y,p.R,i<s.Boulders ? rock : shingle);
    }
    for (const auto& t:s.Trees) check(t.X,t.Y,.5,trunk);
    // All pilots must clear the original course. IndexBed and shingle
    // additionally use the tidal tail. This screens the longer line too.
    for (const auto& p:b.Trees()) bank=std::min(bank,s.BankDistance(p.X,p.Y)-p.Root-4.35);
    for (const auto& h:b.Plants()) bank=std::min(bank,s.BankDistance(h.X,h.Y)-h.Space-4.35);
    std::fprintf(stderr,"held=%d scarps=%d gaps floor=%.8f rock=%.8f shingle=%.8f stock=%.8f bank=%.8f\n",
        inBounds,scarps,floor,rock,shingle,trunk,bank);
    assert(inBounds==indexed && floor>=0. && rock>=0. && shingle>=0. && trunk>=0. && bank>0.);
}

inline void AuditPassage(const PassageStand& s,const R::PilotBatch& b,const PassageReference& ref,int indexed)
{
    assert(b.Input.Tile.Field.Seed==ref.Seed && b.Input.Terrain==ref.Terrain);
    assert(int(s.Trees.size())==ref.Fir && s.Boulders==ref.Boulder &&
        int(s.Stones.size())==ref.Boulder+ref.Shingle);
    assert(s.Course.Num()==ref.Course && s.River.Count==ref.Tidal && indexed==ref.Retained);
    for (int i=5;i<31;++i) assert(s.Plants[i].Num()==ref.Stock[i-5]);
    assert(int(b.Trees().size())==ref.Trees && b.Physical==ref.Physical && int(b.Plants().size())==ref.Herbs);
    assert(b.TileCount()==96 && b.Groups().size()==5 && !b.IsExtension());
    const R::PilotProof proof(b);
    assert(proof.Ids==ref.Ids && proof.Trunks==ref.Trunks && proof.Full==ref.Full);

    AuditMasks(s,b,indexed);
    RouteGaps pilot,fir,rocks;
    // For retained nonuniform rolled fir use an enclosing disk around
    // the whole tilted stock capsule, not an upright replacement.
    for (const auto& t:s.Trees)
    {
        const double tilt=std::abs(std::sin(t.Roll*std::numbers::pi/180.));
        fir.Add(t.X,t.Y,std::hypot(.04*t.SX,.02*t.SY)+4.165*t.SZ*tilt+.16*std::max({t.SX,t.SY,t.SZ}));
    }
    for (int i=0;i<s.Boulders;++i)
    {
        const auto& p=s.Stones[i];
        rocks.Add(p.X,p.Y,p.R);
        RouteGaps single;
        single.Add(p.X,p.Y,p.R);
        if (single.Strip<=0.) std::fprintf(stderr,"wide boulder x=%.6f y=%.6f r=%.6f strip=%.6f\n",p.X,p.Y,p.R,single.Strip);
    }

    std::set<Key> ids;
    double origin=1e6,path=1e6,herbOrigin=1e6,herbPath=1e6;
    double bodies=1e6,rootHerb=1e6,spacing=1e6;
    int physical=0,starts=0;
    for (const auto& p:b.Trees())
    {
        assert(ids.insert(p.Id).second && R::Approach(p));
        const double r=p.Clearance<2.2 ? std::max(p.Crown,p.Root) : p.Root;
        origin=std::min(origin,std::hypot(p.X,p.Y)-r);
        path=std::min(path,std::abs(p.Y)-r);
        for (const auto& q:b.Trees()) if (q.Id!=p.Id) assert(!R::Compete(p,q));
        for (const auto& h:b.Plants())
            rootHerb=std::min(rootHerb,std::hypot(h.X-p.X,h.Y-p.Y)-h.Space-p.Root);
        if (p.Intent!=R::Collision::ExistingProxy) continue;
        ++physical;
        const auto c=R::ArrivalDetail::Body(p);
        assert(R::ArrivalDetail::Valid(c));
        pilot.Add(c.X,c.Y,c.Radius);
        for (int i=0;i<8;++i)
        {
            const double x=-2.5*(i/3),y=2.5*((i+1)%3-1);
            assert(R::ArrivalDetail::Gap(c,{x,y,s.Ground(x,y)+1.12,.44,1.})>0.);
            ++starts;
        }
        for (const auto& q:b.Trees()) if (q.Id<p.Id && q.Intent==R::Collision::ExistingProxy)
            bodies=std::min(bodies,R::ArrivalDetail::Gap(c,R::ArrivalDetail::Body(q)));
    }
    for (const auto& h:b.Plants())
    {
        assert(ids.insert(h.Id).second && Access(h.X,h.Y,h.Pad));
        herbOrigin=std::min(herbOrigin,std::hypot(h.X,h.Y)-h.Pad);
        herbPath=std::min(herbPath,std::abs(h.Y)-h.Pad);
        for (const auto& q:b.Plants()) if (q.Id<h.Id)
            spacing=std::min(spacing,std::hypot(h.X-q.X,h.Y-q.Y)-h.Space-q.Space);
    }
    pilot.Print("pilot");
    fir.Print("stock_fir_bound");
    rocks.Print("boulder_bound");
    std::fprintf(stderr,"start_checks=%d body_body=%.6f tree_approach=%.6f/%.6f herb_pad=%.6f/%.6f tree_herb=%.6f herb_herb=%.6f\n",
        starts,bodies,origin,path,herbOrigin,herbPath,rootHerb,spacing);
    for (const auto& gaps:{pilot,fir,rocks})
        assert(gaps.Starts>0. && gaps.Road>0. && gaps.Turn>0. && gaps.Lateral>0.);
    assert(physical==b.Physical && starts==physical*8 && bodies>0. && pilot.Strip>0. && pilot.Starts>0.);
    assert(origin>=6. && path>=2.28 && herbOrigin>=5. && herbPath>=1.45 && rootHerb>=0. && spacing>=0.);
}
