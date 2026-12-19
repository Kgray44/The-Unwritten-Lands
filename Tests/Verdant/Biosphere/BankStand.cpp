// Private 4 m mixed controls plus the actual 25 cm inland fit. No UE,
// grants or shared writes. Keep the prior packet separate on each world.
#include <memory>
#include <fstream>
#include <iomanip>
#include <string>
#include "WoodlandFixture.h"
#include "Verdant/Terra/BankRoot.h"
#include "Verdant/Biosphere/BankRead.h"
#include "Verdant/Biosphere/BankStand.h"
#ifdef BIOSPHERE_ESCARPMENT
#include "Verdant/Biosphere/SteepPockets.h"
#endif

namespace BS=Terra::Woodland::Banks;
namespace Route=Verdant::CoveSelection;
using Plan=W::BankStand;

struct Fitted
{
    const W::World& Land;
    const WoodlandFixture& Stand;
    BS::Stamp Key;
    using Pair=std::pair<int,int>;
    struct Line {double X,Y,U,V;};
    std::map<Pair,BS::Node> Points;
    std::vector<Line> Boundary;
    std::set<Pair> Tidal;
    unsigned Absent=0,Flood=0,Stone=0,Upper=0;
    Fitted(const W::World& w,const WoodlandFixture& f):
        Land(w),Stand(f),Key{w.Field.Seed,w.Producer,w.Digest,1,2}
    {
        assert(f.River.Pitch==.25);
        for (const auto& [i,j]:f.Patches)
        {
            for (int y=j*16;y<=j*16+16;++y)
            for (int x=i*16;x<=i*16+16;++x)
            {
                if (Points.contains({x,y})) continue;
                const double h=f.Base(.25*x,.25*y);
                const auto a=f.River.Vertex(f.Field,.25*x,.25*y,h);
                const auto n=W::FreshBank::Packed(float((a.Bed+a.Depth)*100.),float(a.Depth*100.),
                                                   a.Gravel,a.Wet,h<.69);
                if (!n || !n->Valid()) {Tidal.emplace(x,y);continue;}
                Points.emplace(Pair{x,y},BS::Node{a.Bed,n->Z,n->Lower,n->Upper});
            }
        }
        // On each active triangle, intersect D=0 with its edges using
        // all three packed depths at maximum rain. Dry land distances are
        // to these segments, never to the raw guide or channel width.
        for (const auto& [i,j]:f.Patches)
        for (int y=j*16;y<j*16+16;++y)
        for (int x=i*16;x<i*16+16;++x)
        for (int d:{1,-1})
        {
            const int u=x+(d<0),v=y+(d<0);
            const auto face=Read(u,v,d);
            if (!face) continue;
            std::array<double,3> px{u*.25,(u+d)*.25,u*.25},py{v*.25,v*.25,(v+d)*.25};
            std::array<double,2> hx{},hy{};
            unsigned count=0;
            for (unsigned k=0;k<3;++k)
            {
                const auto l=(k+1)%3;
                const double a=(*face)[k].Upper,b=(*face)[l].Upper;
                if ((a>0.)==(b>0.)) continue;
                assert(count<2);
                const double t=a/(a-b);
                hx[count]=px[k]+t*(px[l]-px[k]);hy[count]=py[k]+t*(py[l]-py[k]);
                ++count;
            }
            if (count==2) Boundary.push_back({hx[0],hy[0],hx[1],hy[1]});
        }
        assert(!Boundary.empty());
    }
    std::optional<BS::Triangle> Read(int i,int j,int d) const
    {
        BS::Triangle face{};
        for (int k=0;k<3;++k)
        {
            auto it=Points.find({i+d*(k==1),j+d*(k==2)});
            if (it==Points.end()) return {};
            face[k]=it->second;
        }
        return face;
    }
    double Water(double x,double y) const
    {
        double nearest=1.e6;
        for (const auto& v:Boundary)
        {
            const double a=v.U-v.X,b=v.V-v.Y;
            const double t=std::clamp(((x-v.X)*a+(y-v.Y)*b)/std::max(1.e-20,a*a+b*b),0.,1.);
            const double dx=x-v.X-t*a,dy=y-v.Y-t*b;
            nearest=std::min(nearest,dx*dx+dy*dy);
        }
        return std::sqrt(nearest);
    }
    bool Uncut(int i,int j) const
    {
        // An outer fan may be stitched to a finer neighbour. Only accept
        // a plain coarse square with no shared fine edge or wet vertex.
        for (auto [a,b]:std::array<Pair,4>{{{1,0},{-1,0},{0,1},{0,-1}}})
            if (Stand.Patches.contains({i+a,j+b})) return false;
        for (int y=j;y<=j+1;++y) for (int x=i;x<=i+1;++x)
        {
            if (Tidal.contains({16*x,16*y})) return false;
            const auto it=Points.find({16*x,16*y});
            if (it!=Points.end() && (it->second.Upper>=-.0005 ||
                std::abs(it->second.Z-Stand.Base(x*4.,y*4.))>.00001)) return false;
        }
        return true;
    }
    double Peak(double x,double y,double crown) const
    {
        // Conservative affine upper bound. Along the shared diagonals
        // take both neighbouring faces. This only rejects, never seats.
        double worst=-1.e6;
        for (int j=int(std::floor((y-crown)/4.));j<=std::floor((y+crown)/4.);++j)
        for (int i=int(std::floor((x-crown)/4.));i<=std::floor((x+crown)/4.);++i)
        {
            const double dx=x-std::clamp(x,4.*i,4.*(i+1)),dy=y-std::clamp(y,4.*j,4.*(j+1));
            if (dx*dx+dy*dy>crown*crown) continue;
            if (Stand.Patches.contains({i,j}))
            {
                for (int b=j*16;b<=j*16+16;++b)
                for (int a=i*16;a<=i*16+16;++a)
                {
                    if (std::hypot(.25*a-x,.25*b-y)>crown+.354) continue;
                    auto it=Points.find({a,b});
                    if (it==Points.end()) return 1.e6;
                    worst=std::max({worst,it->second.MeshZ,it->second.Z});
                }
                continue;
            }
            // Bound a coarser/stitch fan by its corners and shared edge
            // points. Never count it as a certified dry root seat.
            for (int v=j;v<=j+1;++v)
            for (int u=i;u<=i+1;++u)
                worst=std::max(worst,Stand.Base(u*4.,v*4.));
            for (int n=0;n<=16;++n)
            for (auto [u,v]:std::array<Pair,4>{{{16*i+n,16*j},{16*i+n,16*j+16},
                                                  {16*i,16*j+n},{16*i+16,16*j+n}}})
            {
                if (Tidal.contains({u,v})) return 1.e6;
                if (auto it=Points.find({u,v});it!=Points.end())
                    worst=std::max({worst,it->second.MeshZ,it->second.Z});
            }
        }
        return worst;
    }
    std::optional<Plan::Seat> operator()(double x,double y,double r,double crown,unsigned,double)
    {
        const auto owner=[&](BS::Stamp key,int i,int j)->std::optional<bool>{
            if (key!=Key) return {};
            if (Stand.Patches.contains({i,j})) return true;
            if (Uncut(i,j)) return false;
            return {};
        };
        const auto read=[&](BS::Stamp key,int i,int j,int d)->std::optional<BS::Triangle>{
            if (key!=Key) return {};
            return Read(i,j,d);
        };
        const auto coarse=[&](BS::Stamp key,int i,int j,int d)->std::optional<BS::Triangle>{
            if (key!=Key) return {};
            BS::Triangle points{};
            for (int k=0;k<3;++k)
            {
                const double z=Stand.Base(4.*(i+d*(k==1)),4.*(j+d*(k==2)));
                points[k]={z,z,-.001,-.001};
            }
            return points;
        };
        // Known excluded regions in a complete fixture include unverified
        // stitch fans. A partial live owner would return nullopt instead.
        if (!Stand.Clear(x,y,r,false)) {++Stone;return Plan::Seat{};}
        const auto root=BS::Root::Survey(Land,Key,x,y,r,owner,read,coarse);
        if (!root || (!root->Fine && !root->Coarse)) {++Absent;return Plan::Seat{};}
        if (root->Wet) {++Upper;return Plan::Seat{};}
        if (Stand.Floodplain(x,y,root->Z-root->Below)) {++Flood;return Plan::Seat{};}
        const double z=Stand.Ground(x,y);
        if (std::abs(root->Z-z)>.0001) return {};
        const double wet=Water(x,y);
        for (const auto& [u,v]:Tidal)
            if (std::hypot(.25*u-x,.25*v-y)<=wet+.354) {++Absent;return Plan::Seat{};}
        return Plan::Seat{true,true,z,root->Grade,root->Above+.0001,root->Below+.0001,
                           std::max(0.,Peak(x,y,crown)-z),wet};
    }
};

static void replay(const char* label,const Route::FEntry& entry,std::size_t expected,Plan::Id snapshot)
{
    const auto w=Route::ForestFor({entry.Seed,512.,84.},entry.Digest);
    auto s=std::make_unique<WoodlandFixture>(w);
    W::BeltMix mixed;
    assert(mixed.Build(w,.64f,[&](double x,double y,double r){return s->Clear(x,y,r);},true));
    const auto base=mixed.Rows();
    assert(base.size()==expected && Plan::ParentStamp(base)==snapshot);
    const auto curve=std::span<const Coast::RillPoint>(s->River.Path.data(),s->Course.Num());
    const Plan::Permit key{13,snapshot,w.Field.Seed,w.Producer,w.Digest,w.Field.Seed,Plan::Revision,true,true,true};
    auto wrong=key;
    wrong.Fresh=false;
    Plan existing;
    assert(!existing.Begin(wrong,w,mixed,curve));
    wrong=key;wrong.Digest^=1u;
    Plan stale;
    assert(!stale.Begin(wrong,w,mixed,curve));
    wrong=key;wrong.ScatterSeed^=731u;
    Plan broken;
    assert(!broken.Begin(wrong,w,mixed,curve));
    const auto start=Clock::now();
    Fitted survey(w,*s);
    const auto setup=Milliseconds(start);
    const auto tick=Clock::now();
    Plan plan;
    assert(plan.Begin(key,w,mixed,curve));
    auto sample=[&](double x,double y,double r,double crown,unsigned form,double scale){
        return survey(x,y,r,crown,form,scale);
    };
    unsigned steps=0;
    while (!plan.Ready()) {assert(plan.Step(key,w,sample,16));++steps;}
    const auto elapsed=Milliseconds(tick);
    assert(!plan.Resolve(wrong,w));
    const auto rows=plan.Resolve(key,w).value();
    const auto& stats=plan.Stats();
    const auto stone=survey.Stone,missing=survey.Absent,upper=survey.Upper,flood=survey.Flood;
    assert(stats.Trials==stats.Habitat+stats.Spacing+stats.Closed+stats.Support+stats.Water+rows.size());
    Plan other;
    assert(other.Begin(key,w,mixed,curve));
    while (!other.Ready()) assert(other.Step(key,w,sample,3));
    auto again=other.Resolve(key,w).value();
    assert(rows.size()==again.size() && Plan::ParentStamp(base)==snapshot);
    Plan unknown;
    assert(unknown.Begin(key,w,mixed,curve));
    assert(!unknown.Step(key,w,[](double,double,double,double,unsigned,double){
        return std::optional<Plan::Seat>{};
    },Plan::MaxTrials));
    assert(!unknown.Resolve(key,w));
    std::set<Plan::Id> ids;
    for (const auto& q:base) assert(ids.insert(q.Tree.Id).second);
    std::ofstream csv(std::string(label)+"Bank.csv");
    csv<<"Id,Form,X,Y,Z,Scale,Yaw,Exposure,Maturity,Root,Crown,Side,Along,AxisM,WaterM,Grade,Rise,DeltaZ\n"
       <<std::setprecision(17);
    Plan::Id hash=14695981039346656037ull;
    std::map<unsigned,unsigned> forms;
    double gap=1.e6,body=1.e6;
    for (std::size_t n=0;n<rows.size();++n)
    {
        const auto& q=rows[n];
        const auto& p=q.Row.Tree;
        const auto& r=again[n].Row.Tree;
        const auto a=Art::Find(p.Form);
        assert(p.Id==r.Id && p.Form==r.Form && p.X==r.X && p.Y==r.Y && p.Z==r.Z && p.Yaw==r.Yaw && p.Scale==r.Scale);
        assert(ids.insert(p.Id).second && a && a->Intent==Art::Collision::ExistingProxy);
        assert(q.Row.Slope && !q.Row.Original && a->TrunkRadiusM==.16 && a->TrunkHeightM==4.67);
        const double root=1.15*p.Scale+Plan::Reserve;
        assert(!s->Floodplain(p.X,p.Y,p.Z) && s->Clear(p.X,p.Y,root,false));
        assert(p.Z==s->Ground(p.X,p.Y) && q.Ground.Grade<=.52 && q.Ground.WaterM>1.6+root);
        const auto inspect=[&](const W::Belt::Row& b){
            const auto art=Art::Find(b.Tree.Form);
            const double d=std::hypot(p.X-b.Tree.X,p.Y-b.Tree.Y);
            gap=std::min(gap,d-root-(b.Slope?1.15:art->RootM)*b.Tree.Scale);
            if (art->Intent==Art::Collision::ExistingProxy)
                body=std::min(body,d-.205*(p.Scale+b.Tree.Scale)-Plan::Reserve);
        };
        for (const auto& b:base) inspect(b);
        for (std::size_t k=0;k<n;++k) inspect(rows[k].Row);
        ++forms[p.Form];
        hash=((hash^p.Id)*1099511628211ull^p.Form)*1099511628211ull;
        csv<<p.Id<<','<<p.Form<<','<<p.X<<','<<p.Y<<','<<p.Z<<','<<p.Scale<<','<<p.Yaw<<','
           <<q.Row.Growth.Exposure<<','<<q.Row.Growth.Maturity<<','<<a->RootM*p.Scale<<','<<a->CrownM*p.Scale<<','
           <<q.Section.Side<<','<<q.Section.Along<<','<<q.Section.Distance<<','<<q.Ground.WaterM<<','
           <<q.Ground.Grade<<','<<q.Ground.CrownRise<<','<<p.Z-w.At(p.X,p.Y)->ElevationM<<'\n';
    }
    // Simulated readback proves only the gate, not UE pose fidelity.
    std::vector<Plan::Mounted> packed;
    const auto mounted=[](const W::Stem& p)->Plan::Mounted{
        const auto angle=p.Yaw*std::numbers::pi/180.;
        const double u=p.Scale*std::cos(angle),v=p.Scale*std::sin(angle);
        return {{p.Id,p.Form,{p.X,p.Y,p.Z},{u,v,0.},{-v,u,0.},{0.,0.,p.Scale}},
            {p.X+.04*u+.02*v,p.Y+.04*v-.02*u,p.Z+1.99*p.Scale},{0.,0.,1.},.16*p.Scale,4.67*p.Scale};
    };
    for (const auto& q:rows) packed.push_back(mounted(q.Row.Tree));
    const auto covered=[](const auto&,const auto&){return std::optional<bool>{true};};
    assert(plan.CheckPacked(key,w,packed,covered));
    if (!packed.empty())
    {
        assert(!plan.CheckPacked(key,w,packed,[](const auto&,const auto&){return std::optional<bool>{};}));
        const auto ok=packed.front();
        packed[0].Center[0]+=.0011;
        assert(!plan.CheckPacked(key,w,packed,covered));
        packed[0]=ok;
        packed[0].Display.Z[1]+=.001;
        assert(!plan.CheckPacked(key,w,packed,covered));
        packed.pop_back();
        assert(!plan.CheckPacked(key,w,packed,covered));
    }
    assert(csv && gap>.14 && body>1.8);
    std::printf("bank %s parents=%zu n=%zu mapped=%016llx changedZ=%u forms=%u/%u/%u/%u gap=%.4f "
       "capsules=%.4f budget=%zu/%u steps=%u setup=%.2f solve=%.2f\n",label,base.size(),rows.size(),hash,
       stats.ChangedZ,forms[101],forms[102],forms[202],forms[302],gap,body,plan.Bytes(),stats.Trials,steps,setup,elapsed);
    std::printf("bank rejects habitat=%u spacing=%u stone=%u unknown=%u upper=%u flood=%u support=%u water=%u\n",
        stats.Habitat,stats.Spacing,stone,missing,upper,flood,stats.Support,stats.Water);
#ifdef BIOSPHERE_ESCARPMENT
    #include "SteepPockets.inl"
#endif
    for (int direction:{1,-1})
    {
        std::vector<double> near,along{curve.front().Along,curve.back().Along};
        unsigned oldCut=0,close=0;
        for (const auto& q:rows) if (q.Section.Side==direction)
        {
            near.push_back(q.Ground.WaterM);
            along.push_back(q.Section.Along);
            oldCut+=q.Section.Distance<13.;
            close+=q.Ground.WaterM<=7.;
        }
        std::sort(near.begin(),near.end());
        std::sort(along.begin(),along.end());
        double longest=0.;
        for (std::size_t k=1;k<along.size();++k) longest=std::max(longest,along[k]-along[k-1]);
        std::printf("bank %s side=%d n=%zu inside13=%u within7=%u min=%.3f median=%.3f longest=%.3f\n",
            label,direction,near.size(),oldCut,close,near.empty()?-1.:near[0],
            near.empty()?-1.:near[near.size()/2],longest);
    }
}

int main()
{
    replay("Wildwood",Route::Wildwood,8922,0x7a44f0a524e30890ull);
    replay("Corrie",Route::Corrie,6423,0xe42f6a24afc9ca47ull);
    replay("Ridge",Route::Ridge,8094,0xe9206c1404374d35ull);
}
