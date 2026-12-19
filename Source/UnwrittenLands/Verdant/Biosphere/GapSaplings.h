#pragma once
#include "WoodlandRights.h"
#include "Belt.h"
#include "Regional.h"
#include <type_traits>

namespace Verdant::Biosphere::Woodland
{
class FirstShelter;
// Disposable fresh mixed trial. Decorative satellites only, outside every
// existing padded crown. Never add these rows to Canopy or proxy arrays.
// Step takes frozen references on every call. Contact must certify the full
// footprint against the owner's remaining rights (including oversize holds),
// fitted water, exact dry height and live support. Unknown invalidates the job.
class GapSaplings
{
public:
    friend class CompactGrowth;
    friend class ReleaseGrowth;
    friend class FirstShelter;
    friend class Sprays;
    friend class CanopyLayer;
    enum class Right { Unknown, Closed, Open };
    struct Row
    {
        Stem Plant;
        std::uint64_t Parent;
        double Root,Crown;
    };
    // A bounded, fixed selector for a fresh trial. Empty is unavailable,
    // code zero is a known empty niche. A selector must stay pure and must
    // not consult presentation or elapsed time. The owner renews the ticket
    // for a change of recipe, selection policy or preceding event claims.
    struct Choice
    {
        unsigned Code{};
        double MinScale{},MaxScale{},RootM{},RadiusM{},Grade{},ReliefM{},LimbM{};
    };
    using Select=std::optional<Choice>(*)(const World&,const Site&,const Stem&,const Floor&,
                                         unsigned,double,double,double,double);
    struct Counts
    {
        unsigned Stations{},Terrain{},Grade{},Canopy{},Shelter{},Ecology{},Held{},Sibling{},Closed{};
    };
    using Input=Rights;
    static constexpr unsigned Stations=40,PerParent=2;
    static constexpr double Gap=.075;

private:
    static constexpr int Side=128;
    static constexpr unsigned Cells=Wildwood::Limit*2;
    static_assert(Cells*Cells<(1u<<17) && Stations<=64 && InfluenceM==8.);
    static_assert(PerParent*Regeneration::MaxParents<32767);
    const Brakes* Source=nullptr;
    std::uint64_t Token{};
    std::size_t Count{},Cursor{};
    Counts Reject{};
    bool Failed=false;
    Select Recipe=nullptr;
    std::vector<std::int16_t> Head,Next;
    std::vector<Row> Rows;

    void Allocate(std::size_t count)
    {
        Count=count;
        Head.assign(Side*Side,-1);
        Rows.reserve(PerParent*Count);
        Next.reserve(PerParent*Count);
    }
    bool Stop(){Failed=true;return false;}
    static int Bin(double x){return int((x+512.)*.125);}
    static double Square(double a){return a*a;}
    static double Snap(double a){return .001*std::round(1000.*a);}
    bool Free(double x,double y,double edge) const
    {
        for (int j=Bin(y)-1;j<=Bin(y)+1;++j)
        for (int i=Bin(x)-1;i<=Bin(x)+1;++i)
        for (int k=Head[j*Side+i];k>=0;k=Next[k])
        {
            const auto& r=Rows[k];
            if (Square(r.Plant.X-x)+Square(r.Plant.Y-y)<=Square(edge+r.Crown+Gap)) return false;
        }
        return true;
    }

    template<bool Interior=false,class Context,class Contact>
    bool Family(const Context& p,const Stem& tree,const Contact& contact)
    {
        const auto& adult=*TreeArt::Find(tree.Form);
        if (adult.Class==TreeArt::Age::Sapling) return true;
        const auto& w=p.Land;
        const int u=int(tree.Id&65535u),v=int((tree.Id>>16)&65535u);
        const auto seed=w.Field.Seed^Coast::Scramble(w.Producer);
        constexpr bool pending=std::is_same_v<Context,FirstShelter>;
        constexpr unsigned salt=pending ? 36410u : Interior ? 33210u : 30630u;
        constexpr unsigned stationCount=Interior ? 64u : Stations;
        const auto draw=[&](unsigned n){return Coast::Unit(seed,u,v,salt+n);};
        const double bearing=6.283185307*draw(0),vigor=draw(1);
        const auto cell=std::uint64_t(v-1)*Cells+unsigned(u-1);
        const auto& maple=*TreeArt::Find(201);
        const auto& birch=*TreeArt::Find(301);
        unsigned planted=0;
        for (unsigned k=0;k<stationCount && planted<PerParent;++k)
        {
            ++Reject.Stations;
            // Independent stations on a broken skirt. A veto does not move
            // any later station or change its identity. Open meadow stays open.
            const unsigned key=8+8*k;
            const double a=bearing+2.39996323*k+.46*(draw(key)-.5);
            const double d=Interior ? 2.37+6.95*draw(key+1) : adult.CrownM*tree.Scale+1.32+4.36*draw(key+1);
            const double x=Snap(tree.X+std::cos(a)*d),y=Snap(tree.Y+std::sin(a)*d);
            if (std::abs(x)>=477. || std::abs(y)>=477.) {++Reject.Terrain;continue;}
            const auto s=w.At(x,y);
            if (!s || !Usable(*s)) return Stop();
            if (s->ChannelM<18. || s->CoastM<8. || s->ElevationM<3. || s->ElevationM>79. ||
                s->Bedrock>.65 || s->Soil<.26 || s->Exposure>.72 || s->Moisture<.155 ||
                s->Moisture>.82 || s->Substrate==Terra::Cover::Strand || s->Substrate==Terra::Cover::Scree)
                {++Reject.Terrain;continue;}
            // Upright saplings require both the profile grade and the
            // smaller centre-to-edge relief limit on every touched triangle.
            const double rise=std::hypot(s->NormalX,s->NormalY)/s->NormalZ;
            if (rise>(Recipe ? .52 : birch.ReliefM/birch.RootM)) {++Reject.Grade;continue;}
            const auto nearTrees=p.Nearby(x,y);
            if (!nearTrees) return Stop();
            constexpr bool layered=!std::is_same_v<Context,Input>;
            const double space=layered ? nearTrees->RootRoom : nearTrees->Room;
            const unsigned shelter=nearTrees->Adults;
            if (space<=(Recipe ? 1. : maple.CrownM*maple.MinScale)+Gap) {++Reject.Canopy;continue;}
            if (shelter<2) {++Reject.Shelter;continue;}
            if (Recipe && !p.OpenFloor(x,y,1.+Gap)) {++Reject.Held;continue;}
            const auto floor=p.Trees.At(w,x,y);
            if (!floor) return Stop();
            Choice choice;
            if (Recipe)
            {
                const auto candidate=Recipe(w,*s,tree,*floor,shelter,x,y,draw(key+2),draw(key+3));
                if (!candidate) return Stop();
                if (!candidate->Code) {++Reject.Ecology;continue;}
                choice=*candidate;
            }
            else
            {
                const auto h=Regional::Describe(w.Field,x,y,Regional::FromValley(*s),s->ElevationM,floor->Shade);
                if (!h.Ground.Valid()) return Stop();
                const auto source=Mosaic::Succession(w.Field,int(std::floor(x/3.)),int(std::floor(y/3.)),
                                                     x,y,h.Ground.Patch);
                const double pocket=w.Field.Noise(x,y,13.,seed^30639u);
                const double supply=Unit(.59+.21*h.Maturity+.41*pocket+.12*floor->Duff-.34*h.TreeLine);
                const double whip=Regional::Fitness(maple,h,source)*(tree.Form/100==2 ? 1.8 : 1.);
                const double twig=Regional::Fitness(birch,h,source)*(tree.Form/100==3 ? 1.5 : 1.);
                if (draw(key+2)>=supply*Unit(2.*(whip+twig))) {++Reject.Ecology;continue;}
                const auto& a0=draw(key+3)*(whip+twig)<whip ? maple : birch;
                if (a0.Intent!=TreeArt::Collision::Decorative || a0.Class!=TreeArt::Age::Sapling) return Stop();
                choice={a0.Code,a0.MinScale,a0.MaxScale,a0.RootM,a0.CrownM,a0.MaxGrade,a0.ReliefM,0.};
            }
            const auto& form=choice;
            double size=Snap(form.MinScale+(form.MaxScale-form.MinScale)*(.62*draw(key+4)+.38*vigor));
            // Only this fresh selector has a new contract. A fractional
            // ceiling can lie between two representable pose thousandths.
            if constexpr (pending) if (size>form.MaxScale)
                size=Snap(.001*std::floor(1000.*form.MaxScale));
            const double root=size*form.RootM,crown=size*form.RadiusM,edge=crown+Gap;
            if (!(size>=form.MinScale && size<=form.MaxScale && edge<2.05 && crown>=1. && root>0. &&
                  root<=crown && form.Grade>0. && form.Grade<=.54 && form.ReliefM>0.)) return Stop();
            if (space<=edge) {++Reject.Canopy;continue;}
            const double limit=std::min(form.Grade,form.ReliefM/form.RootM);
            if (form.LimbM>0.)
            {
                // A strict upper bound on total uphill rise under every
                // swept limb including cross-triangle and tile transitions.
                const double grade=Belt::Grade(w,x,y,crown);
                if (grade>limit || grade*form.RadiusM+.02>form.LimbM) {++Reject.Grade;continue;}
            }
            else if (Belt::Grade(w,x,y,root)>limit) {++Reject.Grade;continue;}
            if (!p.OpenFloor(x,y,edge)) {++Reject.Held;continue;}
            if (!Free(x,y,edge)) {++Reject.Sibling;continue;}
            // The additional release pass has a separate cell domain.
            constexpr auto domain=pending ? 0xc3000000ull : Interior ? 0xc2000000ull : 0xc1000000ull;
            const auto id=(tree.Id&0xffffffff00000000ull)|domain|(cell<<6)|k;
            const Row row{{id,form.Code,x,y,s->ElevationM,size,360.*draw(key+5)},tree.Id,root,crown};
            if constexpr (layered)
            {
                if (nearTrees->Room<=edge)
                {
                    const auto ok=p.Separated(row,edge);
                    if (!ok) return Stop();
                    if (!*ok) {++Reject.Canopy;continue;}
                }
            }
            const auto right=contact(row,edge);
            if (right==Right::Closed) {++Reject.Closed;continue;}
            if (right!=Right::Open) return Stop();
            auto& first=Head[Bin(y)*Side+Bin(x)];
            Next.push_back(first);
            first=std::int16_t(Rows.size());
            Rows.push_back(row);
            ++planted;
        }
        return true;
    }

public:
    bool Begin(const Input& p,Select recipe=nullptr)
    {
        if (Failed || Source || !Belt::Control(p.Land) || !p.FloorPlan.Wood ||
            !p.FloorPlan.Resolve(p.Trees,p.Land,p.Token,p.Prior,p.Shrubs,p.Young,p.Beds)) return Stop();
        Recipe=recipe;
        Source=&p.FloorPlan;
        Token=p.Token;
        Allocate(p.Trees.Count());
        return true;
    }
    bool Current(const Input& p) const
    {
        return !Failed && Source==&p.FloorPlan && Token==p.Token && Count==p.Trees.Count() &&
               p.FloorPlan.Ready() && p.FloorPlan.Current(p.Trees,p.Land,Token,p.Prior,p.Shrubs,p.Young,p.Beds);
    }
    bool Ready() const {return !Failed && Source && Cursor==Count;}
    template<class Contact>
    bool Step(const Input& p,const Contact& contact,unsigned budget)
    {
        if (!budget || !Current(p)) return Stop();
        for (;budget && Cursor<Count;--budget,++Cursor)
        {
            const auto tree=p.Trees.Parent(Cursor);
            if (!tree || !Family(p,*tree,contact)) return Stop();
        }
        return true;
    }
    std::optional<std::span<const Row>> Resolve(const Input& p) const
    {
        if (!Ready() || !Current(p)) return {};
        return std::span<const Row>(Rows);
    }
    const Counts& Stats() const {return Reject;}
    std::size_t Bytes() const
    {
        return sizeof(*this)+(Head.capacity()+Next.capacity())*sizeof(std::int16_t)+Rows.capacity()*sizeof(Row);
    }
};
}
