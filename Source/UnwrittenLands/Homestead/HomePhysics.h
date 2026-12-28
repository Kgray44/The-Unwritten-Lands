#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// Distances in cm. Pure limits used by both the host and the local preview.
namespace HomePhysics
{
constexpr double RigHalfX=125., RigHalfY=235., RigHeight=300.;
// Standing capsule centre in the seat's local frame. Use the same bounds
// for the nearby rest prompt and server approval, including on stacked floors.
inline bool AtSeat(double X,double Y,double Z,double Forward)
{
    return X>=66. && X<=89. && std::abs(Y)<=15. && std::abs(Z-92.)<=8. && Forward>=.91;
}
inline bool AtMat(double X,double Y,double Z)
{
    return X*X+Y*Y<=22.*22. && std::abs(Z-92.)<=12.;
}
// Ordered machine mounts span two equal 360 cm bays along the first bay's
// local +Y axis. The sign is relative to whichever end was selected.
inline int BaySide(double X,double Y,double Z)
{
    if (!(std::abs(X)<=.5 && std::abs(Z)<=.5 && std::abs(std::abs(Y)-360.)<=.5)) return 0;
    return Y>0. ? 1 : -1;
}
constexpr double TentEave=100., TentRidge=268., TentRun=127.;
constexpr double TentSlope=(TentRidge-TentEave)/TentRun;
constexpr double DoorHalf=69., DoorTop=222., PullHeight=106.;
constexpr double LeafY(bool Open) { return Open ? 114. : 34.; }
constexpr double HandleY(bool Open) { return 25.-LeafY(Open); }
constexpr int MaxPieces=96, HeaderBytes=25, PieceBytes=77;
// Relative dead-load budgets for the game. Ground-bearing bays transfer
// their own load to the ground even when registered to an adjacent socket.
struct FBearing
{
    int Parent=-1;
    int Demand=0;
    int Limit=0;
    bool Grounded=false;
};
using FLoads=std::array<int,MaxPieces>;
constexpr bool HoldsLoad(const std::array<FBearing,MaxPieces>& Plan,int Count,FLoads* Measured=nullptr)
{
    if (Count<0 || Count>MaxPieces) return false;
    std::array<int,MaxPieces> Used{};
    for (int I=0;I<Count;++I)
    {
        if (Plan[I].Demand<0 || Plan[I].Demand>10000 || Plan[I].Limit<0) return false;
        int Current=I;
        bool Carried=!Plan[I].Grounded;
        for (int Depth=0; ; ++Depth)
        {
            const int Parent=Plan[Current].Parent;
            if (Parent==-1) break;
            if (Parent<0 || Parent>=Count || Depth>=Count) return false;
            if (Carried && (Used[Parent]+=Plan[I].Demand)>Plan[Parent].Limit) return false;
            if (Plan[Parent].Grounded) Carried=false;
            Current=Parent;
        }
    }
    if (Measured) *Measured=Used; // Never expose a partial traversal.
    return true;
}
constexpr bool ValidLength(int Count,int Bytes)
{
    return Count>0 && Count<=MaxPieces && Bytes==HeaderBytes+PieceBytes*Count;
}
constexpr bool RoofBearing(unsigned Walls,unsigned Posts)
{
    return (Walls&5)==5 || (Walls&10)==10 || (Posts&15)==15;
}
constexpr bool BeamBearing(unsigned Posts,unsigned Side)
{
    return Side<4 && (Posts&(1u<<Side)) && (Posts&(1u<<((Side+3)%4)));
}
constexpr bool Site(double Relief,bool Deck,bool Tent,bool Mat)
{
    return Relief>=0. && Relief<=(Deck ? 60. : Tent ? 19. : Mat ? 5. : 10.);
}
constexpr bool Pier(double AboveHighest,double AboveLowest,bool Steps)
{
    return AboveHighest>=(Steps ? 90. : 15.) && AboveLowest<=(Steps ? 148. : 235.) &&
        AboveHighest<=AboveLowest;
}
// Conservative site search only. A free deck sits 18 cm above its
// highest sample. Site permits up to 60 cm of relief beneath it.
constexpr bool TrialBayHeight(double FirstZ,double FreeDeckZ)
{
    const double Clearance=FirstZ-FreeDeckZ+18.;
    return Pier(Clearance,Clearance+60.,false);
}
inline bool TentInterior(double X,double Y,double Z)
{
    return std::abs(X)<130. && std::abs(Y)<TentRun && Z>=-3. && Z<TentRidge-4.-TentSlope*std::abs(Y);
}
// Separating axes of oriented prisms. Local frame is clockwise yaw in UE coordinates.
struct FBox2
{
    double X,Y,HalfX,HalfY,Cos,Sin;
    double Project(double U,double V) const
    {
        return HalfX*std::abs(U*Cos+V*Sin)+HalfY*std::abs(-U*Sin+V*Cos);
    }
};
inline bool Intersect(FBox2 A,FBox2 B)
{
    auto Separate=[&](double U,double V)
    {
        return std::abs((B.X-A.X)*U+(B.Y-A.Y)*V)>=A.Project(U,V)+B.Project(U,V)-.1;
    };
    return !(Separate(A.Cos,A.Sin) || Separate(-A.Sin,A.Cos) || Separate(B.Cos,B.Sin) || Separate(-B.Sin,B.Cos));
}

// A decorative mesh may cross an edge even if rooted outside the floor.
// Clearance applies in the horizontal plane only. The supplied mesh box
// must be in island-local cm, including any wind margin already authored.
struct FGroundPad
{
    FBox2 Footprint;
    double Z;
    double ReachX() const { return Footprint.Project(1.,0.); }
    double ReachY() const { return Footprint.Project(0.,1.); }
    double Low() const { return Z-16.; }
    double High() const { return Z+10.; }
    bool Covers(double X,double Y,double HalfX,double HalfY,double MinZ,double MaxZ,double Margin) const
    {
        if (!(Margin>=0. && HalfX>=0. && HalfY>=0. && MinZ<=MaxZ &&
            MinZ<=High() && MaxZ>=Low() && std::isfinite(X) && std::isfinite(Y) &&
            std::isfinite(HalfX+Margin) && std::isfinite(HalfY+Margin) &&
            std::isfinite(MinZ) && std::isfinite(MaxZ))) return false;
        return Intersect(Footprint,{X,Y,HalfX+Margin,HalfY+Margin,1.,0.});
    }
};
}
