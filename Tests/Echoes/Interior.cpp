#include "Echoes/Interior.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <set>

using namespace Echoes;

// Horizontal footprint swept at standing height over a surveyed floor.
// Native movement, roof contact, camera, step-up and collision still need PIE.
static bool Clear(const Room& R,Point Foot)
{
    for (const auto& M : R.Pieces)
    {
        const auto& P=M.Centre;
        if (!M.Solid || P.Z+.5*M.Size.Z<=Foot.Z+.01 || P.Z-.5*M.Size.Z>=Foot.Z+1.96) continue;
        const auto X=std::max(0.,std::abs(P.X-Foot.X)-M.Size.X*.5);
        const auto Y=std::max(0.,std::abs(P.Y-Foot.Y)-M.Size.Y*.5);
        if (std::hypot(X,Y)<.42) return false;
    }
    return true;
}

static void Inspect()
{
    Inspection View;
    Focus Target{501,4,Trace::FirstSpan,true,true};
    const Isolation Off{true,true,true,true};
    assert(View.Route(Gesture::Confirm,Target,{},Off)==Request::Pass);
    assert(View.Route(Gesture::Inspect,Target,{},Off)==Request::Inspect);
    assert(View.Route(Gesture::Back,Target,{},Off)==Request::Cancel);
    View.Route(Gesture::Inspect,Target,{},Off);
    ++Target.Revision;
    assert(View.Route(Gesture::Confirm,Target,{},Off)==Request::Cancel);
    for (auto Stop : {Gesture::FocusLost,Gesture::Back})
    {
        View.Route(Gesture::Inspect,Target,{},Off);
        assert(View.Route(Stop,Target,{},Off)==Request::Cancel && !View.Held.Target);
    }
    auto Use=[&](Trace Part,Isolation State)
    {
        Target.Part=Part;
        View.Route(Gesture::Inspect,Target,{},State);
        return View.Route(Gesture::Confirm,Target,{},State);
    };
    assert(Use(Trace::FirstSpan,Off)==Request::Build);
    assert(Use(Trace::SecondSpan,Off)==Request::Inspect);
    assert(Use(Trace::Coupling,{})==Request::Isolate);
    assert(Use(Trace::Coupling,Off)==Request::OfferCoupling);
    assert(Use(Trace::Gate,Off)==Request::Gate);
    assert(Use(Trace::Page,Off)==Request::ReadPage);
    Target.Unobscured=false;
    assert(Use(Trace::Coupling,Off)==Request::Pass);
}

int main()
{
    Inspect();
    const Reach R{17,0.,0.,60,61,true};
    const std::array Candidates{R};
    const auto Surface=[](double X,double)
    {
        const bool Wet=X>=3.;
        return Ground{Wet ? -.35 : .45+std::max(0.,-X-4.)*.06,0.,.06,true,Wet,false};
    };
    const auto Surveyed=Select(Region::New,nullptr,Mill,3,7,Candidates,Surface);
    assert(Surveyed);
    Site S=*Surveyed;
    assert(FromBend(S,{-4.,17.,0.},Surface));
    assert(!FromBend(S,{-4.,17.,0.},Surface));
    auto Altered=[](double,double)->Ground{assert(false);return {};};
    assert(Select(Region::Pinned,&S,Mill,9,7,{},Altered)==S);
    assert(!Select(Region::Pinned,&S,Mill,3,8,Candidates,Altered));
    assert(!Select(Region::Pinned,nullptr,Mill,3,7,Candidates,Altered));
    assert(!Select(Region::Absent,nullptr,Mill,3,7,Candidates,Altered));
    assert(!Select(Region::Unknown,nullptr,Mill,3,7,Candidates,Altered));
    assert(!Select(Region::New,&S,Mill,3,7,Candidates,Altered));
    assert(!Select(Region::New,nullptr,Mill,3,7,std::array{R,R},Altered));
    auto Bad=S; Bad.Wheel.Z=std::numeric_limits<double>::quiet_NaN();
    assert(!Select(Region::Pinned,&Bad,Mill,3,7,Candidates,Altered));
    auto Disconnected=R; Disconnected.Connected=false;
    assert(!Survey(Mill,3,7,Disconnected,Altered));
    for (int Fault=0;Fault<7;++Fault)
    {
        const auto No=Survey(Mill,3,7,R,[&](double X,double Y)
        {
            auto G=Surface(X,Y);
            if (Fault==0 && X< -5.) G.Reserved=true;
            if (Fault==1 && X< -3. && Y==0.) G.Wet=true;
            if (Fault==2 && X==0.) G.Grade=.8;
            if (Fault==3 && X==0.) G.Z=std::numeric_limits<double>::quiet_NaN();
            if (Fault==4 && X>3.) G.Wet=false;
            if (Fault==5 && X>3.) G.Stage=std::numeric_limits<double>::infinity();
            if (Fault==6 && X>3. && Y>1.5) G.Reserved=true;
            return G;
        });
        assert(!No);
    }

    std::set<Finish> Palette;
    const auto Quiet=Interior(S,{});
    const auto Restored=Interior(S,{{Origin::Installed,780,100,1004},{Origin::Installed,781,200,2002}});
    assert(!Quiet.Sleeve && Restored.Sleeve && Restored.Pieces.size()==Quiet.Pieces.size()+1);
    for (const auto& M : Quiet.Pieces)
    {
        Palette.insert(M.Skin);
        assert(M.Size.X>0 && M.Size.Y>0 && M.Size.Z>0 && Original(M.Part));
        assert(M.Part!=Trace::FirstSpan && M.Part!=Trace::Coupling);
    }
    assert(Palette.size()>=7);
    for (const auto& Mark : Targets(Quiet)) assert(Original(Mark.Part));
    assert(Echoes::Original(Trace::Bridge)->Built<Echoes::Original(Trace::Page)->Built);
    assert(Echoes::Original(Trace::Bridge)->Last>Echoes::Original(Trace::Page)->Built);
    for (const auto* Layout : {&Quiet,&Restored})
    {
        for (const auto& P : S.Path) assert(Clear(*Layout,{P.X,P.Y,P.Z-S.Floor.Z}));
        for (int I=-35;I<=-3;++I) assert(Clear(*Layout,{I*.1,0.,0.}));
        for (int I=0;I<=23;++I)
            assert(Clear(*Layout,{S.Cottage.X+.1*I,S.Cottage.Y,S.Cottage.Z-S.Floor.Z}));
        assert(!Clear(*Layout,{.46,0.,0.}) && !Clear(*Layout,{-1.68,1.1,0.}));
    }
    std::printf("PASS %zu modules, %zu finishes, two interiors, 37 bypass stations, 7 exclusion controls, focus and pins\n",
                Quiet.Pieces.size(),Palette.size());
}
