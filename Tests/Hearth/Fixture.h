#pragma once

#include "Hearth/Home.h"
#include <cassert>
#include <cstdio>
#include <vector>

// Portable substitute for the missing mill, UObject poses and host calls.
// Measurements follow HomeRules::Bounds. No new item or gameplay authority.
namespace Trial
{
using namespace Hearth;
struct Key
{
    unsigned A{},B{},C{},D{};
    bool IsValid() const { return A || B || C || D; }
    bool operator==(const Key&) const = default;
};
enum class Kind { Door, Chair, Table, Window, Fire };
struct Extents { double X,Y,High; };
inline Extents Bounds(Kind K)
{
    switch (K)
    {
    case Kind::Chair: return {27,27,94};
    case Kind::Table: return {62,40,72};
    case Kind::Fire: return {58,58,52};
    default: return {9,161,260};
    }
}
struct Vec
{
    double X{}, Y{}, Z{};
    Vec operator-(Vec Q) const { return {X-Q.X,Y-Q.Y,Z-Q.Z}; }
    double operator|(Vec Q) const { return X*Q.X+Y*Q.Y+Z*Q.Z; }
    bool Equals(Vec B,double E) const { return std::hypot(X-B.X,Y-B.Y,Z-B.Z)<=E; }
};
struct Rotation
{
    unsigned Turn{};
    Vec Vector() const { const double A=Turn*std::acos(-1.)/12.; return {std::cos(A),std::sin(A),0}; }
    Vec GetForwardVector() const { return Vector(); }
    bool Equals(Rotation B,double) const { return Turn==B.Turn; }
};
struct Pose
{
    Vec At;
    unsigned Turn{};
    Vec GetLocation() const { return At; }
    Rotation GetRotation() const { return {Turn}; }
};
using Type=Kind;
struct Piece
{
    Key Id;
    Type Kind;
    Vec At;
    unsigned Turn{};
    bool Active{};
    Key Builder{101};
    Rotation Facing() const { return {Turn}; }
    Vec Local(Vec Where) const
    {
        const auto F=Facing().Vector(), D=Where-At;
        return {D|F,D.Y*F.X-D.X*F.Y,D.Z};
    }
};

constexpr Links<Key> Mill{{1},{2},{3},{4},{5},{6},{Key{7},Key{8}}};
struct Ledger
{
    Key World{1};
    int Serial=4;
    std::array<Piece,6> Pieces{{
        {{3},Kind::Door,{351,0,0},0,true}, {{4},Kind::Table,{26,0,0}},
        {{5},Kind::Window,{-171,0,0},12}, {{6},Kind::Fire,{160,0,-18}},
        {{7},Kind::Chair,{-84,-75,0},23}, {{8},Kind::Chair,{-84,75,0},1}
    }};
    const Piece* Find(Key Id) const
    {
        for (const auto& P:Pieces) if (P.Id==Id) return &P;
        return nullptr;
    }
};
struct Use
{
    Key Id;
    int Player{}, Action=1;
    Vec StartPosition,StartForward;
    double Start{};
};
struct House
{
    Ledger Saved;
    std::vector<Use> Uses;
    const Ledger& State() const { return Saved; }
    bool CollisionReady() const { return true; }
};
struct WalkerRef
{
    int Player{};
    Vec At,Forward;
    bool IsValid() const { return Player>0; }
    const WalkerRef* operator->() const { return this; }
    Vec GetActorLocation() const { return At; }
    Vec GetActorForwardVector() const { return Forward; }
    bool operator==(const WalkerRef& Other) const { return Player==Other.Player; }
};
struct Target
{
    Key World,Id,Builder;
    WalkerRef Walker;
    int Serial{},Session=1;
    Type Kind=Type::Chair;
    bool Shared{},Active{};
    EHomeVerb Verb=EHomeVerb::Sit;
    EHomeBlock UseBlock=EHomeBlock::None;
    double DistanceCm=120.,SeatStart{};
};
struct Draft
{
    Key World{1},Moving{7},Support{22};
    int Serial=4,Session=2,Walker=1,Socket=0;
    Type Kind=Type::Chair;
    EHomeAlignment Alignment=EHomeAlignment::Auto;
    EHomeBlock Block=EHomeBlock::None;
    bool HasGhost=true,Snapped=false;
    unsigned Turn=23;
    Pose Transform{{-87,-76,0},23};
};
struct Reply { EHomeOutcome Outcome=EHomeOutcome::Rejected; };
struct Builder
{
    House& H;
    int Player;
    Key Selected;
    bool Allowed=true;
    int Commits{};
    Draft Ghost{};
    Draft Placement() const { return Ghost; }
    Reply ConfirmPlacement(const Draft& D)
    {
        if (!Allowed || D.Serial!=H.Saved.Serial || !HomeIntent::SamePreview(D,Ghost)) return {};
        auto& Object=H.Saved.Pieces[D.Moving==Mill.Table ? 1 : 4+Mill.Seat(D.Moving)];
        Object.At=D.Transform.At;
        Object.Turn=D.Turn;
        ++H.Saved.Serial;
        ++Commits;
        return {EHomeOutcome::Accepted};
    }
    Target Inspect() const
    {
        const auto& P=*H.Saved.Find(Selected);
        auto F=P.Facing().Vector();
        Target T{H.Saved.World,P.Id,P.Builder,{Player,{P.At.X+78.*F.X,P.At.Y+78.*F.Y,92.},F},H.Saved.Serial};
        for (const auto& U:H.Uses)
        {
            if (U.Id==Selected && Player==U.Player) { T.Verb=EHomeVerb::Stand; T.SeatStart=U.Start; }
            else if (U.Id==Selected || Player==U.Player) T.UseBlock=EHomeBlock::Occupied;
        }
        if (!Allowed && T.Verb!=EHomeVerb::Stand) T.UseBlock=EHomeBlock::Protected;
        return T;
    }
    Reply Interact(const Target& Seen)
    {
        const auto T=Inspect();
        if (!HomeIntent::SameTarget(T,Seen) || T.UseBlock!=EHomeBlock::None) return {};
        if (T.Verb==EHomeVerb::Stand)
            std::erase_if(H.Uses,[&](const auto& U){ return HomeIntent::OwnSeat(U,Player,Selected,T.SeatStart); });
        else H.Uses.push_back({Selected,Player,1,T.Walker.At,T.Walker.Forward,100.+Commits});
        ++Commits;
        return {EHomeOutcome::Accepted};
    }
};

struct Checks
{
    House& H;
    bool Exit=true,Outside=true,Table=true;
    double RadiusCm() const { return 42.; }
    double ReachCm() const { return 85.; }
    bool Walk(Point A,Point B,Key) const
    {
        return (Outside || B.X<351.) && (Exit || !Crosses({218,0,1,400,1,0},A,B,42.));
    }
    bool Hand(int,Box,Point) const { return Table; }
    Access CheckSeat(const Links<Key>& Room,const Target& T)
    {
        return Approach<Kind>(H,Room,T,Vec{},Bounds,*this);
    }
};
}
