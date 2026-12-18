#include "ForgeRecord.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using namespace Ingenuity::Forge;

namespace
{
using Data=std::vector<std::uint8_t>;
constexpr std::uint32_t Owner=0x1234, Site=0xabcd;
constexpr double NaN=std::numeric_limits<double>::quiet_NaN();

void Require(bool Ok,int Line)
{
    if (Ok) return;
    std::fprintf(stderr,"Forge record check failed at line %d\n",Line);
    std::exit(1);
}
#define CHECK(X) Require((X),__LINE__)

std::uint32_t Add(Layout& L,Kind K,double Y,int Teeth=20,double Z=140.,double Spin=0.)
{
    auto P=Make(K,Teeth);
    P.Pos.Y=Y;
    P.Pos.Z=Z;
    P.Spin=Spin;
    const auto Id=L.Next;
    CHECK(L.Put(P));
    return Id;
}

Layout Pair(Kind K)
{
    Layout L;
    Loop P;
    P.Count=2;
    for (int I=0;I<2;++I)
    {
        const double Y=I ? (K==Kind::Gear ? 60. : 90.) : 0.;
        Add(L,Kind::Bearing,Y);
        Add(L,Kind::Shaft,Y);
        Add(L,I ? Kind::Generator : Kind::Crank,Y);
        P.Wheel[I]=Add(L,K,Y,I ? 40 : 20,140.,I && K==Kind::Gear ? Tau/80. : 0.);
    }
    if (K!=Kind::Gear) CHECK(L.Fit(P));
    return L;
}

Data Encode(const Layout& L,const Motion& M)
{
    Data Out;
    CHECK(Save(L,M,Owner,Site,Out) && Out.size()<=65536);
    CHECK(Out[0]=='I' && Out[1]=='G' && Out[2]=='F' && Out[3]=='3');
    CHECK(Out[8]==0x34 && Out[9]==0x12 && Out[12]==0xcd && Out[13]==0xab);
    return Out;
}

void Reject(const Layout& L,const Motion& M)
{
    const Data Original{7,9,11};
    Data Out=Original;
    CHECK(!Save(L,M,Owner,Site,Out) && Out==Original);
}

void Fail(const Data& Bytes,std::uint32_t User=Owner,std::uint32_t World=Site)
{
    Layout L;
    L.Next=1701;
    L.Parts[2].Id=42;
    Motion M;
    M.InputJ=17.;
    Train T;
    T.Root=13;
    T.Tracks[1].Length=21.;
    CHECK(!Load(Bytes,User,World,L,M,T));
    CHECK(!L.Count && L.Next==1701 && L.Parts[2].Id==42 && M.InputJ==17.);
    CHECK(T.Root==13 && T.Tracks[1].Length==21.);
}

void Patch(Data& Bytes,std::size_t At,std::uint64_t Value,int Width)
{
    for (int I=0;I<Width;++I) { Bytes.at(At++)=std::uint8_t(Value); Value>>=8; }
}
void RejectField(Data Bytes,std::size_t At,std::uint64_t Value,int Width)
{
    Patch(Bytes,At,Value,Width);
    const auto Crc=RecordDetail::Checksum(std::span<const std::uint8_t>(Bytes).first(Bytes.size()-4));
    Patch(Bytes,Bytes.size()-4,Crc,4);
    Fail(Bytes);
}

void Damage(const Data& Bytes)
{
    Fail(Bytes,Owner+1,Site);
    Fail(Bytes,Owner,Site+1);
    Fail(Data(65537));
    Data Copy=Bytes;
    Copy.push_back(0);
    Fail(Copy);
    Copy.pop_back();
    for (std::size_t I=0;I<Bytes.size();++I)
    {
        Fail(Data(Bytes.begin(),Bytes.begin()+I));
        for (unsigned K=1;K<=128;K*=2)
        {
            Copy[I]^=std::uint8_t(K);
            Fail(Copy);
            Copy[I]^=std::uint8_t(K);
        }
    }
    // Repair the outer checksum. Independent structural checks must still
    // deny altered versions, invalid parts, stale routes and fabricated work.
    constexpr std::size_t P=20, R=P+8*63;
    const auto End=Bytes.size()-61;
    RejectField(Bytes,4,2,1);
    RejectField(Bytes,5,0,1);
    RejectField(Bytes,6,33,1);
    RejectField(Bytes,7,5,1);
    RejectField(Bytes,16,9,4);
    RejectField(Bytes,P+63,1,4);
    RejectField(Bytes,P+4,250,1);
    RejectField(Bytes,P+5,49,1);
    RejectField(Bytes,P+6,2,1);
    RejectField(Bytes,P+7,std::bit_cast<std::uint64_t>(NaN),8);
    RejectField(Bytes,R,8,4);
    RejectField(Bytes,R+4,7,1);
    RejectField(Bytes,R+13,1,4);
    RejectField(Bytes,R+17,4,4);
    RejectField(Bytes,R+17,300,4);
    RejectField(Bytes,R+5,std::bit_cast<std::uint64_t>(300.),8);
    RejectField(Bytes,End,0,8);
    RejectField(Bytes,End+8,3,1);
    for (int I=0;I<6;++I)
        RejectField(Bytes,End+9+8*I,std::bit_cast<std::uint64_t>(NaN),8);
    RejectField(Bytes,End+9,std::bit_cast<std::uint64_t>(15.),8);
    RejectField(Bytes,End+17,0,8);
    RejectField(Bytes,End+25,0,8);
    RejectField(Bytes,End+33,0,8);
    RejectField(Bytes,End+41,std::bit_cast<std::uint64_t>(.1),8);
    RejectField(Bytes,End+49,std::bit_cast<std::uint64_t>(3601.),8);
    std::printf("Rejected %zu bit flips, %zu truncations and invalid checksummed fields\n",
                Bytes.size()*8,Bytes.size());
}

void Continue(Kind K)
{
    Layout L=Pair(K), Next;
    Train T, Rebuilt;
    Motion M, Resumed;
    CHECK(T.Build(L) && T.Root==2 && T.Generator>0.);
    M.Turning=true;
    CHECK(M.Advance(L,T,.7) && M.Debt>.1 && M.OutputW>0. && M.LightJ>0.);
    const auto Bytes=Encode(L,M);
    CHECK(Load(Bytes,Owner,Site,Next,Resumed,Rebuilt));
    CHECK(Encode(Next,Resumed)==Bytes && T.Valid==Rebuilt.Valid && T.Root==Rebuilt.Root);
    CHECK(Rebuilt.Ratios==T.Ratios && Rebuilt.Parent==T.Parent && Rebuilt.Mount==T.Mount);
    CHECK(Rebuilt.Supported==T.Supported && Rebuilt.Count==T.Count && Rebuilt.J==T.J);
    if (K==Kind::Pulley) Damage(Bytes);
    for (int I=0;I<480;++I)
    {
        const double Seconds=(I%3+1)/179.;
        CHECK(M.Advance(L,T,Seconds) && Resumed.Advance(Next,Rebuilt,Seconds));
        CHECK(M.Omega==Resumed.Omega && M.OutputW==Resumed.OutputW && M.HeatJ==Resumed.HeatJ);
        CHECK(M.Turning && std::abs(M.Balance(T))<1.e-7);
    }
    CHECK(Encode(L,M)==Encode(Next,Resumed));
    std::printf("%s restart %zu bytes, 480 frames matched, %.6f W, residual %.3g J\n",
                Name(K),Bytes.size(),M.OutputW,M.Balance(T));
    auto Bad=M;
    Bad.OutputW*=.95;
    Reject(L,Bad);
    Bad=M; Bad.LightJ+=1.;
    Reject(L,Bad);
    Bad=M; Bad.InputJ-=Bad.HeatJ; Bad.HeatJ=0.;
    CHECK(std::abs(Bad.Balance(T))<1.e-7);
    Reject(L,Bad);
    Bad=M; Bad.HeatJ=-1.;
    Reject(L,Bad);
    Bad=M; Bad.Trip=true;
    Reject(L,Bad);
    Bad=M; Bad.Turning=false;
    Reject(L,Bad);
    M.Stop(T);
    CHECK(Load(Encode(L,M),Owner,Site,Next,Resumed,Rebuilt) && !Resumed.Turning);
    M.Trip=true;
    CHECK(Load(Encode(L,M),Owner,Site,Next,Resumed,Rebuilt) && Resumed.Trip);
}

void Designs()
{
    Layout L, Next;
    Motion M, Loaded;
    Train Rebuilt;
    Data Out;
    CHECK(!Save(L,M,0,Site,Out) && !Save(L,M,Owner,0,Out));
    CHECK(Load(Encode(L,M),Owner,Site,Next,Loaded,Rebuilt) && !Rebuilt.Valid);
    Add(L,Kind::Crank,0.);
    Add(L,Kind::Pulley,0.);
    CHECK(Load(Encode(L,M),Owner,Site,Next,Loaded,Rebuilt) && !Rebuilt.Valid);
    M.Turning=true;
    Reject(L,M);
    M={};
    L=Pair(Kind::Pulley);
    L.Paths[0].Rest+=12.;
    CHECK(Load(Encode(L,M),Owner,Site,Next,Loaded,Rebuilt) && !Rebuilt.Tracks[0].Engaged);
    L.Paths[0].Wheel[1]=900;
    Reject(L,M);
    L=Pair(Kind::Sprocket);
    L.Paths[0].Rest+=1.;
    Reject(L,M);
    L=Pair(Kind::Pulley);
    L.Parts[4].Pos=L.Parts[0].Pos;
    Reject(L,M);
    L.Count=MaxParts+1;
    Reject(L,M);
    L={};
    L.Routes=MaxRoutes+1;
    Reject(L,M);
    L={};
    for (int I=0;I<4;++I)
    {
        Loop LoopData;
        LoopData.Count=6;
        for (int J=0;J<6;++J)
        {
            const double A=Tau*J/6.;
            LoopData.Wheel[J]=Add(L,Kind::Pulley,-180.+120.*I+40.*std::cos(A),20,140.+40.*std::sin(A));
        }
        CHECK(L.Fit(LoopData));
    }
    for (int I=0;I<8;++I) Add(L,Kind::Brake,-180.+I*48.,20,35.);
    const auto Full=Encode(L,M);
    CHECK(Full.size()==RecordDetail::MechanicalMax);
    CHECK(Load(Full,Owner,Site,Next,Loaded,Rebuilt) && Encode(Next,Loaded)==Full);
    CHECK(Next.Count==MaxParts && Next.Routes==MaxRoutes);
    std::printf("Capacity %d parts, %d loops, %zu bytes\n",Next.Count,Next.Routes,Full.size());
}
}

int main()
{
    Designs();
    Continue(Kind::Gear);
    Continue(Kind::Pulley);
    Continue(Kind::Sprocket);
}
