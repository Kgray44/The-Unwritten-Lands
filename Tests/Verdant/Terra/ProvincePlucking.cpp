// C++20 on the combined tree with PluckCore.patch. One seed per run.
// Compare whole Grounds. Supply 45739 for the unresolved local witness.
#include "Verdant/Terra/ProvinceLanding.h"
#include <cstdio>
#include <cstdlib>

namespace P=Terra::Province;
#define REQUIRE(q) do { if (!(q)) { std::fprintf(stderr,"PLC1 line %d\n",__LINE__); return 1; } } while(false)

static double Grade(P::Triangle t){return std::hypot(t.B-t.A,t.C-t.A);}

int main(int argc,char** argv)
{
    const auto seed=argc>1?std::uint32_t(std::strtoul(argv[1],nullptr,10)):232u;
    const auto chart=Verdant::Province::Make(seed);
    std::atomic_bool cancel{true};
    P::Plucking::Ledger ledger{};
    ledger[0].CutL=1;
    REQUIRE(!P::Ground::SurveyPluck(seed,chart,cancel,ledger).Valid());
    REQUIRE(ledger==P::Plucking::Ledger{});
    cancel=false;
    std::uint64_t replay=0;
    {
        const auto old=P::Ground::SurveySpur(seed,chart,cancel);
        const auto fresh=P::Ground::SurveyPluck(seed,chart,cancel,ledger);
        REQUIRE(old.Valid() && fresh.Valid() && old.Digest()!=fresh.Digest());
        REQUIRE(old.ChartSignature()==fresh.ChartSignature() && old.Mouth()==fresh.Mouth());
        REQUIRE(old.Stats().LandM2==fresh.Stats().LandM2 && old.Stats().RiverM2==fresh.Stats().RiverM2);
        replay=fresh.Digest();
        struct Receipt {unsigned Seed; std::uint64_t Stamp; int Blocks,Cut,Kept;};
        constexpr Receipt expected[]{
            {232,0x99a651677a7bd471ull,53,33116,1253},
            {204,0x0a58ac216a7ca09full,38,21486,588},
            {17437,0x53b7023109ae0839ull,34,19699,220}
        };
        std::int64_t exportL=0,coarseL=0;
        for(int r=0;r<3;++r)
        {
            REQUIRE(old.Drop(r)==fresh.Drop(r) && old.Headwater(r)==fresh.Headwater(r));
            REQUIRE(old.Junction(r)==fresh.Junction(r));
            const auto a=old.Course(r),b=fresh.Course(r);
            REQUIRE(a.size()==b.size());
            for(size_t i=0;i<a.size();++i)
            {
                const auto& x=a[i];const auto& y=b[i];
                REQUIRE(x.X==y.X && x.Y==y.Y && x.AlongM==y.AlongM && x.AreaM2==y.AreaM2 &&
                        x.DepthM==y.DepthM && x.StageM==y.StageM && x.HalfWidthM==y.HalfWidthM &&
                        x.LeftM==y.LeftM && x.RightM==y.RightM);
                REQUIRE(old.Face(x.X,x.Y)==fresh.Face(x.X,x.Y));
            }
            for(int hand:{1,-1})
            {
                const auto prior=P::Landing::Inspect(old,chart,r,hand,1.61);
                if(!prior) continue;
                const auto next=P::Landing::Inspect(fresh,chart,r,hand,1.61);
                REQUIRE(next && next->Entry.ElevationM==prior->Entry.ElevationM &&
                        next->Look.ElevationM==prior->Look.ElevationM && next->MaxGrade==prior->MaxGrade &&
                        next->MinChordM==prior->MinChordM && next->MinBankM==prior->MinBankM);
            }
            const auto& h=ledger[r];
            REQUIRE(h.TalusL<=h.CutL);
            exportL+=std::int64_t(h.CutL-h.TalusL);
            coarseL+=std::int64_t(h.TalusL);
            std::printf("PLC1 seed=%u r=%d nodes=%d cut=%llu kept=%llu deposits=%d\n",unsigned(seed),r,h.Blocks,
                        static_cast<unsigned long long>(h.CutL),static_cast<unsigned long long>(h.TalusL),h.Deposits);
        }
        for(const auto& e:expected) if(seed==e.Seed)
        {
            REQUIRE(old.Digest()==e.Stamp && ledger[0].Blocks==e.Blocks &&
                    ledger[0].CutL==std::uint64_t(e.Cut) && ledger[0].TalusL==std::uint64_t(e.Kept));
        }
        std::int64_t net=0,added=0;
        int changed=0,steep=0,after=0;
        for(int j=-P::Half;j<=P::Half;++j) for(int i=-P::Half;i<=P::Half;++i)
        {
            const auto x=old.Face(i,j),y=fresh.Face(i,j);
            const auto link=fresh.Receiver(i,j);
            REQUIRE(x && y && old.Receiver(i,j)==link);
            const double z=y->Height(i,j),delta=x->Height(i,j)-z;
            if(delta!=0.)
            {
                const auto a=old.At(i,j),b=fresh.At(i,j);
                REQUIRE(link && a && b && a->BankM>2.5 && b->ElevationM>=b->StageM+.299999 &&
                        std::hypot(i-chart.Start.X,j-chart.Start.Y)>=64. && a->AreaM2==b->AreaM2);
                const auto height=[&](int u,int v){return fresh.Face(u,v)->Height(u,v);};
                REQUIRE(height((*link)[0],(*link)[1])<z);
                for(const int e:P::Detail::Edges)
                {
                    const int k=P::Detail::Key(i,j)+e,u=k%P::Width-P::Half,v=k/P::Width-P::Half;
                    const auto up=fresh.Receiver(u,v);
                    if(up && (*up)[0]==i && (*up)[1]==j) REQUIRE(height(u,v)>z);
                }
                net+=std::llround(1000.*delta);
                added+=std::llround(1000.*(b->TalusM-a->TalusM));
                REQUIRE(b->SedimentM==b->TalusM);
            }
            if(i==P::Half || j==P::Half) continue;
            for(double d:{.25,.75})
            {
                const auto p=old.Face(i+d,j+d),q=fresh.Face(i+d,j+d);
                if(p==q) continue;
                REQUIRE(p && q && Grade(*p)>.65+1.e-10);
                if(Grade(*p)>=4.-1.e-10){REQUIRE(Grade(*q)>=4.-1.e-10);++steep;}
                if(Grade(*q)>=4.-1.e-10) ++after;
                ++changed;
            }
        }
        REQUIRE(net==exportL && added==coarseL);
        std::printf("PLC1 changed=%d steep=%d->%d terrain=%016llx\n",changed,steep,after,
                    static_cast<unsigned long long>(replay));
    }
    P::Plucking::Ledger second{};
    const auto repeated=P::Ground::SurveyPluck(seed,chart,cancel,second);
    REQUIRE(repeated.Valid() && repeated.Digest()==replay && ledger==second);
    std::printf("PLC1 replay seed=%u passed\n",unsigned(seed));
    return 0;
}
