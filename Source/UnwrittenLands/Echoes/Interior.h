#pragma once
#include "Reach.h"
#include "Drive.h"

namespace Echoes
{
// Labelled kit for the site owner. Metres relative to the surveyed floor.
// Homestead supplies the real datum, posts and any accepted beam. This kit
// does not emit substitutes for those pieces or infer shelter from the roof.
enum class Finish { Fieldstone, Lichen, Splash, EndGrain, Split, Oak, Iron, Paper };
struct Module
{
    Trace Part;
    Finish Skin;
    Point Centre, Size;
    bool Solid;
};
struct Room
{
    std::vector<Module> Pieces;
    Point Axle{}, Gate{}, Coupling{};
    bool Sleeve=false;
};

inline Room Interior(const Site& S,const Visit& Changes)
{
    Room Out;
    const auto Local=[&](Point P){return Point{P.X-S.Floor.X,P.Y-S.Floor.Y,P.Z-S.Floor.Z};};
    const auto Box=[&](Trace Id,Finish Skin,Point Centre,Point Size,bool Solid=true)
    {
        Out.Pieces.push_back({Id,Skin,Centre,Size,Solid});
    };
    const auto Pave=[&](const auto& Line)
    {
        unsigned I=0;
        for (auto P : Line)
        {
            ++I;
            if (I%7==0) continue;
            auto A=Local(P);
            A.Z-=.045;
            A.X+=I%2 ? -.11 : .11;
            Box(Trace::Paving,I%4 ? Finish::Fieldstone : Finish::Lichen,A,{.72,.36,.12},false);
        }
    };
    Pave(S.Approach); Pave(S.Path);

    // Running bond, incomplete upper courses and a darker splash line.
    // Each wall's collision is a single envelope. Leave the door, sill gap
    // and the upstream opening physically clear.
    const auto Wall=[&](Trace Id,Point Base,double Length,int Rows,bool AlongX,bool Damp)
    {
        const auto Size=[&](double L,double H){return AlongX ? Point{L,.24,H} : Point{.24,L,H};};
        auto C=Base; C.Z+=.115*Rows;
        Box(Id,Finish::Fieldstone,C,Size(Length,.23*Rows));
        for (int J=0;J<Rows;++J)
        {
            double Used=0.;
            for (int I=0;Length-Used>.01;++I)
            {
                const auto Mark=S.ReachId+J*17+I*3+unsigned(Id);
                const double W=std::min(Length-Used,I==0 && J%2 ? .29 : .52+.04*double(Mark%4));
                if (W>.06)
                {
                    auto P=Base;
                    (AlongX ? P.X : P.Y)+=Used+.5*(W-Length);
                    P.Z+=(J+.5)*.23;
                    auto Stone=Size(W-.014,.217);
                    (AlongX ? Stone.Y : Stone.X)+=.023+.004*double(Mark%3);
                    Box(Id,Damp && J<2 ? Finish::Splash : Mark%5 ? Finish::Fieldstone : Finish::Lichen,
                        P,Stone,false);
                }
                Used+=W;
            }
        }
    };
    // West door 1.52 m wide with a 2.19 m lintel. East window frames
    // the wheel. Bearings flank a gap on the same axis as the shaft.
    for (double Side : {-1.,1.})
    {
        Wall(Trace::Wall,{-1.68,Side*1.18,0.},.84,10,false,false);
        Wall(Trace::Wall,{1.68,Side*1.12,0.},.80,8,false,true);
        Box(Trace::Timber,Finish::Split,{-1.68,Side*1.49,2.45},{.2,.2,.3});
        Box(Trace::Bearing,Finish::Oak,{1.71,Side*1.56,2.51},{.16,.12,.10});
    }
    Box(Trace::Timber,Finish::EndGrain,{-1.68,0.,2.27},{.24,2.42,.16});
    Wall(Trace::Wall,{0.,-1.68,0.},3.12,9,true,false);
    Wall(Trace::SecondSpan,{-1.22,1.68,0.},.68,4,true,true);
    Wall(Trace::SecondSpan,{1.26,1.68,0.},.60,2,true,true);
    Box(Trace::Timber,Finish::Split,{1.28,1.68,.53},{.74,.17,.14});
    // Surviving lean-to above the bench. Different losses on the dry end.
    const int Boards=6+int(S.ReachId%3);
    for (int I=0;I<Boards;++I)
        Box(Trace::Roof,I%3 ? Finish::Oak : Finish::Split,{0.,-1.76+.17*I,2.72},{3.84,.164,.08},false);
    for (double X : {-1.54,1.54})
        Box(Trace::Timber,Finish::Oak,{X,-1.16,2.60},{.12,1.48,.16});
    Box(Trace::Saw,Finish::EndGrain,{-.24,-1.22,.43},{1.62,.56,.86});
    Box(Trace::Page,Finish::Paper,{-.72,-1.22,.867},{.21,.3,.014},false);
    Box(Trace::Stones,Finish::Fieldstone,{.97,-1.06,.22},{.88,.88,.44});
    Out.Axle=Local(S.Wheel);
    Box(Trace::Gear,Finish::Iron,{.46,0.,Out.Axle.Z},{.2,.70,.70});
    Out.Coupling={1.06,0.,Out.Axle.Z};
    Out.Gate={Out.Axle.X,1.87,Out.Axle.Z-.59};
    Out.Sleeve=Changes.Coupling.State==Origin::Installed;
    Box(Trace::Bearing,Finish::Splash,{1.72,0.,(Out.Axle.Z-.11)*.5},{.4,.52,Out.Axle.Z-.11});
    Box(Trace::Shaft,Finish::Oak,{(1.21+Out.Axle.X)*.5,0.,Out.Axle.Z},{Out.Axle.X-1.21,.17,.17});
    Box(Trace::Shaft,Finish::Oak,{.72,0.,Out.Axle.Z},{.38,.17,.17});
    if (Out.Sleeve) Box(Trace::Coupling,Finish::Iron,Out.Coupling,{.38,.24,.24});
    // Bridge stubs direct attention to the safe bank, never span the channel.
    const auto Abut=Local(S.Abutment),Cut=Local(S.Cut);
    Wall(Trace::Parapet,{Abut.X,Abut.Y,Abut.Z-.48},2.32,5,true,true);
    Box(Trace::Bridge,Finish::Split,{1.73,Abut.Y,Abut.Z+.73},{1.28,.46,.12});
    Box(Trace::SideCut,Finish::Splash,{Cut.X,Cut.Y,Cut.Z-.14},{.84,1.25,.34});
    for (int I=0;I<4;++I)
        Box(Trace::SideCut,Finish::Split,{Cut.X-.26+.17*I,Cut.Y,Cut.Z+.09},{.14,1.12,.13});
    // Detached uphill cottage. Keep a through-door on the trail side.
    auto C=Local(S.Cottage);
    Box(Trace::Cottage,Finish::Fieldstone,{C.X,C.Y,C.Z-.37},{3.18,3.18,.74});
    for (unsigned Step=1;Step<=S.Risers;++Step)
        Box(Trace::Cottage,Finish::Fieldstone,{C.X+1.455+Step*.27,C.Y,C.Z-.32-Step*.16},{.27,1.32,.64});
    Wall(Trace::Cottage,{C.X-1.45,C.Y,C.Z},3.,8,false,false);
    for (double Side : {-1.,1.})
    {
        Wall(Trace::Cottage,{C.X,C.Y+1.4*Side,C.Z},2.64,Side<0 ? 6 : 3,true,false);
        Wall(Trace::Cottage,{C.X+1.43,C.Y+1.06*Side,C.Z},.72,4,false,false);
    }
    Box(Trace::Chimney,Finish::Lichen,{C.X-1.,C.Y-.94,C.Z+1.65},{.55,.55,3.3});
    return Out;
}

// Testable focus points for the owner's sightline sweep. An empty slot
// remains inspectable without an invisible blocking collider. Do not expose
// the house or route to map consumers through these local points.
struct Mark
{
    Trace Part;
    Point At;
};
inline std::array<Mark,6> Targets(const Room& R)
{
    return {{{Trace::FirstSpan,{1.71,0.,2.60}},
             {Trace::SecondSpan,{1.28,1.68,.53}},
             {Trace::Coupling,R.Coupling},
             {Trace::Wheel,R.Axle},
             {Trace::Gate,R.Gate},
             {Trace::Page,{-.72,-1.22,.88}}}};
}

// Remappable field-use intent. The normal input owner keeps the camera,
// ray pick and focus. No automatic claim, confirm on hover or local grant.
enum class Gesture { Inspect, Confirm, Back, FocusLost };
enum class Request { Pass, Inspect, Isolate, OfferCoupling, Build, ReadPage, Gate, Cancel };
struct Focus
{
    Key Target=0, Revision=0;
    Trace Part{};
    bool Reachable=false, Unobscured=false;
    bool operator==(const Focus&) const = default;
};
struct Inspection
{
    Focus Held{};
    Request Route(Gesture G,const Focus& Live,const Visit& V,Isolation Safe)
    {
        if (G==Gesture::Back || G==Gesture::FocusLost || !Live.Target || !Live.Revision ||
            !Live.Reachable || !Live.Unobscured || !Original(Live.Part))
        {
            const bool Was=Held.Target!=0;
            Held={};
            return Was ? Request::Cancel : Request::Pass;
        }
        if (G==Gesture::Inspect) { Held=Live; return Request::Inspect; }
        if (!Held.Target) return Request::Pass;
        const bool Same=Held==Live;
        Held={};
        if (!Same) return Request::Cancel;
        switch (Live.Part)
        {
        case Trace::FirstSpan: return V.Beam.State==Origin::Installed ? Request::Inspect : Request::Build;
        case Trace::Coupling:
            if (V.Coupling.State==Origin::Installed) return Request::Inspect;
            return CanPropose(V,Safe) ? Request::OfferCoupling : Request::Isolate;
        case Trace::Page: return Request::ReadPage;
        case Trace::Gate: return Request::Gate;
        default: return Request::Inspect;
        }
    }
};
}
