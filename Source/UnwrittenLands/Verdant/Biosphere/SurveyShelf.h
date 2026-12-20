#pragma once
#include "SurveyPatches.h"

// Optional second pass on a fully accepted SurveySpur upper grove.
// Keep all legacy indices, roots, trunk grants, grass and litter in place.
// Only the original live and combined capacities left unused are available.
namespace Verdant::Biosphere::ForestTiles::SurveyPatches
{
struct Shelf
{
    static constexpr unsigned Version=ShelfEdition,Extra=16,Slots=64;
    struct Report
    {
        unsigned Tested{},Fitted{},Toe{},Lip{},Young{},Fern{},Left{},Right{};
        std::array<unsigned,4> Triangles{}; // each hypothetical uniform tier, no culling
    };
private:
    struct Site
    {
        Plant Item{};
        double Size{},Spin{},Score{};
        int Side{};
        bool Top{};
    };
    struct Work
    {
        Patch::Index Canopy{};
        std::array<Site,Slots> Pool{};
        std::array<bool,Slots> Taken{};
        unsigned Count=0;
        static bool Better(const Site& a,const Site& b)
        {
            return a.Score>b.Score || (a.Score==b.Score && a.Item.Id<b.Item.Id);
        }
        void Keep(const Site& s)
        {
            if (Count<Slots) Pool[Count++]=s;
            else
            {
                auto& last=*std::max_element(Pool.begin(),Pool.end(),Better);
                if (Better(s,last)) last=s;
            }
        }
    };
    static_assert(sizeof(Work)<42*1024);

    static double Apart(const Plant& a,const Plant& b)
    {
        const auto& p=a.Pose.Pivot;
        const auto& q=b.Pose.Pivot;
        return std::hypot(p.X-q.X,p.Y-q.Y);
    }
    static bool Free(const Plan& plan,const Plant& a)
    {
        for (unsigned i=0;i<plan.Used;++i)
            if (!Patch::Separate(plan.Rows[i],a)) return false;
        return true;
    }

    // The 20 m radius is relative to the lower hydraulic station. Neither
    // the viewing direction nor the bank chosen for the walk is an input.
    template<class Gate,class Clear>
    static bool Collect(Work& w,Report& r,const Plan& plan,const Gate& gate,
                        const Grid& grid,const Meadow& field,const Clear& clear)
    {
        const auto& route=*grid.Fall;
        const auto line=gate.Land.Course(route.Reach);
        const auto drop=gate.Land.Drop(route.Reach);
        if (!drop || *drop!=route.Drop || drop->Lower<0 || unsigned(drop->Lower)>=line.size() ||
            !(drop->LiftM>0.)) return false;
        const auto& toe=line[drop->Lower];
        const auto& key=plan.Signed.Adults.Population;
        const int ox=int(std::floor(toe.X)),oy=int(std::floor(toe.Y));
        for (int j=oy-20;j<=oy+20;++j)
        {
            if (!gate.Alive()) return false;
            for (int i=ox-20;i<=ox+20;++i) for (unsigned phase=0;phase<2;++phase)
            {
                const auto u=[&](unsigned k){return Coast::Unit(key.Seed,i,j,29200+10*phase+k);};
                const double x=i+.08+.84*u(0),y=j+.08+.84*u(1);
                const double a=x-toe.X,b=y-toe.Y;
                if (a*a+b*b>400. || !Patch::Corridor(grid,x,y,.28)) continue;
                if (!field.Clear(x,y,.047)) continue;
                const auto gap=w.Canopy.Find(x,y,.28,true);
                if (!gap.Tree) continue;
                const auto s=gate.Land.Sample(x,y);
                if (!s) return false;
                const double along=s->AlongM-toe.AlongM;
                if (s->Reach!=route.Reach || s->BankM<2.6 || s->BankM>15. || along< -7. || along>17. ||
                    s->Grade>.52 || s->Soil<.42 || s->Bedrock>=.50 || s->Moisture>=.94) continue;
                const double above=s->ElevationM-toe.StageM;
                const bool top=above>.78*drop->LiftM;
                if (!top && !(above>.15 && above<.46*drop->LiftM)) continue;

                // Preserve the ordinary community and treeline vetoes. Use
                // the same unmodified district, never a post-plant estimate.
                const auto group=gate.Source().Sample(x,y);
                if (!group || !Detail::Valid(*group)) return false;
                if (group->Open>=.85 || group->Density<=.01 || group->Moisture>=.94 ||
                    group->Z>=group->TreelineM) continue;
                // Birch responds to brighter, damper gaps. Give the lower
                // layer its own chance where a young crown cannot fit.
                const double birch=Detail::Unit(.15+.32*group->Moisture+.27*s->Solar+
                    .18*group->Pioneer-.14*group->Evergreen+
                    (gap.Tree->Tree.Form==302 ? .21 : 0.)-(top ? .14 : 0.));
                const bool fan=s->Moisture>.53 && u(6)<.66;
                for (int use=0;use<2;++use)
                {
                    const bool tree=use==0;
                    const unsigned code=tree ? (u(3)<birch ? 314u : 114u) : (fan ? 504u : 503u);
                    const double size=std::round(1024.*(tree ? .925+.13*u(2) : .94+.36*u(4)))/1024.;
                    const auto shape=Patch::Shape(code,size);
                    const double need=shape.Sweep+GuardM;
                    if (gap.Edge<=need || !field.Clear(x,y,shape.Root) || !Patch::Corridor(grid,x,y,need))
                        continue;
                    Plant row{Patch::Address(key.Seed,i,j,14+phase),gap.Tree->Tree.Id,
                        code,{},shape.Sweep,shape.Root};
                    row.Pose.Pivot={x,y,s->ElevationM};
                    if (!Free(plan,row)) continue;
                    // Screen the entire closed sweep for shallow soil or
                    // resistant rock, even on a gentle triangle by the lip.
                    ++r.Tested;
                    const double spin=u(5)*6.283185307179586;
                    const auto ok=Patch::Fit(gate,key,grid,field,w.Canopy,row,size,spin,true);
                    if (!ok) return false;
                    if (!*ok || !clear(row)) continue;
                    ++r.Fitted;
                    const double score=(tree ? 2. : 0.)+(top ? 0. : .60)+.40*u(7)+.24*s->Soil+
                        .15*std::min(gap.Edge,1.5)+.09*group->Lee;
                    w.Keep({row,size,spin,score,s->CrossM>0. ? 1 : -1,top});
                    break;
                }
            }
        }
        return true;
    }
public:
    // Call ONCE before the upper plan is exposed. Refusal cannot alter
    // the sealed baseline. A successful empty extension retains its key.
    struct Allow { bool operator()(const Plant&) const {return true;} };
    template<class Gate,class Clear=Allow>
    static std::optional<Report> Extend(Plan& plan,const Grove::Window& area,const Gate& gate,
                                       const Grid& grid,const Meadow& field,const Clear& available={})
    {
        if (!plan.Ready || plan.Signed.Revision!=Edition || !grid.Fall ||
            field.Focus.X!=grid.Fall->Look.X || field.Focus.Y!=grid.Fall->Look.Y ||
            !plan.Match(area,gate,grid,field)) return {};
        Report r{};
        const unsigned room=std::min(Extra,std::min(Limit-plan.Used,GreenLimit-plan.Cost.Young-plan.Cost.Fern));
        if (room<2) return r;
        const auto* receipt=area.Read(gate);
        auto w=std::make_unique<Work>();
        if (!receipt || !w->Canopy.Build(area,gate,*receipt) || !Collect(*w,r,plan,gate,grid,field,available)) return {};
        std::sort(w->Pool.begin(),w->Pool.begin()+w->Count,Work::Better);
        std::array<unsigned,Extra> chosen{};
        unsigned count=0;
        const auto clear=[&](const Plant& p){
            for (unsigned n=0;n<count;++n)
            {
                const auto& q=w->Pool[chosen[n]].Item;
                if (Apart(p,q)<2.75) return false;
            }
            return true;
        };
        // Keep irregular breaks. An upper or lower bank may have no sites.
        // Do not carry a pair across the water or across the wall itself.
        for (unsigned i=0;i<w->Count && count+2<=room;++i)
        {
            const auto& p=w->Pool[i];
            if (w->Taken[i] || !clear(p.Item) || (p.Side>0 ? r.Left : r.Right)>=8) continue;
            for (unsigned j=i+1;j<w->Count;++j)
            {
                const auto& q=w->Pool[j];
                if (w->Taken[j] || q.Side!=p.Side || q.Top!=p.Top ||
                    std::abs(p.Item.Pose.Pivot.Z-q.Item.Pose.Pivot.Z)>.85 ||
                    !Patch::Separate(p.Item,q.Item) || Apart(p.Item,q.Item)>2.55 || !clear(q.Item)) continue;
                w->Taken[i]=w->Taken[j]=true;
                chosen[count++]=i;chosen[count++]=j;
                (p.Side>0 ? r.Left : r.Right)+=2;
                (p.Top ? r.Lip : r.Toe)+=2;
                break;
            }
        }
        if (!plan.Match(area,gate,grid,field)) return {};
        if (!count) return r;
        const auto before=plan.Signed;
        const auto stats=plan.Cost;
        for (unsigned i=0;i<count;++i)
        {
            const auto& q=w->Pool[chosen[i]];
            plan.Fitted[plan.Used]={q.Size,q.Spin};
            plan.Rows[plan.Used++]=q.Item;
            const bool young=Patch::Young(q.Item.Code);
            if (young) ++r.Young;
            else ++r.Fern;
            for (unsigned lod=0;lod<4;++lod)
                r.Triangles[lod]+=young ? Arbor::Brushwood::Find(q.Item.Code)->Triangles[lod] :
                                           Vale::Find(q.Item.Code)->Triangles[lod];
        }
        plan.Cost.Patches+=count/2;plan.Cost.Young+=r.Young;plan.Cost.Fern+=r.Fern;
        plan.Signed.Revision=Version;
        plan.Sign();
        Fold(plan.Signed.Signature,Version);
        Fold(plan.Signed.Signature,before.Signature);
        if (!plan.Signed.Signature || !plan.Match(area,gate,grid,field))
        {
            plan.Used-=count;plan.Cost=stats;plan.Signed=before;
            return {};
        }
        return r;
    }
};
}
