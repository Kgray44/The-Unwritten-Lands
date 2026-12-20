#include "Verdant/Terra/ProvinceSurveyGrid.h"
#include "Verdant/Arbor/SurveyBranches.h"
#ifdef SURVEY_RIVER
#include "../Arbor/RiverProbe.h"
#include "Verdant/Arbor/RiverPortrait.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace
{
namespace P=Terra::Province;
namespace F=Verdant::Biosphere::ForestTiles;
namespace G=F::SurveyGrove;
namespace A=Verdant::Arbor::SpurGrove;
#define VERIFY_SURVEY(ok) do { if (!(ok)) {std::fprintf(stderr,"survey failed line %d\n",__LINE__); std::abort();} } while (false)
void Test(unsigned seed)
{
    std::atomic_bool cancelled=false;
    const auto keep=[&]{return !cancelled.load();};
    const auto map=Verdant::Province::Make(seed);
#ifdef SURVEY_PLUCK
    P::Plucking::Ledger cuts{};
    const auto g=P::Ground::SurveyPluck(seed,map,cancelled,cuts);
#else
    const auto g=P::Ground::SurveySpur(seed,map,cancelled);
#endif
    VERIFY_SURVEY(g.Valid());
    P::Survey::Grid grid;
    grid.Select(g,map);
    const auto& a=grid.Fall;
#ifdef SURVEY_PLUCK
    VERIFY_SURVEY(a && cuts[a->Reach].Blocks>0);
    std::printf("PLC1 grid seed=%u ground=%016llx\n",seed,static_cast<unsigned long long>(g.Digest()));
#else
    VERIFY_SURVEY(seed!=232 || (a && g.Digest()==0x99a651677a7bd471ull));
#endif
    long long area=0;
    int index=0,vertices=0;
    P::Survey::Rows rows;
    std::vector<int> seen(2049*2049,-1);
    const auto node=[&](int x,int y){
        VERIFY_SURVEY(std::abs(x)<=1024 && std::abs(y)<=1024);
        int& full=seen[(y+1024)*2049+x+1024];
        int& ring=rows.At(x,y);
        VERIFY_SURVEY(full==ring);
        if (full<0)
        {
            full=ring=vertices++;
            VERIFY_SURVEY(g.At(x,y).has_value());
        }
    };
    VERIFY_SURVEY(grid.Build([&](int x,int y,int b,int c,int u,int v){
        node(x,y);node(b,c);node(u,v);
        const int twice=(c-y)*(u-x)-(b-x)*(v-y);
        VERIFY_SURVEY(twice>0);
        area+=twice;
        if (twice==1)
        {
            const auto tri=g.Face(x+.25*(u-x),y+.25*(c-y));
            VERIFY_SURVEY(b==x && v==y && c-y==u-x && tri && tri->X==x && tri->Y==y &&
                tri->Step==c-y && grid.Offset(x,y,c-y)==index);
        }
        index+=3;
        return true;
    },keep));
    VERIFY_SURVEY(area==2ll*2048*2048 && vertices<=grid.Fine*289+33400);
    std::printf("Survey seed=%u cells=%d vertices=%d faces=%d reach=%d drop=%.3f\n",
        seed,grid.Fine,vertices,index/3,a?a->Reach:-1,a?a->StageFallM:0.);
    const auto prior=a ? 0x535652590200ull+2*a->Reach+(a->Hand>0) : 0x434c45415201ull;
    const G::Gate gate{map,g,G::Version,1ull,prior,keep,[&](const F::Ticket&,const F::Query& q)->std::optional<bool>{
        if (!a) return true;
        const auto& r=q.Candidate;
        const double x=r.Tree.X-a->Entry.X,y=r.Tree.Y-a->Entry.Y;
        const double u=a->Look.X-a->Entry.X,v=a->Look.Y-a->Entry.Y;
        const double t=std::clamp((x*u+y*v)/(u*u+v*v),0.,1.);
        return std::hypot(x-u*t,y-v*t)>r.HoldM()+1.;
    }};
    for (int n=0;n<=int(a.has_value());++n)
    {
        const auto centre=n ? Verdant::Province::Point{a->Look.X,a->Look.Y} : map.Start;
        auto forest=std::make_unique<G::Window>();
        VERIFY_SURVEY(forest->PrepareAt(gate,centre));
        const auto* proof=forest->Read(gate);
        VERIFY_SURVEY(proof);
        const auto art=A::Bind(*forest,gate,A::Art::Full);
        VERIFY_SURVEY(art);
        Verdant::Arbor::SurveyBranches::Selection branches;
        const auto from=n ? Verdant::Province::Point{a->Entry.X,a->Entry.Y} : centre;
        VERIFY_SURVEY(branches.Choose(*forest,gate,centre,from));
#ifdef SURVEY_RIVER
        const auto pick=n ? Verdant::Arbor::RiverPortrait::Choose(*forest,gate,grid) :
            Verdant::Arbor::RiverPortrait::Subject{};
        if (n) VERIFY_SURVEY(pick.Count && pick.Arms && pick.Release>0.);
        unsigned portraits=0;
#endif
        unsigned total=0,upgraded=0,charge=0;
        for (unsigned tile=0;tile<G::Tiles;++tile)
        {
            const auto* owner=forest->Tile(gate,tile);
            VERIFY_SURVEY(owner);
            const auto batch=owner->Read();
            for (unsigned i=0;i<batch.Rows.size();++i)
            {
                const auto& t=batch.Rows[i].Tree;
                const double distance=std::hypot(t.X-centre.X,t.Y-centre.Y);
                const unsigned lod=distance<18.?1u:distance<43.?2u:3u;
                F::MixedModels::Spruce::Mesh mesh;
                VERIFY_SURVEY(A::Emit(*forest,gate,*art,*owner,i,lod,mesh));
                total+=unsigned(mesh.Vertices.size());
#ifdef SURVEY_RIVER
                VERIFY_SURVEY(Verdant::Arbor::RiverProbe::Compare(*forest,gate,*owner,i));
                if (pick.Id==t.Id)
                {
                    const auto river=A::Bind(*forest,gate,A::Art::River);
                    VERIFY_SURVEY(river && batch.SpruceAt(i) && batch.Rows[i].Bank &&
                        pick.Model==F::MixedModels::Serial(batch.Models[i]));
                    VERIFY_SURVEY(A::Emit(*forest,gate,*river,*owner,i,0,mesh));
                    VERIFY_SURVEY(mesh.Vertices.size()<=A::T::MaxVertices[0]);
                    ++portraits;
                    std::printf("PORTRAIT id=%llu reach=%d arms=%u range=%.2f views=%u model=%016llx vertices=%zu tris=%zu\n",
                        static_cast<unsigned long long>(t.Id),pick.Reach,pick.Arms,pick.Range,pick.Count,
                        static_cast<unsigned long long>(pick.Model),mesh.Vertices.size(),mesh.Indices.size()/3);
                    for (unsigned j=0;j<pick.Count;++j)
                        VERIFY_SURVEY(std::abs(std::hypot(t.X-pick.Views[j].X,t.Y-pick.Views[j].Y)-5.5)<1.e-6);
                }
#endif
                const unsigned chosen=branches.Level(t.Id,lod);
                if (chosen!=lod)
                {
                    VERIFY_SURVEY(chosen<lod && batch.SpruceAt(i));
                    VERIFY_SURVEY(A::Emit(*forest,gate,*art,*owner,i,chosen,mesh));
                    charge+=unsigned(mesh.Vertices.size());
                    ++upgraded;
                    std::printf("BRANCH id=%llu lod=%u vertices=%zu tris=%zu\n",
                        static_cast<unsigned long long>(t.Id),chosen,mesh.Vertices.size(),mesh.Indices.size()/3);
                }
            }
        }
        const auto& count=proof->Bindings;
        std::printf("site=%d spruce=%u maple=%u birch=%u vertices=%u stamp=%llx\n",n,count[0],count[1],count[2],
            total,static_cast<unsigned long long>(proof->Signature));
        VERIFY_SURVEY(total<=640000 && upgraded==branches.Count && charge<=branches.Charge && branches.Charge<=64000);
#ifdef SURVEY_RIVER
        VERIFY_SURVEY(portraits==unsigned(n));
#endif
        if (seed==232) VERIFY_SURVEY(upgraded>0);
    }
    cancelled=true;
    VERIFY_SURVEY(!grid.Build([](auto...){return true;},keep));
}
}
int main()
{
    for (unsigned seed:{232u,204u,17437u}) Test(seed);
#ifdef SURVEY_PLUCK
    std::puts("PLC1 grid passed");
#endif
}
