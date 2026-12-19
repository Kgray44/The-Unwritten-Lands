#pragma once
#include "WoodlandFixture.h"
#include "Verdant/Terra/Spurs.h"
#include "Verdant/Biosphere/DryContact.h"
#include "RootedPatch.h"

struct InitialFloor:WoodlandFixture
{
    struct WorldRef
    {
        const W::World* Source;
        const W::World* ReadyValley() const {return Source;}
        double GrassCover=2.35f;
    } Land;
    const WorldRef* Owner=&Land;
    int Flowers=0,Beyond=0,Spikes=0;
    struct FMath { static int FloorToInt(double v){return int(std::floor(v));} };
    using FIntPoint=std::pair<int,int>;
    struct Petals
    {
        List<PoseSample> Stems;
        Petals& FindOrAdd(FIntPoint){return *this;}
        void Grow(unsigned,int,int,FVector p,double size){Stems.push_back({p,FVector(size,size,size)});}
    } Blooms;
    std::map<FIntPoint,std::vector<FVector>> Bodies;
    std::vector<Rock> Prior;
    bool OnStone(double x,double y,double r) const {return !Clear(x,y,r,false);}
    double Cover(double x,double y,double& nearRoot) const
    {
        double shade=0.;
        nearRoot=1000.;
        const int i=int(std::floor(x/3.65)),j=int(std::floor(y/3.65));
        for (int v=j-2;v<=j+2;++v)
        for (int u=i-2;u<=i+2;++u)
        {
            const auto group=Bodies.find({u,v});
            if (group==Bodies.end()) continue;
            for (const auto& p:group->second)
            {
                const double d=std::hypot(p.X-x,p.Y-y);
                nearRoot=std::min(nearRoot,d);
                shade+=.68*(1.-Coast::Ramp(.9,5.9,d));
            }
        }
        return std::min(1.,shade);
    }

#include "WoodlandFloor.inl"

    explicit InitialFloor(const W::World& w):WoodlandFixture(w),Land{&w}
    {
        for (const auto& p:Parents)
            if (Art::Find(p.Form)->Intent==Art::Collision::ExistingProxy)
                Bodies[{int(std::floor(p.X/3.65)),int(std::floor(p.Y/3.65))}].emplace_back(
                    p.X*100.*.01,p.Y*100.*.01,p.Z);
        const Mosaic::ArrivalGrid grid{72};
        for (int k=0;k<grid.Nearby();++k)
        {
            const auto p=grid.Early(k);
            WoodlandFloor(p.X,p.Y,512./72.);
        }
        for (int k=0;k<grid.All();++k)
        {
            const auto p=grid.Island(k);
            if (!grid.IsEarly(p)) WoodlandFloor(p.X,p.Y,512./72.);
        }
        // Conservative screening discs for every replayed 117 grant,
        // including the separate procedural lupine buffer. Live integration
        // requires the owner's actual envelopes after substitutions.
        const auto hold=[&](const PoseSample& p){
            Prior.push_back({p.Location.X*.01,p.Location.Y*.01,.62*std::max(p.Scale.X,p.Scale.Z)});
        };
        for (const auto& group:Plants) for (const auto& p:group) hold(p);
        for (const auto& p:Blooms.Stems) hold(p);
        std::printf("world=%08x trees=%zu id=%016llx rocks=%d shingle=%d prior=%zu outside=%d spikes=%d\n",
            w.Digest,Parents.size(),Identity,Boulders,int(Stones.size())-Boulders,Prior.size(),Beyond,Spikes);
        assert(int(Prior.size())==Flowers && Spikes==Blooms.Stems.Num());
        if (w.Producer==V::Drumlins::Producer)
            assert(Flowers==17122 && Beyond==16339 && Spikes==665 && Identity==0x6911f098e9386a2bull);
    }
};
