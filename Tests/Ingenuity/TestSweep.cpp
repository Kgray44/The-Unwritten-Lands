// Standalone C++20. Exercise continuous clearance and atomic edits using
// the same public layout operations as the construction jig.
#include "Forge.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using namespace Ingenuity::Forge;

void Need(bool OK,const char* What)
{
    if (OK) return;
    std::fprintf(stderr,"FAIL %s\n",What);
    std::exit(1);
}

Part At(Kind K,double X,double Y,double Z,int Teeth=20)
{
    auto P=Make(K,Teeth);
    P.Pos={X,Y,Z};
    return P;
}

std::uint32_t Add(Layout& L,Part P)
{
    const auto Id=L.Next;
    Need(L.Put(P) && L.Next==Id+1,"place fixture component");
    return Id;
}

Loop Pair(Layout& L,Kind K,double Y=90.)
{
    const auto A=Add(L,At(K,0.,-Y,140.)), B=Add(L,At(K,0.,Y,140.));
    return {0,2,{A,B}};
}

void Clearance(Kind K)
{
    Layout L;
    auto P=Pair(L,K);
    const double R=L.Parts[0].Radius;
    const Part Obstacle=At(Kind::Shaft,0.,0.,140.+R);
    const auto Id=Add(L,Obstacle);
    Need(!L.EvaluatePath(P).Valid && !L.Fit(P) && L.Routes==0,"existing obstruction prevents routing");
    Need(L.Remove(Id),"remove obstruction");

    // A normal axle goes through the hub, never through the wrapped rim.
    for (double Y : {-90.,90.})
    {
        Add(L,At(Kind::Shaft,0.,Y,140.));
        Add(L,At(Kind::Bearing,35.,Y,140.));
        Add(L,At(Kind::Brake,-27.,Y,140.));
    }
    Need(L.Fit(P),"route around supported rims");
    const Loop Stored=L.Paths[0];
    const auto Original=L.EvaluatePath(Stored);
    Need(Original.Engaged && !L.Fit(P),"one route per wheel");
    auto Block=[&](Part Q)
    {
        const auto Before=L.Next;
        const int Count=L.Count;
        for (int I=0;I<L.Count;++I)
            if (Q.Id!=L.Parts[I].Id)
                Need(Compare(Q,L.Parts[I]).Status!=State::Block,"clear of solid parts before sweep");
        Need(!L.RoutesClear(Q) && !L.Put(Q) && L.Next==Before && L.Count==Count &&
             L.Routes==1 && L.EvaluatePath(Stored).Length==Original.Length,"reject obstruction without mutation");
    };
    Block(Obstacle);
    Block(At(Kind::Shaft,0.,32.,140.-R));
    // The moving pin can extend beyond the outside of a sprocket tooth.
    const double Beyond=K==Kind::Sprocket ? 1.1 : .5;
    Block(At(Kind::Shaft,0.,-90.-R-3.-Beyond,140.));
    const double Face=K==Kind::Sprocket ? 4.8 : 2.1;
    Block(At(Kind::Brake,Face+3.95,0.,140.+R));
    auto Angled=At(Kind::Shaft,0.,0.,170.);
    Angled.Tilt=Tau*.25;
    Block(Angled);
    const auto Clear=Add(L,At(Kind::Brake,Face+4.2,0.,140.+R));
    auto Intrusion=L.Parts[L.Index(Clear)];
    Intrusion.Pos.X=0.;
    Block(Intrusion);
    Need(L.Parts[L.Index(Clear)].Pos.X==Face+4.2,"existing component unchanged");
    Need(L.Remove(Clear),"remove remote brake");
    Add(L,At(Kind::Shaft,0.,0.,140.));
    Need(L.EvaluatePath(Stored).Engaged,"clear central corridor");
}

void Edits(Kind K)
{
    Layout L;
    const auto P=Pair(L,K);
    Need(L.Fit(P),"fit before edit");
    const auto Stored=L.Paths[0];
    const Part Original=L.Parts[1];
    auto Q=Original;
    Q.Pos.X=1.;
    Need(!L.Put(Q),"off-plane rim rejected");
    Q=Original;
    Q.Yaw=.2;
    Need(!L.Put(Q),"axis mismatch rejected");
    Q=Original;
    Q.Type=Kind::Gear;
    Q.Size();
    Need(!L.Put(Q),"cannot repurpose installed wheel");
    Q=Original;
    Q.Pos.Y+=30.;
    Need(!L.Put(Q) && L.Parts[1].Pos.Y==Original.Pos.Y,"no fabricated belt length or chain links");
    Q=Original;
    Q.Pos.Y-=14.;
    Need(L.RoutesClear(Q) && L.Put(Q),"shorter centres permitted");
    const auto Parked=L.EvaluatePath(Stored);
    Need(Parked.Valid && !Parked.Engaged && Parked.SlackCm>15. && !Parked.ForceN &&
         Parked.Rest==Stored.Rest,"slack route remains installed without traction");
    Need(!L.Put(At(Kind::Shaft,0.,0.,140.+Original.Radius)),"slack loop keeps its corridor");
    Need(L.Put(Original) && L.EvaluatePath(Stored).Engaged,"restore tension without refit");
    auto Forged=Stored;
    Forged.Rest+=K==Kind::Sprocket ? 4. : 1.;
    Need(!L.EvaluatePath(Forged).Valid && !L.Fit(Forged),"stale length");
    Forged=Stored;
    Forged.Wheel[1]=9999;
    Need(!L.EvaluatePath(Forged).Valid,"retired wheel");
    Forged=Stored;
    Forged.Count=7;
    Need(!L.EvaluatePath(Forged).Valid,"bad path count");
    L.Unroute(0);
    Need(!L.EvaluatePath(Stored).Valid && !L.Fit(Stored),"retired route");
    Need(L.Fit(P) && L.Paths[0].Id>Stored.Id && L.Remove(P.Wheel[0]) && !L.Routes,
         "removing rim retires loop");
    Need(!L.Fit(P),"removed wheel id not reusable");
}

void Crossings(Kind K)
{
    for (double X : {0.,12.})
    {
        Layout L;
        const auto A=Pair(L,K);
        const auto Bottom=Add(L,At(K,X,0.,55.)), Top=Add(L,At(K,X,0.,225.));
        Loop B{0,2,{Bottom,Top}};
        Need(L.Fit(A),"first span");
        if (!X)
        {
            Need(!L.Fit(B) && L.Routes==1,"span crossing between clear wheels");
            std::swap(B.Wheel[0],B.Wheel[1]);
            Need(!L.Fit(B),"reverse order still intersects");
        }
        else Need(L.Fit(B),"different axial planes clear");
    }
    Layout L;
    const auto A=Pair(L,K);
    const auto Bottom=Add(L,At(K,0.,0.,19.)), Top=Add(L,At(K,0.,0.,110.));
    const Loop B{0,2,{Bottom,Top}};
    Need(L.Fit(A) && L.Fit(B),"independent routes");
    auto Shift=L.Parts[L.Index(Bottom)];
    Shift.Pos.Z=175.;
    Need(!L.Put(Shift) && L.Parts[L.Index(Bottom)].Pos.Z==19.,"moving a rim cannot cross an installed loop");
    L.Unroute(0);
    Need(L.Put(Shift) && L.EvaluatePath(L.Paths[0]).Valid,"same move after releasing crossing route");
}

void Nested()
{
    Layout L;
    const auto A=Add(L,At(Kind::Pulley,0.,-150.,140.,48));
    const auto B=Add(L,At(Kind::Pulley,0.,150.,140.,48));
    const Loop Outer{0,2,{A,B}};
    Need(L.Fit(Outer),"outer belt");
    const auto Inner=Pair(L,Kind::Pulley,50.);
    Need(L.Fit(Inner) && L.Routes==2,"nested belts without contact");
    Need(L.EvaluatePath(L.Paths[1]).Valid && L.EvaluatePath(L.Paths[0]).Valid,"nested symmetric");
}

void ArcReference()
{
    // Compare exact support distances to independent samples from Track::At
    // on asymmetric clockwise and counterclockwise three-wheel wraps.
    RouteDetail::Sweep B;
    B.Wheels[0]={-90.,100.,12.};
    B.Wheels[1]={80.,70.,22.};
    B.Wheels[2]={35.,210.,17.};
    for (int Order=0;Order<2;++Order)
    {
        const auto T=Route(std::span<const Sheave>(B.Wheels.data(),3),false);
        Need(T.Engaged,"asymmetric route");
        B.Trace(T);
        constexpr int Samples=4096;
        for (int Y=-124;Y<=124;Y+=11) for (int Z=35;Z<=233;Z+=13)
        {
            const FlexibleDetail::Point P{double(Y),double(Z)};
            double Nearest=1.e9;
            for (int I=0;I<Samples;++I)
            {
                const auto V=T.At(T.Length*I/Samples)-P;
                Nearest=std::min(Nearest,Dot(V,V));
            }
            const double Error=std::sqrt(Nearest)-std::abs(B.Clearance(P));
            Need(Error>=-1.e-8 && Error<=T.Length/(2.*Samples)+1.e-8,"continuous distance agrees with sample bound");
        }
        std::swap(B.Wheels[1],B.Wheels[2]);
    }
}
}

int main()
{
    for (auto K : {Kind::Pulley,Kind::Sprocket})
    {
        Clearance(K);
        Edits(K);
        Crossings(K);
    }
    Nested();
    ArcReference();
    std::puts("PASS continuous belt and chain clearance, supports, atomic edits, loose loops, crossings and wraps");
}
