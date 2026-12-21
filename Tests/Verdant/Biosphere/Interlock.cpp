// Detached 4 m competition only. Run with assertions, one world per invocation.
// The historical course and stone mask cannot certify a live actor or upload.
#include "WoodlandFixture.h"
#include "Verdant/Biosphere/Interlock.h"
#include "Landscape/OpeningClaims.h"
#include <bit>
#include <cassert>
#include <memory>
#include <string_view>

using Plan=W::Interlock;
namespace C=W::CrownContest;
using Rule=C::Rule;
using Kind=C::Meeting;
namespace O=Living::OpeningClaims;
static_assert(Plan::Cells==94864);

static void Pairs()
{
    const auto test=[](const Plan::Row& a,const Plan::Row& b,Kind expected,bool axes){
        const auto x=C::Measure(a),y=C::Measure(b);
        assert(x && y);
        assert(C::Compare(a.Tree,*x,b.Tree,*y,axes)==expected);
        assert(C::Compare(b.Tree,*y,a.Tree,*x,axes)==expected);
    };
    Plan::Row maple{{876177391808ull,202,116.57993157224655,-286.01821043634413,9.8811150824039053,
        .96589905664349385,227.67714500427246},{.14921197464422797,.54382919377253924},false,true};
    Plan::Row fir{{876177260736ull,101,115.2827852394104,-292.19314976959225,7.1981283229866087,
        .96817101285842999,38.623509407043457},{.12942964238649829,.6248198056685782},false,true};
    test(maple,fir,Kind::Vertical,false);
    Plan::Row reach{{876187025528ull,203,-105.35871179685593,167.38365157413483,60.194246293976995,
        1.0380054402021963,167.54309177398682},{.45377080773223943,.86416289998106854},false,true};
    Plan::Row spruce{{876186959994ull,101,-100.01978466606141,164.66378065843583,58.130124630648616,
        .98639388637542724,296.87094926834106},{.3939514897597165,1.},false,true};
    test(reach,spruce,Kind::Directional,true);
    assert(C::Measure(reach)->Mesh=="SM_Scaffold_Reach");
    Plan::Row a{{876183945340ull,302,-93.827408031845096,22.974519430446627,36.585178614116195,
        .97171467880185192,96.612696647644043},{.32520523848879845,.52719130790127644},false,false};
    Plan::Row b{{876183879804ull,302,-93.82352900381089,18.655569496345521,36.407323476354122,
        .96432753612162236,356.28142833709717},{.36156505745725098,.58773614223593629},false,false};
    test(a,b,Kind::Foliage,true);
    assert(!C::Allows(Rule::Oriented,Kind::Foliage) && C::Allows(Rule::Distal,Kind::Foliage));
    a.Tree.X=b.Tree.X;a.Tree.Y=b.Tree.Y+2.;
    test(a,b,Kind::Proxy,true);
    a.Tree.Y=b.Tree.Y+2.30;
    test(a,b,Kind::Root,true);
    a.Tree.Form=204;
    assert(!C::Measure(a));
    for (Rule r:{Rule::Catalogue,Rule::Display,Rule::Layered,Rule::Tips,Rule::Oriented,Rule::Distal})
        for (Kind m:{Kind::Proxy,Kind::Root,Kind::Spacing,Kind::Protected}) assert(!C::Allows(r,m));
}

// Captured before either arm starts. Keep the original root rectangles
// in Interlock::Route too. The additional full-height opening and the
// round ends of the approaches are deliberately conservative controls.
struct Holdings
{
    std::array<O::Segment,23> Segments{};
    std::uint64_t Token=14695981039346656037ull;
    Holdings(const W::World& w,const WoodlandFixture& prior)
    {
        unsigned count=0;
        Segments[count++]={O::Kind::Opening,{0.,0.,0.},{0.,0.,0.},6.71};
        const auto approach=[&](double a,double end,double y,double radius){
            for (;a<end;a+=4.)
            {
                const double b=std::min(end,a+4.);
                // Includes both caps, full width, and both placement pads.
                const auto patch=Terra::Woodland::CrownFootprint(w,(a+b)*.5,y,
                    (b-a)*.5+radius+O::Guard);
                assert(patch && count<Segments.size());
                const double ceiling=patch->Z+patch->Above+2.35;
                Segments[count++]={O::Kind::Approach,{a,y,ceiling},{b,y,ceiling},radius};
            }
        };
        approach(0.,68.,0.,3.55);
        approach(43.,61.,3.5,3.50);
        assert(count==Segments.size());
        const auto fold=[&](std::uint64_t n){Token=(Token^n)*1099511628211ull;};
        fold(w.Field.Seed);fold(w.Producer);fold(w.Digest);
        fold(prior.Masks.size());
        for (const auto& [cell,group]:prior.Masks)
        {
            fold(std::uint32_t(cell.first));fold(std::uint32_t(cell.second));fold(group.size());
            for (const auto& p:group)
                for (double v:{double(p.X),double(p.Y),double(p.R)}) fold(std::bit_cast<std::uint64_t>(v));
        }
        fold(count);
        for (const auto& s:Segments)
        {
            fold(unsigned(s.Use));
            for (double v:{s.A.X,s.A.Y,s.A.CeilingM,s.B.X,s.B.Y,s.B.CeilingM,s.RadiusM})
                fold(std::bit_cast<std::uint64_t>(v));
        }
        assert(Token);
    }
};

struct Archive
{
    const WoodlandFixture& Prior;
    const O::Deck& Deck;
    Plan::Ticket Key;
    std::uint64_t RejectAt{};
    mutable unsigned PriorDenied{},DeckDenied{},Registered{},Packed{};
    bool Current(const Plan::Ticket& k,const W::World& w) const
    {
        return Key==k && Deck.Current(k,w);
    }
    Plan::Sample Check(const Plan::Ticket& k,const W::World& w,const Plan::Winner& a,Plan::Phase phase) const
    {
        assert(Current(k,w));
        const auto& p=a.Plant.Tree;
        const bool ok=Prior.Clear(p.X,p.Y,a.Shape.Root+Plan::Pad+.000001);
        // Exercise both callbacks on each entry. Synthetic errors only.
        // The last packed row must revoke the entire detached population.
        const double error=phase==Plan::Phase::Packed ? (p.Id==RejectAt ? .002001 : .001) : 0.;
        const Plan::Sample prior{ok ? Plan::Answer::Clear : Plan::Answer::Blocked,error};
        const auto result=Deck.Screen(k,w,a,phase,prior);
        if (phase==Plan::Phase::Offer)
        {
            PriorDenied+=!ok;
            DeckDenied+=ok && result.Result==Plan::Answer::Blocked;
        }
        if (phase==Plan::Phase::Registered) ++Registered;
        if (phase==Plan::Phase::Packed) ++Packed;
        return result;
    }
};

static void Run(const W::World& w,const WoodlandFixture& fixture,const Holdings& claims,Rule rule)
{
    const Plan::Ticket key{rule,w.Field.Seed,w.Producer,w.Digest,std::uint64_t(rule),claims.Token,10301};
    O::Deck deck;
    assert(!deck.Bind(key,w,key.Claims^1ull,23,claims.Segments));
    assert(!deck.Bind(key,w,key.Claims,22,claims.Segments));
    assert(deck.Bind(key,w,claims.Token,23,claims.Segments));
    Archive host{fixture,deck,key};
    auto other=key;
    other.Policy=rule==Rule::Catalogue ? Rule::Oriented : Rule::Catalogue;
    assert(!deck.Current(other,w));
    other=key;++other.Generation;
    assert(!deck.Current(other,w));
    Plan plan;
    assert(plan.Begin(key,w,host));
    auto stale=key;++stale.Claims;
    while (!plan.Stage(key,w,host)) assert(plan.Step(key,w,137,host));
    assert(!plan.Stage(stale,w,host));
    W::Canopy canopy;
    assert(plan.Freeze(key,w,host,canopy));
    const auto rows=plan.Stage(key,w,host);
    const auto& t=plan.Stats();
    assert(rows && rows->size()==t.Adults+t.Young && t.Sites==Plan::Cells && !t.Overflow);
    assert(t.Sites==t.Unsuitable+t.Open+t.Lane+t.Support+t.Masks+t.Seedless+t.Proxy+t.Root+
        t.Spacing+t.Structure+t.Slot+t.Height+t.Direction+t.Tips+t.Adults+t.Young);
    std::uint64_t last=0;
    for (const auto& q:*rows)
    {
        const auto& p=q.Plant.Tree;
        assert(p.Id>last && q.Plant.Original==false);
        last=p.Id;
        if (!q.Source){assert(q.Shape.Body);continue;}
        const auto at=std::lower_bound(rows->begin(),rows->end(),q.Source,
            [](const Plan::Winner& b,std::uint64_t id){return b.Plant.Tree.Id<id;});
        assert(at!=rows->end() && at->Shape.Body && at->Plant.Tree.Id==q.Source);
        const auto& a=at->Plant.Tree;
        assert(!q.Shape.Body && a.Form/100==p.Form/100 && std::hypot(p.X-a.X,p.Y-a.Y)<Plan::SeedM);
    }
    assert(host.PriorDenied+host.DeckDenied==t.Masks && !t.LeafPairs && !t.AdultLeaf && last);
    assert(rule!=Rule::Catalogue || !(t.SlotPairs+t.VerticalPairs+t.DirectionalPairs));
    host.RejectAt=last;
    const auto total=unsigned(rows->size());
    std::printf("INTERLOCK terrain=%08x rule=%llx parents=%016llx adults=%u young=%u slope=%u "
        "site=%u open=%u lane=%u support=%u prior=%u seedless=%u proxy=%u root=%u spacing=%u "
        "structure=%u slot=%u height=%u direction=%u tips=%u pairs=%u/%u/%u/%u physical=%u/%u/%u "
        "masks=%u deck=%u claims=%016llx generation=%016llx art=%llu sites=%u\n",
        w.Digest,(unsigned long long)rule,(unsigned long long)canopy.Snapshot(),t.Adults,t.Young,t.Slopes,
        t.Unsuitable,t.Open,t.Lane,t.Support,t.Masks,t.Seedless,t.Proxy,t.Root,t.Spacing,
        t.Structure,t.Slot,t.Height,t.Direction,t.Tips,t.SlotPairs,t.VerticalPairs,t.DirectionalPairs,
        t.LeafPairs,t.AdultVertical,t.AdultDirectional,t.AdultLeaf,host.PriorDenied,host.DeckDenied,
        (unsigned long long)key.Claims,(unsigned long long)key.Generation,(unsigned long long)key.Art,t.Sites);
#if defined(V3_INTERLOCK_ROWS)
    // The Canopy snapshot omits growth, source, slope and display. Bind
    // those to this exact comparison separately without changing Freeze.
    std::uint64_t display=canopy.Snapshot()^key.Claims^key.Generation;
    const auto fold=[&](std::uint64_t n){display=(display^n)*1099511628211ull;};
    // Use a private stdout receipt on Core's existing detached run. One
    // row per final proposal, never a game grant or a placement input.
    for (const auto& q:*rows)
    {
        const auto& a=q.Plant;
        const auto& p=a.Tree;
        fold(p.Id);fold(q.Source);fold(a.Slope);
        fold(std::bit_cast<std::uint64_t>(double(a.Growth.Exposure)));
        fold(std::bit_cast<std::uint64_t>(double(a.Growth.Maturity)));
        fold(q.Shape.Mesh.size());
        for (unsigned char c:q.Shape.Mesh) fold(c);
        std::printf("IROW %08x %llx %016llx %llu %u %.17g %.17g %.17g %.17g %.17g %.17g %.17g "
            "%u %llu %.*s\n",w.Digest,(unsigned long long)rule,(unsigned long long)canopy.Snapshot(),
            (unsigned long long)p.Id,p.Form,p.X,p.Y,p.Z,p.Scale,p.Yaw,a.Growth.Exposure,a.Growth.Maturity,
            unsigned(a.Slope),(unsigned long long)q.Source,int(q.Shape.Mesh.size()),q.Shape.Mesh.data());
    }
#endif
    assert(!plan.Inspect(key,w,host,canopy,Plan::MaxRows));
    assert(host.Registered==total && host.Packed==total);
    assert(!plan.Stage(key,w,host) && !plan.Ready(key,w,host,canopy));
#if defined(V3_INTERLOCK_ROWS)
    std::printf("IEND %08x %llx %016llx packed_rejected %u %u %016llx\n",w.Digest,(unsigned long long)rule,
        (unsigned long long)canopy.Snapshot(),host.Registered,host.Packed,(unsigned long long)display);
#endif
}

int main(int argc,char** argv)
{
    Pairs();
    if (argc==1) return 0;
    namespace J=Verdant::CoveSelection;
    const std::string_view mode=argv[1];
    assert(argc==2 && (mode=="wildwood" || mode=="ridge"));
    const auto w=J::ForestFor({204,512.,84.},mode=="wildwood" ? J::Wildwood.Digest : J::Ridge.Digest);
    const auto fixture=std::make_unique<WoodlandFixture>(w);
    const Holdings claims(w,*fixture);
    for (const auto rule:{Rule::Catalogue,Rule::Oriented}) Run(w,*fixture,claims,rule);
}
