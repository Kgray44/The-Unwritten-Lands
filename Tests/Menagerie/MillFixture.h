#pragma once

#include "Menagerie/Meeting.h"
#include <cstdio>
#include <cstdlib>

#define CHECK_MN(Expr) do { if (!(Expr)) { std::fprintf(stderr,"%s:%d failed %s\n",__FILE__,__LINE__,#Expr); std::exit(1); } } while (false)

namespace MillFixture
{
using namespace Menagerie;
constexpr Home Mill{{42,42,42,42},300,500,731};
constexpr Guid First{7,18,22,90},Second{7,18,22,91},Hand{3,4,5,6};
inline Visitor Guest(Guid Who,Key Visit=1,XY Feet={2,0})
{
    return {Feet,0.,3.,3,Who,Visit,true,0,{},false,true};
}

struct Yard
{
    // Local survey fixture. Fire and chair envelopes from HomeRules.
    std::array<Box,2> Furniture{{{400,0,58,58,1,0},{510,160,27,27,1,0}}};
    Room Layout{1,{-175,0,135,HomePhysics::DoorHalf,1,0},Furniture,
        {{{XY{0,1.85},XY{4,1.85},XY{2,3.2}},{XY{0,-1.85},XY{4,-1.85},XY{2,-3.2}}}},true,false};
    Residents Memory=FirstMeeting(Mill);
    Meeting Site{Memory};
    Window W{Mill,1,true,true};
    int Calls{},Peak{},Steps{},Changes[2]{};
    bool Available=true;
    double Now{};
    Wilds::Support operator()(XY A,XY B,double Body,Key Revision)
    {
        ++Calls;
        CHECK_MN(Body==Radius && Revision==Layout.Revision);
        return {Available,Length(A-B)<8. && std::abs(B.Y)<4.5 && B.X>-2. && B.X<6.,0.,0.};
    }
    const Dog& Pet(int I) const
    {
        auto* Found=Site.Find(Memory.Dogs[I].Id);
        CHECK_MN(Found);
        return *Found;
    }
    void Wake(std::span<const Visitor> People={})
    {
        CHECK_MN(Site.Enter(W,Now,Layout,People,*this)==Admission::Entered);
    }
    void Step(int Count,std::span<const Visitor> People={},double Dt=.05)
    {
        for (int J=0; J<Count; ++J)
        {
            const Dog Old[]={Pet(0),Pet(1)};
            Now+=Dt;
            CHECK_MN(Site.Advance(W,Now,Layout,People,*this)==Update::Advanced);
            ++Steps;
            for (int I=0; I<2; ++I)
            {
                const auto& D=Pet(I);
                Peak=std::max(Peak,D.Queries);
                Changes[I]+=Old[I].Action!=D.Action;
                CHECK_MN(Fits(Layout,Old[I].Feet,D.Feet));
                CHECK_MN(Length(D.Feet-Old[I].Feet)<=1.56*Dt);
                CHECK_MN(std::abs(D.Cues.ForeWeight-Old[I].Cues.ForeWeight)<=2.01*Dt);
                CHECK_MN(std::abs(D.Cues.Ear-Old[I].Cues.Ear)<=4.01*Dt);
                CHECK_MN(std::abs(D.Cues.GazeYaw-D.Yaw)<=.88001);
                CHECK_MN(!D.Asking || (D.Contact==Guid{} && D.Action==Intent::Approach));
            }
            CHECK_MN(Length(Pet(0).Feet-Pet(1).Feet)>=Radius*2.);
        }
    }
    void Trace(const char* Label) const
    {
        constexpr const char* Names[]={"rest","observe","approach","play","retreat"};
        for (int I=0; I<2; ++I)
        {
            const auto& D=Pet(I);
            const auto& C=D.Cues;
            const auto& O=D.Options;
            std::printf("PROXY %s %.2fs %c %-8s pos=%+.2f,%+.2f score[R,O,A,P]=%.2f,%.2f,%.2f,%.2f "
                        "ear=%+.2f gaze=%+.2f chest=%+.2f weight=%+.2f down=%.2f bow=%.2f "
                        "ask=%d contact=%d blocked=%d known=%d/%d\n",
                        Label,Now,'A'+I,Names[int(D.Action)],D.Feet.X,D.Feet.Y,O.Rest,O.Observe,O.Approach,O.Play,
                        C.Ear,C.GazeYaw,C.Chest,C.ForeWeight,C.Down,C.Bow,int(D.Asking),int(D.Contact!=Guid{}),
                        int(D.Blocked),Memory.Dogs[I].Knows(First),Memory.Dogs[I].Knows(Second));
        }
    }
};

inline void Evening(Yard& Y)
{
    auto P=std::array{Guest(First)};
    Y.Wake(P);
    Y.Step(10,P); Y.Trace("door");
    CHECK_MN(!Y.Pet(0).Asking && !Y.Pet(1).Asking && Y.Pet(0).Cues.Ear>.5);
    Y.Step(30,P); Y.Trace("door");
    CHECK_MN(Y.Pet(0).Action==Intent::Approach && Y.Pet(1).Action==Intent::Observe);
    Y.Step(90,P); Y.Trace("door");
    CHECK_MN(Y.Pet(0).Asking && !Y.Pet(1).Asking && Y.Pet(1).Action==Intent::Observe);
    CHECK_MN(Y.Changes[0]<=2 && Y.Changes[1]<=1);
    for (const auto& D : Y.Memory.Dogs) CHECK_MN(D.Knows(First)==1 && D.Knows(Second)==0);
    Y.Step(230); Y.Trace("fire");
    for (int I=0; I<2; ++I)
    {
        CHECK_MN(Y.Memory.Dogs[I].Favorite==Place::Hearth);
        CHECK_MN(Length(Y.Pet(I).Feet-Y.Layout.Spots[I][1])<.03);
    }
}

inline void Morning(Yard& Y)
{
    const auto Original=Y.Memory;
    Y.Now=604818.;
    const auto P=std::array{Guest(First,2)};
    Y.Wake(P);
    CHECK_MN(Original==Y.Memory);
    for (int I=0; I<2; ++I)
    {
        CHECK_MN(Y.Pet(I).Contact==Guid{} && !Y.Pet(I).Asking);
        CHECK_MN(Y.Memory.Dogs[I].Knows(First)==1 && !Y.Memory.Dogs[I].Knows(Second));
        CHECK_MN(Y.Pet(I).Bed==Place::Hearth);
    }
    Y.Step(40,P); Y.Trace("week");
    CHECK_MN(Y.Pet(0).Action==Intent::Approach && Y.Pet(1).Action==Intent::Approach);
    Y.Step(95,P); Y.Trace("week");
    CHECK_MN(Y.Memory.Dogs[1].Knows(First)==2 && !Y.Memory.Dogs[1].Knows(Second));
    CHECK_MN(Length(Y.Pet(1).Feet-P[0].Feet)>Length(Y.Pet(0).Feet-P[0].Feet)+.1);
    CHECK_MN(Y.Site.Leave(Y.W));
    ++Y.W.Sequence;
    const auto Other=std::array{Guest(Second,2)};
    Y.Wake(Other);
    Y.Step(130,Other); Y.Trace("guest");
    CHECK_MN(Y.Pet(0).Action==Intent::Approach && Y.Pet(1).Action==Intent::Observe);
    for (const auto& D : Y.Memory.Dogs) CHECK_MN(D.Knows(First)==2 && D.Knows(Second)==1);
}
}
