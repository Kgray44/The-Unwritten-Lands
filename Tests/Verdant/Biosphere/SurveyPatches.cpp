#include "Verdant/Biosphere/SurveyPatches.h"
#if defined(V3_SURVEY_SHELF)
#include "Verdant/Biosphere/SurveyShelf.h"
#endif
#include <cstdio>
#include <cstdlib>

// Test only. Recreate SurveyForest.h's immutable meadow fit recipients
// and compare their counts to the existing Valley159Q walk BEFORE probing.
namespace
{
namespace T=Terra::Province;
namespace F=Verdant::Biosphere::ForestTiles;
namespace G=F::SurveyGrove;
namespace A=Verdant::Arbor::SpurGrove;
namespace L=F::SurveyPatches;
using Point=Verdant::Province::Point;
#define CHECK_PATCH(expr) do { if (!(expr)) {std::fprintf(stderr,"SurveyPatches line %d\n",__LINE__);std::abort();} } while(false)

template<class Gate>
void Field(L::Meadow& f,const G::Window& w,const Gate& gate,unsigned expected)
{
    const auto& g=gate.Land;
    const Coast::Field noise{g.Seed(),1024.,1.};
    std::array<std::span<const F::Row>,G::Tiles> rows{};
    for (unsigned i=0;i<G::Tiles;++i) rows[i]=w.Tile(gate,i)->Read().Rows;
    unsigned count=0;
    for (int j=-40;j<40;++j) for (int i=-40;i<40;++i)
    {
        const int u=int(std::floor(f.Focus.X))+i,v=int(std::floor(f.Focus.Y))+j;
        const auto roll=[&](unsigned k){return Coast::Unit(g.Seed(),u,v,11600+k);};
        const double x=u+.06+.88*roll(0),y=v+.06+.88*roll(1);
        const auto s=g.Sample(x,y);
        if (!s || s->Grade>.53 || s->BankM<2.6 || s->CoastM<2.6 || s->ElevationM<.5) continue;
        double shade=0.;
        bool base=false;
        for (auto block:rows) for (const auto& r:block)
        {
            const double dx=x-r.Tree.X,dy=y-r.Tree.Y,d2=dx*dx+dy*dy;
            if (d2<1.44) {base=true;break;}
            shade=std::max(shade,1.-d2/(r.CrownM*r.CrownM));
        }
        const double green=std::clamp(.22+.53*s->Soil+.42*s->Moisture-.36*s->Bedrock-.46*shade+
            .43*noise.Noise(x,y,5.,11608),0.,.93);
        if (base || roll(2)>=green) continue;
        const double radius=.88*(.41+.25*roll(3));
        const auto face=g.Face(x,y);
        CHECK_PATCH(face);
        const auto diff=[&](int a,int b,double z){return z-face->Height(a,b);};
        double sink=0.,rise=0.;
        CHECK_PATCH(Terra::Contacts::UnitDisc(1024,x,y,radius,[&](int a,int b,int d,const Terra::Contacts::Clip& clip){
            const auto p=g.Face(a+.25*d,b+.25*d);
            if (!p) return false;
            const auto gap=clip.Range(diff(a,b,p->A),diff(a+d,b,p->B),diff(a,b+d,p->C));
            sink=std::max(sink,-gap.Lo);rise=std::max(rise,gap.Hi);return true;
        }));
        if (sink+rise>.065) continue;
        CHECK_PATCH(f.Keep(x,y,radius));++count;
    }
    CHECK_PATCH(count==expected && f.Seal(count));
}

struct Run
{
    unsigned Seed;
    std::uint64_t Digest,Home,Upper;
    unsigned FieldA,FieldB;
    double Yaw;
};
void Walk(Run control)
{
    std::atomic_bool stop=false;
    const auto keep=[&]{return !stop.load();};
    const auto map=Verdant::Province::Make(control.Seed);
    const auto land=T::Ground::SurveySpur(control.Seed,map,stop);
    CHECK_PATCH(land.Valid() && land.Digest()==control.Digest);
    L::Grid grid;
    grid.Select(land,map);
    CHECK_PATCH(grid.Fall && grid.Build([](auto...){return true;},keep));
    const auto& a=*grid.Fall;
    const auto prior=0x535652590200ull+2*a.Reach+(a.Hand>0);
    bool lost=false;
    const G::Gate gate{map,land,G::Version,1ull,prior,keep,[&](const F::Ticket&,const F::Query& q)->std::optional<bool>{
        if (lost) return {};
        const auto& r=q.Candidate;
        const double x=r.Tree.X-a.Entry.X,y=r.Tree.Y-a.Entry.Y;
        const double u=a.Look.X-a.Entry.X,v=a.Look.Y-a.Entry.Y;
        const double t=std::clamp((x*u+y*v)/(u*u+v*v),0.,1.);
        return std::hypot(x-u*t,y-v*t)>r.HoldM()+1.;
    }};
    for (unsigned n=0;n<2;++n)
    {
        const auto focus=n ? Point{a.Look.X,a.Look.Y} : map.Start;
        auto area=std::make_unique<G::Window>();
        CHECK_PATCH(area->PrepareAt(gate,focus));
        const auto art=A::Bind(*area,gate,A::Art::Full);
        CHECK_PATCH(art && art->Signature==(n ? control.Upper : control.Home));
        auto meadow=std::make_unique<L::Meadow>(focus);
        Field(*meadow,*area,gate,n ? control.FieldB : control.FieldA);
        L::Plan plan;
        CHECK_PATCH(plan.Prepare(*area,gate,*art,grid,*meadow));
        const auto key=plan.Stamp();
        L::Plan repeat;
        CHECK_PATCH(repeat.Prepare(*area,gate,*art,grid,*meadow) && repeat.Stamp()==key);
        CHECK_PATCH(plan.Current(key) && plan.Recheck(*area,gate,grid,*meadow));
        auto old=key;++old.Adults.Generation;
        CHECK_PATCH(!plan.Current(old));
        const auto& stats=plan.Stats();
        CHECK_PATCH(stats.Probes<=6272 && stats.Tried<=64 && stats.Beds<=64*14 &&
            stats.Patches*2<=stats.Young+stats.Fern && stats.Young+stats.Fern<=48 &&
            stats.Litter<=24 && plan.Read().size()<=72);
        unsigned i=0,forward=0;
        const double phi=control.Yaw*.017453292519943295;
        for (const auto& p:plan.Read())
        {
            const auto pos=p.Pose.Pivot;
            for (unsigned j=0;j<i;++j)
                CHECK_PATCH(p.Id!=plan.Read()[j].Id && L::Patch::Separate(p,plan.Read()[j]));
            CHECK_PATCH(L::Patch::Home(map.Start,pos.X,pos.Y,p.RadiusM+F::GuardM));
            CHECK_PATCH(L::Patch::Corridor(grid,pos.X,pos.Y,p.RadiusM+F::GuardM));
            CHECK_PATCH(meadow->Clear(pos.X,pos.Y,p.SupportM));
            bool found=false;
            for (unsigned t=0;t<G::Tiles;++t) for (const auto& r:area->Tile(gate,t)->Read().Rows)
            {
                found|=r.Tree.Id==p.Parent;
                CHECK_PATCH(std::hypot(pos.X-r.Tree.X,pos.Y-r.Tree.Y)>r.SweepM()+p.RadiusM+F::GuardM);
            }
            CHECK_PATCH(found && plan.Validate(key,i,p.Id,p.Code,p.Pose,p.Pose));
            auto shifted=p.Pose;shifted.Pivot.X+=.003;
            CHECK_PATCH(!plan.Validate(key,i,p.Id,p.Code,p.Pose,shifted));
            CHECK_PATCH(!plan.Validate(key,i,p.Id,p.Code,shifted,p.Pose));
            CHECK_PATCH(!plan.Aligned(key,i,p.Id+1,p.Code,p.Pose));
            CHECK_PATCH(!plan.Aligned(old,i,p.Id,p.Code,p.Pose));
            const double x=pos.X-focus.X,y=pos.Y-focus.Y,d=std::hypot(x,y);
            if (!n && L::Patch::Young(p.Code) && d>=5. && d<=20. &&
                x*std::cos(phi)+y*std::sin(phi)>=d*std::cos(41.5*.017453292519943295)) ++forward;
            std::printf("PATCH_ROW id=%llu parent=%llu code=%u x=%.9f y=%.9f z=%.9f r=%.6f\n",
                (unsigned long long)p.Id,(unsigned long long)p.Parent,p.Code,pos.X,pos.Y,pos.Z,p.RadiusM);
            ++i;
        }
        std::printf("PATCH_WINDOW seed=%u upper=%u signature=%llx offers=%u attempts=%u beds=%u groups=%u young=%u fern=%u litter=%u forward_start=%u\n",
            control.Seed,n,(unsigned long long)key.Signature,stats.Open,stats.Tried,stats.Beds,stats.Patches,
            stats.Young,stats.Fern,stats.Litter,forward);
#if defined(V3_SURVEY_SHELF)
        // Both upper and ordinary windows use the original accepted rows.
        // Verify append-only identity against a separate preparation, keep
        // every existing dry/contact test above, then repeat the extension.
        const auto trial=L::Shelf::Extend(plan,*area,gate,grid,*meadow);
        if (!n) CHECK_PATCH(!trial && plan.Current(key));
        else
        {
            CHECK_PATCH(trial && trial->Left<=8 && trial->Right<=8 && trial->Tested<=41*41*4);
            CHECK_PATCH(trial->Triangles[1]<=16*4001 && trial->Triangles[2]<=16*1791);
            const auto sum=trial->Young+trial->Fern;
            CHECK_PATCH(sum==trial->Left+trial->Right && sum==trial->Lip+trial->Toe &&
                sum%2==0 && sum<=L::Shelf::Extra && plan.Read().size()==i+sum &&
                plan.Read().size()<=L::Limit && stats.Young+stats.Fern<=L::GreenLimit &&
                stats.Litter==repeat.Stats().Litter && stats.Young==repeat.Stats().Young+trial->Young &&
                stats.Fern==repeat.Stats().Fern+trial->Fern);
            const auto after=plan.Stamp();
            CHECK_PATCH(after.Adults==key.Adults && plan.Current(key)==(sum==0) &&
                after.Revision==(sum ? L::ShelfEdition : L::Edition));
            if (sum) CHECK_PATCH(!L::Shelf::Extend(plan,*area,gate,grid,*meadow));
            for (unsigned j=0;j<i;++j)
            {
                const auto& p=plan.Read()[j];
                const auto& q=repeat.Read()[j];
                const auto same=[](const auto& u,const auto& v){
                    return u.X==v.X && u.Y==v.Y && u.Z==v.Z;
                };
                CHECK_PATCH(p.Id==q.Id && p.Parent==q.Parent && p.Code==q.Code &&
                    p.SupportM==q.SupportM && p.RadiusM==q.RadiusM && same(p.Pose.Pivot,q.Pose.Pivot) &&
                    same(p.Pose.X,q.Pose.X) && same(p.Pose.Y,q.Pose.Y) && same(p.Pose.Z,q.Pose.Z));
            }
            for (unsigned j=i;j<i+sum;++j)
            {
                const auto& p=plan.Read()[j];
                const auto& pos=p.Pose.Pivot;
                CHECK_PATCH(((p.Id>>22)&15)>=14 && (L::Patch::Young(p.Code)||L::Patch::Fern(p.Code)));
                const double need=p.RadiusM+F::GuardM;
                CHECK_PATCH(L::Patch::Home(map.Start,pos.X,pos.Y,need) && L::Patch::Corridor(grid,pos.X,pos.Y,need) &&
                    meadow->Clear(pos.X,pos.Y,p.SupportM));
                const auto bed=land.Footprint(pos.X,pos.Y,need);
                CHECK_PATCH(bed && bed->MinSoil>=.42 && bed->MaxBedrock<.50 && bed->MaxGrade<=.52);
                for (unsigned k=0;k<j;++k)
                {
                    const auto& other=plan.Read()[k];
                    CHECK_PATCH(other.Id!=p.Id && L::Patch::Separate(other,p));
                    if (k<i) continue;
                    const auto& q=other.Pose.Pivot;
                    const double d=std::hypot(pos.X-q.X,pos.Y-q.Y);
                    if ((k-i)/2==(j-i)/2) CHECK_PATCH(d<=2.55 && std::abs(q.Z-pos.Z)<=.85);
                    else CHECK_PATCH(d>=2.75);
                }
                bool supported=false;
                for (unsigned t=0;t<G::Tiles;++t) for (const auto& r:area->Tile(gate,t)->Read().Rows)
                {
                    const double d=std::hypot(pos.X-r.Tree.X,pos.Y-r.Tree.Y)-r.SweepM();
                    CHECK_PATCH(d>need);
                    supported|=r.Tree.Id==p.Parent && d<22.;
                }
                auto shifted=p.Pose; shifted.Pivot.Y+=.003;
                CHECK_PATCH(supported && plan.Validate(after,j,p.Id,p.Code,p.Pose,p.Pose) &&
                    !plan.Validate(after,j,p.Id,p.Code,shifted,p.Pose) &&
                    !plan.Validate(after,j,p.Id,p.Code,p.Pose,shifted) &&
                    !plan.Aligned(key,j,p.Id,p.Code,p.Pose));
                std::printf("SHELF_ROW seed=%u id=%llu parent=%llu code=%u x=%.10f y=%.10f z=%.10f r=%.10f\n",
                    control.Seed,(unsigned long long)p.Id,(unsigned long long)p.Parent,p.Code,pos.X,pos.Y,pos.Z,p.RadiusM);
            }
            const auto replay=L::Shelf::Extend(repeat,*area,gate,grid,*meadow);
            CHECK_PATCH(replay && replay->Triangles==trial->Triangles && repeat.Current(after) && plan.Recheck(*area,gate,grid,*meadow));
            std::printf("SHELF_WINDOW seed=%u before=%llx after=%llx tested=%u fit=%u toe=%u lip=%u left=%u right=%u young=%u fern=%u tris=%u,%u,%u,%u\n",
                control.Seed,(unsigned long long)key.Signature,(unsigned long long)after.Signature,
                trial->Tested,trial->Fitted,trial->Toe,trial->Lip,trial->Left,trial->Right,trial->Young,trial->Fern,
                trial->Triangles[0],trial->Triangles[1],trial->Triangles[2],trial->Triangles[3]);
        }
#endif
        if (!plan.Read().empty()) {lost=true;CHECK_PATCH(!plan.Recheck(*area,gate,grid,*meadow));lost=false;}
        stop=true;
        CHECK_PATCH(!plan.Recheck(*area,gate,grid,*meadow));
        stop=false;
        CHECK_PATCH(area->Read(gate)->Signature==art->Signature);
    }
}
}
int main()
{
    auto empty=std::make_unique<L::Meadow>(Point{-1.,1.});
    CHECK_PATCH(!empty->Clear(1.,1.,.34) && empty->Keep(-.75,.5,.5));
    CHECK_PATCH(empty->Seal(1) && !empty->Clear(.125,.5,.34) && empty->Clear(.15,.5,.34));
    CHECK_PATCH(!empty->Keep(.1,.1,.36) && !empty->Signature());
    Walk({204,0x0a58ac216a7ca09full,0x26af11fa0fe41b8bull,0x2bfa824293309d0bull,3475,3007,125.630});
    Walk({232,0x99a651677a7bd471ull,0x9fd5b4e0eb90aebeull,0x38ba531f3b93862aull,3652,2512,-88.093});
    Walk({17437,0x53b7023109ae0839ull,0x7be1abe75f1a6b5cull,0xe984271bb80a38c9ull,4122,3291,95.256});
}
