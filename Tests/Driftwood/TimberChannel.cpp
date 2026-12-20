// Standalone C++20. Two unoccupied crossing proposals. No game registration,
// approved tree, passage, discharge or level change is produced by this test.
#include "Hydrology/TimberSection.h"
#include "Verdant/Terra/ProvinceTransfer.h"
#include "Driftwood/Hydrostatics.h"
#include "../Verdant/Terra/Tributary.h"
#include <cassert>
#include <cstdio>
#ifdef NDEBUG
#error Assertions required
#endif
namespace P=Terra::Province;
namespace W=Confluence::Timber;
namespace C=Terra::Woodland::Banks::Crossing;

// Independent midpoint integration of the actual bed and projected timber.
static void Compare(const P::Ground& g,const W::Section& cut)
{
    const auto& s=cut.Body;
    const auto& a=s.Axis;
    constexpr int count=18000;
    const double width=a.Length/count;
    double wet=0.,occupied=0.;
    for (int i=0;i<count;++i)
    {
        const double d=(i+.5)*width-.5*a.Length;
        const double x=a.X+d*a.DX,y=a.Y+d*a.DY,z=s.Bottom(d);
        const auto f=g.Face(x,y);
        assert(f);
        const double bed=f->Height(x,y);
        wet+=width*std::max(0.,cut.StageM-bed);
        occupied+=width*std::max(0.,std::min(cut.StageM,z+C::Thickness)-std::max(bed,z));
    }
    assert(std::abs(wet-cut.WetM2)<1.e-6 && std::abs(occupied-cut.OccupiedM2)<1.e-6);
}

int main()
{
    const auto chart=Verdant::Province::Make(232);
    const auto g=P::Ground::BuildSpur(232,chart,false,true);
    // Uniform artificial input over incremental contributing areas.
    const auto budget=P::Transfer::Route(g,[](int,int,std::uint32_t area){return 1.e-6*area;});
    assert(budget && budget->Terrain==g.Digest() && budget->Layout==chart.Signature());
    const P::Upper::Key key{budget->Layout,budget->Terrain,1,1};
    Driftwood::Hull hull;
    hull.count=1;
    const double draft=hull.draft();
    assert(std::abs(draft-.09505324)<1.e-7);
    for (const auto& w:P::BankProof::Tributary::Cases)
    {
        const auto axis=P::BankProof::Tributary::Axis(g,w);
        const auto index=std::size_t(w.StationIndex);
        assert(axis.Length==9. && index<budget->Line[2].size());
        const W::Span span{key,index,1,axis,w.Z,w.Pitch};
        const double q=budget->Line[2][index].OutM3s;
        const auto current=[&](const W::Span& other){return other==span;};
        const auto dry=W::Measure(g,span,w.StageM,q,current);
        assert(dry && dry->MeanMps() && dry->OccupiedM2==0. && q>0.);
        Compare(g,*dry);
        const auto air=span.Bottom(0.)-w.StageM;
        // A centre-line hit is sufficient to veto a level, square-on
        // passage. A miss could never authorize it or clear the rider.
        const Driftwood::Section bow(Driftwood::HalfLength);
        const double gap=air+draft-bow.rim;
        const bool hit=gap<=0. && air+C::Thickness+draft>=bow.rocker;
        assert(hit && std::abs(gap-(w.StationIndex==195 ? -.0671446 : -.0422722))<1.e-6);
        auto old=span;
        ++old.Revision;
        assert(!W::Measure(g,old,w.StageM,q,current));
        old=span;
        ++old.Source.Terrain;
        assert(!W::Measure(g,old,w.StageM,q,[](auto){return true;}));
        int reads=0;
        assert(!W::Measure(g,span,w.StageM,q,[&](auto){return ++reads==1;}));
        assert(reads==2 && !W::Measure(g,span,w.StageM+2.,q,current));
        // Separate unseated negative for placement. Force the same section
        // through the water to exercise partial immersion at known depth.
        auto low=span;
        ++low.Revision;
        low.Z=w.StageM-.12;
        const auto moved=[&](const W::Span& other){return other==low;};
        assert(!W::Measure(g,span,w.StageM,q,moved));
        const auto wet=W::Measure(g,low,w.StageM,q,moved);
        assert(wet && wet->OccupiedM2>0. && wet->WetM2==dry->WetM2 && wet->MeanMps());
        Compare(g,*wet);
        assert(*wet->MeanMps()>*dry->MeanMps() && std::abs(*wet->MeanMps()*wet->Opening()-q)<1.e-10);
        const auto reverse=W::Measure(g,low,w.StageM,-q,moved);
        assert(reverse && reverse->MeanMps() && *reverse->MeanMps()==-*wet->MeanMps());
        std::printf("TIMBER_SECTION station=%d air=%.6f bow_gap=%.6f area=%.6f occupied=%.6f "
                    "unseated_m2=%.6f imposed_Q=%.6f speed=%.6f unseated_speed=%.6f\n",
                    w.StationIndex,air,gap,dry->WetM2,dry->OccupiedM2,wet->OccupiedM2,q,
                    *dry->MeanMps(),*wet->MeanMps());
    }
}
