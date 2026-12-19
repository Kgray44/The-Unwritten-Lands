#pragma once
#include "InitialFloor.h"

// Mesh output before Geometry Script, converted to float32. No engine
// objects or generated anchors. See ValeTips.py for signed recipe checks.
namespace Roots
{
struct Tip {int Form,Tier;double X,Y,Z;};
template<class Table,class Forms>
inline void CheckRoots(const InitialFloor& stand,const Table& tips,const Forms& grants,
                       int count,const auto& info,bool tread=false)
{
    std::array<std::vector<Tip>,18> forms;
    for (const auto& p:tips) forms.at(p.Form).push_back(p);
    std::uint64_t samples=0,clipped=0;
    unsigned worstForm=0,level=0;
    double clearance=1.e5,px=0.,py=0.;
    std::set<unsigned> seen;
    std::array<double,4> depths{100.,100.,100.,100.};
    assert(!grants.empty());
    for (const auto& grant:grants)
    {
        const auto [slot,type]=info(grant.Code);
        assert(!forms.at(slot).empty());
        seen.insert(grant.Code);
        const auto up=grant.Up;
        const auto across=(up^grant.Bearing).GetSafeNormal();
        const auto heading=across^up;
        const double ratio=grant.Tall/grant.Size;
        assert(!tread || type==0);
        const double cap=(type==0 ? 0. : type==1 ? .15 : type==2 ? .17 : .14)*std::min(1.,ratio);
        const FVector origin(grant.X,grant.Y,grant.Z);
        const auto pivot=origin-up*(.08*grant.Tall);
        const auto site=stand.Land.Source->At(grant.X,grant.Y);
        assert(site && ratio>=(tread ? .28*.84 : .84) && ratio<=1.19 && grant.Size>=.54 && grant.Size<=1.4384);
        // Check carved faces and any modified 1 m or 2 m dry ground.
        // Only unchanged faces can use the original 4 m interpolation.
        const int i=int(std::floor(grant.X/4.)),j=int(std::floor(grant.Y/4.));
        bool carved=false;
#if WITH_EDITOR && UE_BUILD_DEVELOPMENT
        const auto& trial=stand.Land.Source->TrialFloor;
        if (trial) carved=!trial->Preserved(grant.X,grant.Y,1.);
#endif
        for (int u=i-1;u<=i+1;++u) for (int v=j-1;v<=j+1;++v) carved|=stand.Patches.contains({u,v});
        for (int k=0;k<=(type ? 8 : 0);++k)
        {
            const double angle=k*std::numbers::pi*.25;
            const auto lean=heading*std::cos(angle)+across*std::sin(angle);
            const auto tilted=(up+lean*(k ? cap : 0.)).GetSafeNormal();
            const auto axis=up^tilted;
            const double cosine=up.X*tilted.X+up.Y*tilted.Y+up.Z*tilted.Z;
            for (const auto& tip:forms.at(slot))
            {
                const auto arm=heading*(.01*grant.Size*tip.X)+across*(.01*grant.Size*tip.Y)+
                    up*(.01*grant.Tall*(tip.Z+8.));
                const auto first=axis^arm;
                const auto p=pivot+arm+first+(axis^first)*(1./(1.+cosine));
                const double ground=carved ? stand.Ground(p.X,p.Y) : stand.Base(p.X,p.Y);
                const double margin=ground-p.Z;
                ++samples;
                clipped+=margin<=0.;
                depths[tip.Tier]=std::min(depths[tip.Tier],margin);
                if (margin<clearance)
                {
                    clearance=margin;
                    worstForm=grant.Code;
                    level=unsigned(tip.Tier);
                    px=p.X;
                    py=p.Y;
                }
            }
        }
    }
    std::printf("%08x seats=%zu samples=%llu exposed=%llu minimum_cm=%.5f code=%u lod=%u "
                "at=(%.4f,%.4f) lod_cm=%.4f/%.4f/%.4f/%.4f\n",stand.Land.Source->Producer,
        grants.size(),samples,clipped,clearance*100.,worstForm,level,px,py,
        100.*depths[0],100.*depths[1],100.*depths[2],100.*depths[3]);
    assert(int(seen.size())==count && !clipped && clearance>0.);
}

#if __has_include("ValeTips.inl")
inline constexpr Tip Tips[]={
#include "ValeTips.inl"
};
inline void Check(const InitialFloor& stand)
{
    CheckRoots(stand,Tips,stand.Captured,18,[](unsigned code){
        return std::pair{code-501,Living::Vale::Find(code)->StemClass};
    });
}
#endif
}
