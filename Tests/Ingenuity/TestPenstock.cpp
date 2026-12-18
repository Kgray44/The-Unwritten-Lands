// C++20 with /I Tests/Ingenuity/Store. Only core types are shimmed.
#include "../../Source/UnwrittenLands/Engineering/Penstock.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity::Fittings;
using Store=Confluence::PortV1::FStore;

namespace
{
void Require(bool Ok,int Line)
{
    if (Ok) return;
    std::fprintf(stderr,"Penstock check failed at line %d\n",Line);
    std::exit(1);
}
#define CHECK(X) Require((X),__LINE__)

constexpr double Dt=1./60.;
constexpr FGuid World{78,7,12,3};
Store A{World,{51,18,8,5},2,216000000,240000000,1.6,.30};
Store B{World,{92,53,5,6},8,24000000,240000000,.4,.30};

void Put(Bed& L,Piece P)
{
    const char* Why=nullptr;
    CHECK(L.Put(P,Why));
}
Bed Line(int Opening=4,bool Reverse=false,int CheckTurn=-1)
{
    Bed L;
    Put(L,{0,Reverse ? Kind::TankB : Kind::TankA,{-130.,160.}});
    Put(L,{0,Kind::Pipe,{-70.,160.}});
    if (CheckTurn<0) Put(L,{0,Kind::Valve,{-30.,160.},0,Opening});
    else Put(L,{0,Kind::Check,{-30.,160.},CheckTurn});
    Put(L,{0,Kind::Elbow,{10.,160.}});
    Put(L,{0,Kind::Pipe,{10.,100.},3,0,80.});
    Put(L,{0,Kind::Elbow,{10.,40.},2});
    Put(L,{0,Kind::Pipe,{50.,40.}});
    Put(L,{0,Reverse ? Kind::TankA : Kind::TankB,{110.,40.},2});
    CHECK(Trace(L).Valid);
    return L;
}

double Potential(const Store& S)
{
    const double V=double(S.VolumeUL)*1.e-9;
    return 9806.65*V*(S.FloorM+.5*V/S.AreaM2);
}
Meter Step(Store& X,Store& Y,const Bed& L,double Seconds=Dt)
{
    const auto BeforeX=X,BeforeY=Y;
    const auto M=Transfer(X,Y,L,Trace(L),Seconds);
    CHECK(M.Valid && M.HeatJ>=0. && M.LossM>=0.);
    CHECK(M.SignedUL==BeforeX.VolumeUL-X.VolumeUL && M.SignedUL==Y.VolumeUL-BeforeY.VolumeUL);
    CHECK(X.Revision==BeforeX.Revision+uint64(M.SignedUL!=0));
    CHECK(Y.Revision==BeforeY.Revision+uint64(M.SignedUL!=0));
    CHECK(std::abs(M.FlowM3s-double(M.SignedUL)/1.e9/Seconds)<1.e-12);
    CHECK(std::abs(M.SpeedMs-std::abs(M.FlowM3s)/(.04*.04*std::numbers::pi))<1.e-11);
    CHECK(std::abs(M.DropPa-9806.65*M.HeadM)<1.e-8);
    const double Delta=Potential(BeforeX)+Potential(BeforeY)-Potential(X)-Potential(Y);
    CHECK(std::abs(Delta-M.HeatJ)<1.e-8);
    if (M.SignedUL)
    {
        CHECK(M.HeadM*M.FlowM3s>0. && M.HeatJ>0. && M.LossM==std::abs(M.HeadM));
        CHECK(std::abs(M.DropPa*M.FlowM3s*Seconds-M.HeatJ)<1.e-8);
    }
    else CHECK(!M.HeatJ && !M.LossM && !M.FlowM3s && !M.SpeedMs);
    return M;
}

void Reject(Store X,Store Y,const Bed& L,const Route& Path,double Seconds=Dt)
{
    const auto OldX=X,OldY=Y;
    const auto M=Transfer(X,Y,L,Path,Seconds);
    CHECK(!M.Valid && !M.SignedUL && !M.HeatJ && !M.FlowM3s);
    CHECK(X.VolumeUL==OldX.VolumeUL && Y.VolumeUL==OldY.VolumeUL);
    CHECK(X.Revision==OldX.Revision && Y.Revision==OldY.Revision);
}
}

int main()
{
    const auto L=Line();
    const auto Path=Trace(L);
    auto X=A,Y=B;
    const auto M=Step(X,Y,L);
    CHECK(std::abs(M.LengthM-2.8)<1.e-12 && M.SignedUL>0);
    // Independently integrate the difference of the two tank stages.
    const double Rate=.04*.04*std::numbers::pi*std::sqrt(2.*9.80665/4.375);
    const double End=std::sqrt(1.84)-Dt*Rate/.30;
    CHECK(std::abs(double(M.SignedUL)-.15*(1.84-End*End)*1.e9)<1.01);
    CHECK(std::abs(M.HeadM-(1.84-double(M.SignedUL)/3.e8))<1.e-12);
    std::printf("Penstock %.3f m, %.9f L/s, %.9f m/s, %.6f Pa, %.9f J\n",
                M.LengthM,M.FlowM3s*1000.,M.SpeedMs,M.DropPa,M.HeatJ);

    // The accepted revisions cannot be replayed using the pre-step request.
    const Confluence::PortV1::FRequest Old{World,A.Id,B.Id,A.Revision,B.Revision,Dt,M.FlowM3s,.1,0.,0.};
    CHECK(!Confluence::PortV1::Commit(X,Y,Old));
    CHECK(X.VolumeUL==A.VolumeUL-M.SignedUL && Y.VolumeUL==B.VolumeUL+M.SignedUL);
    X=B; Y=A;
    const auto Back=Step(X,Y,Line(4,true));
    CHECK(Back.SignedUL==-M.SignedUL && std::abs(Back.HeatJ-M.HeatJ)<1.e-10);
    {
        // The gate stroke is independent of flow direction. Reversing the
        // two identities must reverse the accepted volume and keep its heat.
        const auto Reversed=Line(1,true);
        PenstockDetail::Gates Drives{};
        Drives[2]={Reversed.Parts[2].Id,1,{}};
        X=B; Y=A;
        const auto Opening=PenstockDetail::TransferAt(X,Y,Reversed,Trace(Reversed),1./30.,&Drives);
        CHECK(Opening.Valid && Opening.SignedUL==-16213 && Opening.HeatJ>0.);
        CHECK(X.VolumeUL==B.VolumeUL+16213 && Y.VolumeUL==A.VolumeUL-16213);
        CHECK(std::abs(Potential(A)+Potential(B)-Potential(X)-Potential(Y)-Opening.HeatJ)<1.e-8);

        // Two serial apertures share the same instant. Swapping their
        // strokes leaves total resistance unchanged and commits only once.
        auto PairLine=L;
        PairLine.Parts[1].Type=Kind::Valve;
        PairLine.Parts[1].Opening=4;
        const auto PairPath=Trace(PairLine);
        CHECK(PairPath.Valid);
        Drives[1]={PairLine.Parts[1].Id,4,{.5,0.}};
        Drives[2]={PairLine.Parts[2].Id,4,{3.,0.}};
        X=A; Y=B;
        const auto PairFlow=PenstockDetail::TransferAt(X,Y,PairLine,PairPath,Dt,&Drives);
        CHECK(PairFlow.Valid && PairFlow.SignedUL>0 && PairFlow.SignedUL<M.SignedUL);
        CHECK(X.Revision==A.Revision+1 && Y.Revision==B.Revision+1);
        X=A; Y=B;
        std::swap(Drives[1].Stem,Drives[2].Stem);
        CHECK(PenstockDetail::TransferAt(X,Y,PairLine,PairPath,Dt,&Drives).SignedUL==PairFlow.SignedUL);
        X=A; Y=B;
        Drives[1].Id=Drives[2].Id;
        CHECK(!PenstockDetail::TransferAt(X,Y,PairLine,PairPath,Dt,&Drives).Valid);
        Drives[1].Id=PairLine.Parts[1].Id;
        Drives[2].Stem.Position=std::numeric_limits<double>::quiet_NaN();
        CHECK(!PenstockDetail::TransferAt(X,Y,PairLine,PairPath,Dt,&Drives).Valid);
        CHECK(X.Revision==A.Revision && Y.Revision==B.Revision &&
              X.VolumeUL==A.VolumeUL && Y.VolumeUL==B.VolumeUL);
    }
    X=B; Y=A;
    CHECK(Step(X,Y,Line(4,true,2)).SignedUL==0);
    CHECK(Step(X,Y,Line(4,true,0)).SignedUL<0);
    X=A; Y=B;
    CHECK(Step(X,Y,Line(4,false,2)).SignedUL==0);
    const auto Checked=Step(X,Y,Line(4,false,0));
    CHECK(Checked.SignedUL>0 && Checked.SignedUL<M.SignedUL);
    int64 Last=-1;
    for (int N=0;N<=4;++N)
    {
        X=A; Y=B;
        const auto Gate=Step(X,Y,Line(N));
        CHECK(Gate.SignedUL>Last && (N || !Gate.SignedUL));
        Last=Gate.SignedUL;
    }

    X=A; Y=B; X.VolumeUL=0;
    CHECK(!Step(X,Y,L).SignedUL);
    X=A; Y=B; Y.VolumeUL=Y.CapacityUL;
    CHECK(!Step(X,Y,L).SignedUL);
    Y.VolumeUL-=3;
    CHECK(Step(X,Y,L).SignedUL==3 && Y.VolumeUL==Y.CapacityUL);
    X=A; Y=B; X.VolumeUL=1;
    CHECK(Step(X,Y,L).SignedUL==1 && !X.VolumeUL);
    X=A; Y=B;
    CHECK(!Step(X,Y,L,1.e-9).SignedUL);
    const double Initial=Potential(X)+Potential(Y);
    double Heat=0.;
    for (int I=0;I<3600;++I) Heat+=Step(X,Y,L).HeatJ;
    CHECK(!X.VolumeUL && Y.VolumeUL==Y.CapacityUL);
    CHECK(std::abs(Initial-Potential(X)-Potential(Y)-Heat)<1.e-7);

    Bed Flat;
    Put(Flat,{0,Kind::TankA,{-80.,120.}});
    Put(Flat,{0,Kind::Valve,{-20.,120.},0,4});
    Put(Flat,{0,Kind::Pipe,{20.,120.}});
    Put(Flat,{0,Kind::TankB,{80.,120.},2});
    X=A; Y=B; X.FloorM=Y.FloorM=1.2;
    X.VolumeUL=Y.VolumeUL=120000000;
    CHECK(!Step(X,Y,Flat).SignedUL);
    X.VolumeUL+=12000000; Y.VolumeUL-=12000000;
    for (int I=0;I<12;++I)
        CHECK(Step(X,Y,Flat,1.).SignedUL>=0 && X.VolumeUL>=Y.VolumeUL);
    CHECK(X.VolumeUL-Y.VolumeUL<=2);

    // Stale geometry, changed valve and replaced identity all fail atomically.
    auto Edited=L;
    auto Valve=Edited.Parts[2];
    Valve.Opening=0;
    Put(Edited,Valve);
    Reject(A,B,Edited,Path);
    X=A; Y=B;
    CHECK(!Step(X,Y,Edited).SignedUL);
    Edited=L;
    CHECK(Edited.Remove(Edited.Parts[3].Id));
    Reject(A,B,Edited,Path);
    Edited=L; Edited.Parts[3].Id=Edited.Next++;
    CHECK(Trace(Edited).Valid);
    Reject(A,B,Edited,Path);
    auto Wrong=Path;
    Wrong.Order[0]=24;
    Reject(A,B,L,Wrong);
    Reject(B,A,L,Path);
    Reject(A,A,L,Path);
    X=A; X.World={};
    Reject(X,B,L,Path);
    X=A; X.World={8,9,0,0};
    Reject(X,B,L,Path);
    X=A; X.Id={};
    Reject(X,B,L,Path);
    X=A; X.Revision=MAX_uint64-1;
    Reject(X,B,L,Path);
    X=A; X.AreaM2=.4;
    Reject(X,B,L,Path);
    X=A; ++X.CapacityUL;
    Reject(X,B,L,Path);
    X=A; X.FloorM=std::numeric_limits<double>::quiet_NaN();
    Reject(X,B,L,Path);
    for (double S : {0.,-1.,1.01,std::numeric_limits<double>::infinity()}) Reject(A,B,L,Path,S);
    std::printf("Drained 216 L, dissipated %.9f J, balanced and stale routes refused\n",Heat);
}
