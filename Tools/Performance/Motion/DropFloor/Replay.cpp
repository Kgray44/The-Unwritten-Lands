// CPU-only comparison. Production loop expressions are extracted by Trial.py.
// All actors, transforms, random streams, mesh buffers and colors are fixtures.
#include "CoastRain.h"
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <vector>

#define WITH_EDITOR 0
using int32 = int;
struct FVector
{
    double X=0., Y=0., Z=0.;
    static const FVector UpVector;
    FVector operator+(FVector V) const {return {X+V.X,Y+V.Y,Z+V.Z};}
    FVector operator-(FVector V) const {return {X-V.X,Y-V.Y,Z-V.Z};}
    FVector operator-() const {return {-X,-Y,-Z};}
    FVector operator*(double S) const {return {X*S,Y*S,Z*S};}
    FVector& operator+=(FVector V) {*this=*this+V; return *this;}
    double operator|(FVector V) const {return X*V.X+Y*V.Y+Z*V.Z;}
    FVector operator^(FVector B) const {return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    double SizeSquared() const {return *this | *this;}
    double Size() const {return std::sqrt(SizeSquared());}
    FVector GetSafeNormal() const {return SizeSquared()<1.e-8 ? FVector{} : *this*(1./Size());}
};
const FVector FVector::UpVector{0.,0.,1.};
struct FTransform
{
    FVector InverseTransformVector(FVector V) const {return {V.Y,-V.X,V.Z};}
    FVector InverseTransformPosition(FVector V) const {return InverseTransformVector(V-FVector{15.,-12.,5.});}
};
struct FMath
{
    template<class T> static T SmoothStep(T A,T B,T V) {const T U=std::clamp((V-A)/(B-A),T(0),T(1)); return U*U*(T(3)-T(2)*U);}
    static double Clamp(double A,double B,double C) {return std::clamp(A,B,C);}
    static int Min(int A,int B) {return std::min(A,B);}
    static int Max(int A,int B) {return std::max(A,B);}
    static double Square(double D) {return D*D;}
    static double Cos(double D) {return std::cos(D);}
    static double Sin(double D) {return std::sin(D);}
    static float Sqrt(float D) {return std::sqrt(D);}
    static double DegreesToRadians(double D) {return D*.017453292519943295;}
};
struct FRandomStream
{
    unsigned State;
    explicit FRandomStream(unsigned S) : State(S) {}
    float FRand() {State=State*1664525u+1013904223u; return float(State>>8)*0x1p-24f;}
    float FRandRange(float A,float B) {return A+(B-A)*FRand();}
};
struct FColor
{
    unsigned Bits;
    static const FColor Transparent;
};
const FColor FColor::Transparent{0};
struct FLinearColor
{
    float R,G,B,A;
    FColor ToFColor(bool) const
    {
        auto Byte=[](float V){return unsigned(std::clamp(V,0.f,1.f)*255.f+.5f);};
        return {Byte(R)|(Byte(G)<<8)|(Byte(B)<<16)|(Byte(A)<<24)};
    }
};
enum class EAllowShrinking {No};
template<class T> struct Buffer : std::vector<T>
{
    bool IsEmpty() const {return this->empty();}
    int Num() const {return int(this->size());}
    void Add(T V) {this->push_back(V);}
    void SetNumUninitialized(int Size) {this->resize(Size);}
    void Reset() {this->clear();}
    void Reserve(int N) {this->reserve(N);}
    void RemoveAtSwap(int I,int,EAllowShrinking) {(*this)[I]=this->back(); this->pop_back();}
};
struct AIsland
{
    mutable int Floors=0;
    mutable std::vector<FVector> Water;
    double Base=0.;
    FVector GetActorLocation() const {return {0.,0.,Base};}
    bool FloorAt(FVector P,double& Z) const
    {
        ++Floors;
        if (P.X<-1040.) return false;
        // Deliberately mix dry slope, sea, raised bank and zero-height boundary.
        Z=P.X>900. ? 0. : 105.*std::sin(.004*P.X)+67.*std::cos(.006*P.Y)+.035*P.Y;
        return true;
    }
    struct Contact {bool Valid;double SurfaceZ;};
    Contact WaterAt(FVector P,double Now) const
    {
        Water.push_back(P);
        return {P.Y>0.,Base+5.*std::sin(Now+.01*P.Y)};
    }
};
struct Drop {FVector Location; float Terminal,Carry,Size,Opacity;};
struct Bead {FVector P,V; float Age,Life,Size; bool bBody;};
struct Hit {FVector P; bool Body;};
struct Lens {double Fov;double GetFOVAngle() const {return Fov;}};
struct Frame {FVector Eye,Forward,Wind; float Density,Gust,Illumination,Delta; double Now; Lens View; bool BodyDemo;};
struct State
{
    AIsland Terrain;
    Buffer<Drop> Rain;
    Buffer<Bead> Splashes;
    Buffer<FVector> RainVertices;
    Buffer<FColor> RainColors;
    FRandomStream ImpactStream{57511};
    std::vector<Hit> Hits;
    struct {int SoilHits=0,PlayerHits=0;} RainStats;
    bool Raining=false;
    int Initial=2048, Active=0, Rebuilds=0;
    float NextShoulder=0.f;
    static constexpr bool Audit=true;
    template<int Arm> void Simulate(const Frame& Input)
    {
        const auto& [Eye,Forward,Wind,Density,Gust,Illumination,Delta,Now,View,BodyDemo]=Input;
        Hits.clear();
        Terrain.Water.clear();
        if constexpr (Arm==0)
        {
#include "control.inl"
        }
        else if constexpr (Arm==1)
        {
#include "below.inl"
        }
        else if constexpr (Arm==2)
        {
#include "fade.inl"
        }
        else
        {
#include "both.inl"
        }
    }
};
template<class T> bool Same(const std::vector<T>& A,const std::vector<T>& B)
{
    return A.size()==B.size() && (A.empty() || !std::memcmp(A.data(), B.data(), sizeof(T)*A.size()));
}
bool Same(FVector A,FVector B) {return !std::memcmp(&A,&B,sizeof(A));}
static_assert(sizeof(FVector)==24 && sizeof(Drop)==40 && sizeof(FColor)==4);

void Equal(const State& A,const State& B)
{
    assert(A.Raining==B.Raining && A.Active==B.Active && A.Rebuilds==B.Rebuilds);
    assert(A.ImpactStream.State==B.ImpactStream.State && A.NextShoulder==B.NextShoulder);
    assert(A.RainStats.SoilHits==B.RainStats.SoilHits && A.RainStats.PlayerHits==B.RainStats.PlayerHits);
    assert(Same<Drop>(A.Rain,B.Rain));
    assert(Same<FVector>(A.RainVertices,B.RainVertices) && Same<FColor>(A.RainColors,B.RainColors));
    assert(Same<FVector>(A.Terrain.Water,B.Terrain.Water));
    assert(A.Hits.size()==B.Hits.size() && A.Splashes.size()==B.Splashes.size());
    for (size_t i=0;i<A.Hits.size();++i)
        assert(Same(A.Hits[i].P,B.Hits[i].P) && A.Hits[i].Body==B.Hits[i].Body);
    for (size_t i=0;i<A.Splashes.size();++i)
    {
        const auto& L=A.Splashes[i];
        const auto& R=B.Splashes[i];
        assert(Same(L.P,R.P) && Same(L.V,R.V) && L.Age==R.Age && L.bBody==R.bBody &&
               L.Life==R.Life && L.Size==R.Size);
    }
}

Frame Input(int i,int hz,double& now,double Base)
{
    constexpr float Steps[]={.008f,.016f,.033f,.007f,.11f,.019f};
    const float Dt=hz ? 1.f/float(hz) : Steps[i%6];
    now+=Dt;
    const double Yaw=2.*now+(i%91>61 ? 2.8 : 0.);
    const double Pitch=.68*std::sin(4.*now);
    const double Angle=i%70<22 ? 39. : (i%70<45 ? 85. : 133.);
    constexpr float Levels[]={.02f,.6f,1.f,.13f,0.f,.003f,.92f,1.f,1.f};
    return {{340.*std::sin(1.9*now),280.*std::cos(1.7*now),Base+145.+160.*std::sin(5.*now)},
            {std::cos(Yaw)*std::cos(Pitch),std::sin(Yaw)*std::cos(Pitch),std::sin(Pitch)},
            {13.*std::cos(now),18.*std::sin(3.*now),0.},Levels[(i/9)%9],
            float(.5+.5*std::cos(now)),.73f,Dt,now,{Angle},i%31<17};
}

void Verify(bool Footsteps)
{
    int frames=0, wetFrames=0, ground=0, body=0, rebuilds=0;
    std::array<int,4> calls{};
    for (const int hz:{30,60,120,165,0})
    for (const int initial:{64,2048})
    {
        State S[4];
        const double Base=hz==60 ? 0. : (initial==64 ? -1200. : 537.);
        for (auto& A:S) {A.Initial=initial; A.Terrain.Base=Base;}
        double Time=0.;
        for (int i=0;i<(hz ? 2*hz : 120);++i)
        {
            auto F=Input(i,hz,Time,Base);
            // Force creation before growth. A stronger first shower may
            // fill the small buffer inside its very first submission.
            if (!i) F.Density=.003f;
            S[0].Simulate<0>(F); S[1].Simulate<1>(F); S[2].Simulate<2>(F); S[3].Simulate<3>(F);
            if (!i) assert(S[0].RainVertices.Num()==4*initial && S[0].Rebuilds==1);
            // Shared stream pressure only. A synthetic stride consumes the
            // ten random draws per emitted foot droplet from USpindrift.
            if (Footsteps && i%17==4)
            {
                for (int k=0;k<10*(1+i%38);++k)
                {
                    const float Draw=S[0].ImpactStream.FRand();
                    for (int j=1;j<4;++j) assert(S[j].ImpactStream.FRand()==Draw);
                }
            }
            for (int j=1;j<4;++j) Equal(S[0],S[j]);
            ++frames;
            if (S[0].Raining) ++wetFrames;
        }
        assert(S[0].Rain.size()==7200 && S[0].Rebuilds>=(initial==64 ? 2 : 1));
        for (int j=0;j<4;++j) calls[j]+=S[j].Terrain.Floors;
        ground+=S[0].RainStats.SoilHits;
        body+=S[0].RainStats.PlayerHits;
        rebuilds+=S[0].Rebuilds;
    }
    assert(ground>0 && body>0 && calls[0]>calls[1] && calls[0]>calls[2]);
    assert(calls[3]==calls[1]+calls[2]-calls[0]);
    std::printf("frames=%d rain_frames=%d soil=%d body=%d rebuilds=%d calls=%d/%d/%d/%d\n",
                frames,wetFrames,ground,body,rebuilds,calls[0],calls[1],calls[2],calls[3]);
}

volatile unsigned Sink;
template<int Arm> double Sample(const State& Warm,const std::array<Frame,32>& Frames)
{
    State A=Warm;
    using Clock=std::chrono::steady_clock;
    const auto Start=Clock::now();
    for (const auto& F:Frames) A.Simulate<Arm>(F);
    const auto End=Clock::now();
    Sink=A.ImpactStream.State^unsigned(A.Terrain.Floors)^A.RainColors[0].Bits^unsigned(A.Active);
    return std::chrono::duration<double,std::micro>(End-Start).count()/Frames.size();
}

template<int Arm> void Pairs()
{
    State Warm;
    double Time=0.;
    for (int i=0;i<48;++i) Warm.Simulate<0>(Input(i,60,Time,0.));
    std::array<Frame,32> Frames;
    for (int i=0;i<int(Frames.size());++i)
    {
        Frames[i]=Input(48+i,60,Time,0.);
        Frames[i].Density=1.f;
    }
    for (int i=-2;i<16;++i)
    {
        double A,B;
        if (i%2) {B=Sample<Arm>(Warm,Frames); A=Sample<0>(Warm,Frames);}
        else {A=Sample<0>(Warm,Frames); B=Sample<Arm>(Warm,Frames);}
        if (i>=0) std::printf("pair %d %.6f %.6f\n",i,A,B);
    }
}
int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    if (std::string_view(argv[1])=="verify") {Verify(false); Verify(true);}
    else if (std::string_view(argv[1])=="pairs") Pairs<3>();
    else if (std::string_view(argv[1])=="pairs-below") Pairs<1>();
    else if (std::string_view(argv[1])=="pairs-fade") Pairs<2>();
    else return 2;
    return 0;
}
