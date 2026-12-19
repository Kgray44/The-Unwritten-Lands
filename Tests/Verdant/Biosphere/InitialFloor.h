#pragma once
#include "WoodlandFixture.h"
#include "Verdant/Terra/Spurs.h"
#include "Verdant/Biosphere/DryContact.h"
#include "RootedPatch.h"
#ifdef BIOSPHERE_CANOPY_LAYER
#include "Landscape/Scarp.h"
#include "Landscape/Strand.h"
#include "Landscape/ReefSites.h"
#endif

namespace Living {namespace Vale=Verdant::Biosphere::Vale;}
struct InitialFloor:WoodlandFixture
{
    struct WorldRef
    {
        const W::World* Source;
        const W::World* ReadyValley() const {return Source;}
        double GrassCover=2.35f;
    } Land;
    const WorldRef* Owner=&Land;
    struct Grant
    {
        unsigned Code;
        double X,Y,Z,Size,Tall;
        FVector Up,Bearing;
    };
    std::vector<Grant> Captured,Bilberry,Moss;
    struct AcceptedRoot
    {
        int I,J,K;
        double X,Y;
        Mosaic::Herb Kind;
        bool operator==(const AcceptedRoot&) const=default;
    };
    std::vector<AcceptedRoot> Roots117;
    bool ValeReady;
    std::size_t EarlyVale{},EarlyBilberry{};
    int ValeByHerb[int(Mosaic::Herb::Count)]={};
    List<PoseSample> ValePlants[18];
    int Flowers=0,Beyond=0,Spikes=0;
    struct FMath { static int FloorToInt(double v){return int(std::floor(v));} };
    using FIntPoint=std::pair<int,int>;
    struct Petals
    {
        List<PoseSample> Stems;
        Petals& FindOrAdd(FIntPoint){return *this;}
        void Grow(unsigned,int,int,FVector p,double size){Stems.push_back({p,FVector(size,size,size)});}
    } Blooms;
    // 6993e286 supplies the exact lupine reservation outside editor guards.
    struct SpikeBuffer
    {
        struct
        {
            std::vector<Rock> Disks;
            void Emplace(double x,double y,double r){Disks.push_back({x,y,r});}
        } Flowers;
    } Retained;
    SpikeBuffer* Regrowth=&Retained;
    std::map<FIntPoint,std::vector<FVector>> Bodies;
    std::vector<Rock> Prior;
#ifdef BIOSPHERE_PRIORITY
    std::vector<unsigned> SurveySlots;
#endif
#ifdef BIOSPHERE_SURVEY133
    // Keep the axes used by the older approximation only for diagnosis.
    struct SourceBox
    {
        unsigned Slot;
        FVector U,V,N,Center,Extent;
        double Wind;
    };
    std::map<std::pair<double,double>,SourceBox> SourceBoxes;
#endif
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
    double Ground(double x,double y) const
    {
        const auto& w=*Land.Source;
        if (w.TrialFloor && !w.TrialFloor->Preserved(x,y,0.))
        {
            // Water.cpp always resolves the carved face first, even on
            // the dry bank where a survey box crosses into a modified patch.
            const auto f=Coast::RillFace(x*100./(River.Pitch*100.),y*100./(River.Pitch*100.));
            const auto a=Node(f.X,f.Y),b=Node(f.X+f.Step,f.Y),c=Node(f.X,f.Y+f.Step);
            if (a && b && c) return f.At(*a,*b,*c)*.01;
            const auto hit=w.At(x,y);
            return hit ? hit->ElevationM : -100.;
        }
        return WoodlandFixture::Ground(x,y);
    }
#endif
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

#ifdef BIOSPHERE_MARGIN
    // Match the owner's pre-display disc, including an off-centre box,
    // local pitch, unequal height and class-specific motion.
    void HoldNative(Mosaic::Herb kind,double x,double y,double size,double tall,FVector up,FVector axis)
    {
        struct Bounds {FVector Low,High;bool Motion;};
        static const Bounds boxes[]={
#include "FloorBounds.inl"
        };
        assert(unsigned(kind)<std::size(boxes));
        const auto& box=boxes[unsigned(kind)];
        const auto c=(box.Low+box.High)*.5,e=(box.High-box.Low)*.5;
        const auto v=(up^axis).GetSafeNormal()*size;
        const auto u=((v^up).GetSafeNormal())*size;
        const auto n=up*tall;
        const auto offset=u*c.X+v*c.Y+n*c.Z;
        const auto ext=u.GetAbs()*e.X+v.GetAbs()*e.Y+n.GetAbs()*e.Z;
        const auto r=.01*(std::hypot(offset.X,offset.Y)+std::hypot(ext.X,ext.Y))+(box.Motion?.36:0.);
        assert(r>0. && r<=3.);
        Prior.push_back({x*100.*.01,y*100.*.01,r});
#ifdef BIOSPHERE_SURVEY133
        const auto& d=Prior.back();
        SourceBoxes[{d.X,d.Y}]={5u+unsigned(kind),u,v,n,c,e,box.Motion?.36:0.};
#endif
    }
#endif
#ifdef BIOSPHERE_CANOPY_LAYER
#include "HeldFaces.inl"
#endif
#include "WoodlandFloor.inl"

    using Bed=std::map<std::pair<int,int>,Coast::RillVertex>;
    using PrepareStand=void(*)(const W::World&,WoodlandFixture&);
    explicit InitialFloor(const W::World& w,bool vale=false,const Bed* packed=nullptr,PrepareStand prepare=nullptr):
        WoodlandFixture(w),Land{&w},ValeReady(vale)
    {
        if (prepare) prepare(w,*this);
        assert(w.Producer!=0x5453010au || packed);
        if (packed)
        {
            assert(packed->size()==61809);
            Heights.clear();
            for (const auto& [k,p]:*packed)
                Heights.emplace(k,float(100.*(p.Bed+p.Depth))-float(100.*p.Depth));
        }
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
        EarlyVale=Captured.size();
        EarlyBilberry=Bilberry.size();
        for (int k=0;k<grid.All();++k)
        {
            const auto p=grid.Island(k);
            if (!grid.IsEarly(p)) WoodlandFloor(p.X,p.Y,512./72.);
        }
        // Conservative screening discs for every replayed 117 grant,
        // including the separate procedural lupine buffer. Retained Vale rows
        // use their actual grade- and motion-inclusive swept envelopes.
#ifdef BIOSPHERE_MARGIN
        assert(ValeReady && Retained.Flowers.Disks.size()==Blooms.Stems.size());
        Prior.insert(Prior.end(),Retained.Flowers.Disks.begin(),Retained.Flowers.Disks.end());
#else
        const auto hold=[&](const PoseSample& p){
            Prior.push_back({p.Location.X*.01,p.Location.Y*.01,.62*std::max(p.Scale.X,p.Scale.Z)});
        };
        for (const auto& group:Plants) for (const auto& p:group) hold(p);
        const auto& spikes=Retained.Flowers.Disks;
        if (spikes.empty()) for (const auto& p:Blooms.Stems) hold(p);
        else
        {
            assert(spikes.size()==Blooms.Stems.size());
            Prior.insert(Prior.end(),spikes.begin(),spikes.end());
        }
#endif
        if (vale)
        {
            int count=0;
            for (int k=0;k<18;++k)
            {
                const auto& art=Living::Vale::Forms[k];
                std::printf(" %u=%d",art.Code,ValePlants[k].Num());
                for (const auto& p:ValePlants[k])
                {
                    Prior.push_back({p.Location.X*.01,p.Location.Y*.01,art.TiltedRadiusM*p.Scale.X});
                    ++count;
                }
            }
            std::printf(" replaced=%d\n",count);
            assert(count>0);
        }
        std::printf("world=%08x trees=%zu id=%016llx rocks=%d shingle=%d prior=%zu outside=%d spikes=%d\n",
            w.Digest,Parents.size(),Identity,Boulders,int(Stones.size())-Boulders,Prior.size(),Beyond,Spikes);
        assert(int(Prior.size())==Flowers && Spikes==Blooms.Stems.Num());
#ifdef BIOSPHERE_CANOPY_LAYER
        HoldSurfaces(grid);
#endif
        if (!prepare && w.Producer==V::Drumlins::Producer)
            assert(Flowers==17122 && Beyond==16339 && Spikes==665 && Identity==0x6911f098e9386a2bull);
    }
};
