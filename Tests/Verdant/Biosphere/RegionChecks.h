#pragma once
#include "PassageAudit.h"
#include "Verdant/Biosphere/ConnectedPlan.h"

// Independent of RootIndex, spatial hash and stock query cutoffs. Read
// every retained position, including points outside the proposed patch.
// Skip pairs only when their gap cannot reduce the minimum, capped at 5 m.
struct Screens
{
    double Floor=5.,Rock=5.,Shingle=5.,Fir=5.,Bank=5.;
    void Inspect(const PassageStand& s,const R::RegionalBatch& batch)
    {
        const double west=batch.Patch.X*48.,south=batch.Patch.Y*48.;
        const auto test=[&](double x,double y,double radius,double& gap){
            const double reach=radius+1.25+gap;
            if (x<west-reach || x>west+48.+reach || y<south-reach || y>south+48.+reach) return;
            for (const auto& p:batch.Trees()) gap=std::min(gap,std::hypot(x-p.X,y-p.Y)-radius-p.Root);
            for (const auto& h:batch.Plants()) gap=std::min(gap,std::hypot(x-h.X,y-h.Y)-radius-h.Space);
        };
        for (const auto& p:batch.Trees())
        {
            assert(p.Root>0. && p.Root<=1.25);
            Bank=std::min(Bank,s.BankDistance(p.X,p.Y)-4.35-p.Root);
        }
        for (const auto& h:batch.Plants())
        {
            assert(h.Space>0. && h.Space<=1.25);
            Bank=std::min(Bank,s.BankDistance(h.X,h.Y)-4.35-h.Space);
        }
        for (int k=5;k<31;++k)
        {
            if (k==21 || k==22) continue;
            for (const auto& t:s.Plants[k])
            {
                const auto p=t.GetLocation()*.01;
                test(p.X,p.Y,RetainedRadius(k,t.GetScale3D().GetAbs()),Floor);
            }
        }
        for (int i=0;i<int(s.Stones.size());++i)
        {
            const auto& p=s.Stones[i];
            test(p.X,p.Y,p.R,i<s.Boulders ? Rock : Shingle);
        }
        for (const auto& p:s.Trees) test(p.X,p.Y,.5,Fir);
        assert(Floor>=0. && Rock>=0. && Shingle>=0. && Fir>=0. && Bank>0.);
    }
};
struct Stored
{
    std::map<Key,R::Tree> Trees;
    std::map<Key,Plant> Herbs;
    std::array<HerbMix,16> Mix;
    std::array<R::Habitat,16> Sites;
    void Take(const R::RegionalBatch& batch)
    {
        int first=0,count=0;
        for (const auto& group:batch.Groups())
        {
            assert(group.First==first && group.Count>0);
            Key previous=0;
            for (const auto& p:batch.Trees().subspan(first,group.Count))
            {
                assert(p.Form==group.Form && previous<p.Id && Trees.emplace(p.Id,p).second);
                assert(R::Approach(p) && p.Id==R::TrunkId(p.I,p.J));
                assert(V::Owner(p.X)==batch.Patch.X && V::Owner(p.Y)==batch.Patch.Y);
                count+=int(p.Intent==R::Collision::ExistingProxy);
                previous=p.Id;
            }
            first+=group.Count;
        }
        assert(first==int(batch.Trees().size()) && count==batch.Physical);
        Mix=batch.HabitatMix;
        Sites=batch.Centers;
        std::array<std::array<int,SpeciesCount>,16> counts{};
        for (const auto& h:batch.Plants())
        {
            assert(Herbs.emplace(h.Id,h).second && Access(h.X,h.Y,h.Pad));
            assert(V::Owner(h.X)==batch.Patch.X && V::Owner(h.Y)==batch.Patch.Y);
            const int i=int(std::floor(h.X/12.))-4*batch.Patch.X,j=int(std::floor(h.Y/12.))-4*batch.Patch.Y;
            ++counts.at(4*j+i).at(int(h.Kind));
        }
        for (int n=0;n<16;++n)
        {
            assert(Mix[n].Revision==1 && Sites[n].Ground.Valid());
            for (int k=0;k<SpeciesCount;++k) assert(Mix[n].Counts[k]==counts[n][k]);
        }
    }
    void Check(const Stored& a) const
    {
        assert(Trees==a.Trees && Herbs==a.Herbs);
        for (int i=0;i<16;++i)
        {
            assert(Mix[i].Counts==a.Mix[i].Counts && Sites[i].Grove==a.Sites[i].Grove);
            assert(Sites[i].Ground.Patch.Canopy==a.Sites[i].Ground.Patch.Canopy);
        }
    }
    void Seam(const Stored& a) const
    {
        for (const auto& [id,p]:Trees)
        {
            for (const auto& [key,q]:a.Trees) if (&a!=this || id!=key)
                assert(id!=key && !R::Compete(p,q));
            for (const auto& [key,h]:a.Herbs) assert(std::hypot(p.X-h.X,p.Y-h.Y)>=p.Root+h.Space);
        }
        for (const auto& [id,h]:Herbs)
            for (const auto& [key,q]:a.Herbs) if (&a!=this || id!=key)
                assert(id!=key && !Overlap(h,q));
    }
};
