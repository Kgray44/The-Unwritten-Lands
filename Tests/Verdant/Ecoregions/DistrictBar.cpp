// One fresh BAR2 trial per argument. With no arguments run only the
// hand, topology and map-resolution fixtures. Existing controls untouched.
#include "Verdant/Ecoregions/DistrictBar.h"
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace B=Verdant::Ecoregions::District::Bar;
namespace D=Verdant::Ecoregions::District;
namespace V=D::Preview;
namespace P=Verdant::Province;
using Zone=B::Zone;
#define VERIFY_BAR(x) do { if (!(x)) {std::printf("BAR_FAIL line=%d\n",__LINE__);std::exit(1);} } while(false)

static void Fixtures()
{
    B::Cut C;
    C.Add(0,2,-1,1); C.Add(2,4,1,-1);
    C.Add(4,6,-1,1); C.Add(6,8,1,-1);
    VERIFY_BAR(C.Runs.size()==2 && C.ExposedM==4. && C.Runs.front().EndM==3. &&
        C.Runs.back().StartM==5.);
    B::Cut Touch;
    Touch.Add(0,1,1,0); Touch.Add(1,2,0,1);
    VERIFY_BAR(Touch.Runs.size()==2 && Touch.ExposedM==2.);
    for (int Hand:{-1,1})
    {
        std::array<Terra::Province::Station,4> Main{},Arm{};
        for (int I=0;I<4;++I)
        {
            Main[I].X=Arm[I].X=8.*I;
            if (I==1 || I==2) Arm[I].Y=Hand*8.;
        }
        const B::Frame F{{0.,0.},{1.,0.},{0.,double(Hand)},24.,1,Hand,Main,Arm};
        VERIFY_BAR(F.Locate(12.,-Hand)==Zone::MainOuter);
        VERIFY_BAR(F.Locate(12.,4.*Hand)==Zone::Between);
        VERIFY_BAR(F.Locate(4.,5.*Hand)==Zone::SideOuter);
        VERIFY_BAR(F.Locate(24.,0.)==Zone::Outside);
    }
    unsigned Hidden=0,Lost=0,Replaced=0;
    // Slide a one-metre dry bar across a thumbnail pixel, in quarters
    // of a metre. Its two 1 m wet edges separate identical bank labels.
    for (int K=0;K<60;++K)
    {
        const double Centre=.625+.25*K;
        B::Observation Q{};
        Q.X=6.; Q.Y=Centre; Q.Where=Zone::Between;
        Q.Habitat.emplace();
        Q.Habitat->Weights[7]=1.f;
        const auto Read=[&](int X,int Y)->std::optional<B::Observation>{
            auto S=Q;
            S.X=X; S.Y=Y;
            if (std::abs(Y-Centre)>.5)
            {
                S.Where=Y<Centre ? Zone::MainOuter : Zone::SideOuter;
                if (std::abs(Y-Centre)<1.5) S.Habitat.reset();
            }
            return S;
        };
        const auto R=B::Reduce(Q,Read);
        VERIFY_BAR(R && R->Map==7);
        Hidden+=!R->SameZone;
        Lost+=!R->FineZone;
        Replaced+=R->Map==7 && !R->SameZoneFamily;
        VERIFY_BAR(!B::Reduce(Q,[&](int X,int Y){return X==2 && Y==2 ?
            std::optional<B::Observation>{} : Read(X,Y);}));
    }
    std::printf("BAR_FIXTURE shifts=60 hidden=%u fine_loss=%u false_match=%u\n",Hidden,Lost,Replaced);
    VERIFY_BAR(Hidden==44 && Lost==44 && Replaced==44);
}

static bool Read(unsigned Seed)
{
    const auto Chart=P::Make(Seed);
    const auto Ground=Terra::Province::Ground::BuildBar(Seed,Chart);
    std::printf("BAR_BEGIN seed=%u district=%u layout=%016llx terrain=%016llx valid=%d\n",
        Seed,D::Revision,Chart.Signature(),Ground.Digest(),int(Ground.Valid()));
    const auto R=B::Inspect(Chart,Ground,[](const B::WitnessPoint& W){
        const auto& G=W.Ground;
        std::printf("BAR_SITE main=%d side=%d downstream=%.5f zone=%u part=%u/%u dry_m=%.5f "
            "xy=%.5f,%.5f paired_gap=%.5f local_gap=%.5f margin=%.5f nearest=%d grade=%.4f "
            "soil=%.4f damp=%.4f talus=%.4f",W.MainIndex,W.SideIndex,W.Downstream,unsigned(W.Where),
            W.Part,W.Parts,W.WidthM,G.X,G.Y,G.GapM,G.LocalGapM,G.MarginM,G.Nearest,G.Grade,
            G.Soil,G.Moisture,G.TalusM);
        if (W.Display)
        {
            const auto& M=*W.Display;
            const auto& C=*G.Habitat;
            const auto Lead=D::Leading(C);
            std::printf(" lead=%u weight=%.4f fine=%u same_zone=%d thumbnail=%u contributors=%u matching=%u\n",
                unsigned(Lead),C.Weight(Lead),M.Fine,int(M.FineZone),M.Map,M.SameZone,M.SameZoneFamily);
        }
        else std::puts(G.Habitat ? " veto=local" : " veto=margin");
        return true;
    });
    if (!R) {std::puts("BAR_END invalid");return false;}
    unsigned Observed=0;
    for (unsigned I=0;I<3;++I)
    for (unsigned J=0;J<3;++J)
    {
        const auto& H=R->ByThird[I][J];
        std::printf("BAR_BAND third=%u zone=%u sections=%u empty=%u fragmented=%u dry_m=%.3f/%.3f "
            "intervals=%u veto=%u/%u accepted=%u fine_loss=%u zone_loss=%u map_loss=%u "
            "hidden=%u false_match=%u",I,J,H.Sections,H.Empty,H.Fragmented,H.ExposedM,H.LengthM,
            H.Intervals,H.MarginVeto,H.LocalVeto,H.Accepted,H.FineLoss,H.ZoneLoss,H.MapLoss,H.Hidden,H.FalseMatch);
        if (H.Accepted)
        {
            Observed|=1u<<J;
            const double N=H.Accepted;
            std::printf(" riparian=%.4f marsh=%.4f pioneer=%.4f density=%.4f moisture=%.4f talus_m=%.4f",
                H.Riparian/N,H.Marsh/N,H.Pioneer/N,H.Density/N,H.Moisture/N,H.Talus/N);
        }
        std::puts("");
    }
    std::printf("BAR_END split=%d rejoin=%d hand=%d observed=%u\n",R->Split,R->Rejoin,R->Hand,Observed);
    return Observed==7;
}

int main(int argc,char** argv)
{
    Fixtures();
    bool Complete=true;
    for (int I=1;I<argc;++I)
    {
        const std::string_view A(argv[I]);
        unsigned Seed=0;
        const auto Parse=std::from_chars(A.data(),A.data()+A.size(),Seed);
        if (Parse.ec!=std::errc{} || Parse.ptr!=A.data()+A.size()) return 2;
        Complete&=Read(Seed);
    }
    return Complete ? 0 : 1;
}
