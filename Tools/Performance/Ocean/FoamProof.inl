// Expand with FoamProof.py. Synthetic geometry, water and random inputs.
// Real 076 GroundWetness, SurfaceWater, SkirtLeg, step and spawn loops.
// Never compare struct padding. No Unreal ABI, allocation or timing claims.
#include "CoastRain.h"
#include "CoastFleck.h"
#include <array>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <vector>

using int32=std::int32_t;
using uint32=std::uint32_t;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d\n",__LINE__); std::exit(1); } } while(0)

namespace FMath
{
bool IsFinite(double V) { return std::isfinite(V); }
int CeilToInt(float V) { return int(std::ceil(V)); }
int RoundToInt(float V) { return int(std::floor(V+.5f)); }
int Clamp(int I,int A,int B) { return std::clamp(I,A,B); }
float Min(float A,float B) { return std::min(A,B); }
}

template<class T> struct TOptional : std::optional<T>
{
    using std::optional<T>::operator=;
    bool IsSet() const { return this->has_value(); }
    T GetValue() const { return this->value(); }
};

struct AIsland
{
    struct { struct { float Rain; } From,To;
             double InitialWetness,EndWetness,RainEpoch; float RainSeconds; } Climate{};
    // @DECL
    mutable unsigned Calls{};
    float GroundWetness(double ServerSeconds) const;
    double Query(double ServerSeconds,FFoamWetness* Foam,bool Use)
    {
        if (!Use)
        {
            // @BASIC
            return Wet;
        }
        // @REUSE
        return Wet;
    }
};
// @WETNESS

enum class EAllowShrinking { No };
template<class T> struct TList : std::vector<T>
{
    int Num() const { return int(this->size()); }
    bool IsEmpty() const { return this->empty(); }
    void Add(T V) { this->push_back(V); }
    void RemoveAtSwap(int I,int,EAllowShrinking) { (*this)[I]=this->back(); this->pop_back(); }
};

struct FVector
{
    double X{},Y{},Z{};
    static const FVector UpVector;
    double SizeSquared2D() const { return X*X+Y*Y; }
    FVector operator+(FVector V) const { return {X+V.X,Y+V.Y,Z+V.Z}; }
    FVector operator-(FVector V) const { return {X-V.X,Y-V.Y,Z-V.Z}; }
    FVector operator*(double S) const { return {X*S,Y*S,Z*S}; }
    FVector& operator+=(FVector V) { return *this=*this+V; }
    FVector GetSafeNormal2D() const
    {
        const auto L=std::sqrt(SizeSquared2D());
        return L>0. ? FVector{X/L,Y/L,0.} : FVector{};
    }
    FVector operator^(FVector V) const { return {Y*V.Z-Z*V.Y,Z*V.X-X*V.Z,X*V.Y-Y*V.X}; }
    static double DistSquared(FVector A,FVector B)
    {
        const auto D=A-B;
        return D.SizeSquared2D()+D.Z*D.Z;
    }
};
const FVector FVector::UpVector{0.,0.,1.};

// Repeatable stand-in stream, deliberately independent of Unreal RNG.
struct FStream
{
    uint32 State=90137,Draws{};
    float FRand()
    {
        ++Draws;
        State=State*1664525u+1013904223u;
        return float(State>>8)*(1.f/16777216.f);
    }
    float FRandRange(float A,float B) { return A+(B-A)*FRand(); }
    int RandRange(int A,int B) { return A+int(float(B-A+1)*FRand()); }
};

struct FTransport
{
    // @FIELDS
    TList<FFleck> Flecks;
    FStream FoamStream;
    uint32 NextFleck{};
    float SpawnCredit{};
    std::vector<std::uint64_t> Results;
    unsigned Samples{},Dry{},Hidden{},Survivors{};
    AIsland Island;

    void Tick(float Delta,double Now,bool Use,int Mode)
    {
        const float Density=Mode%2 ? .78f : 1.f;
        const FVector Eye{std::sin(Now)*290.,0.,100.};
        const std::array<FVector,4> Path{{{-700.,0.,0.},{-250.,40.,0.},{250.,0.,0.},{650.,-45.,0.}}};
        TList<int> Sources;
        for (int I=1;I<4;++I) Sources.Add(I);
        const struct { FVector TransformPosition(FVector P) const { return P; } } Pose{};
        if (Delta>.2f) { Flecks.clear(); SpawnCredit=0.f; }
        Results.clear();
        // @PASS
        auto Sample=[&](FVector& P,FVector& V,FVector& N)
        {
            ++Samples;
            if (Mode==0 || P.Y>168. || P.X>785.) { ++Dry; return false; }
            const double W=Island.Query(Now,&PassWetness,Use);
            Results.push_back(std::bit_cast<std::uint64_t>(W));
            P.Z=1.5+.01*P.Y+3.*W;
            if (P.Z<1. || (P.X*P.X+P.Y*P.Y<25.*25.)) return false;
            V={68.+11.*W,8.*std::sin(.005*P.X+W),0.};
            N=FVector::UpVector;
            return Coast::SkirtLeg(P.X-140.,P.Y-48.,11.,14.,-9.,1.,V.X,V.Y);
        };
        // @MOTION
        for (const auto& F:Flecks)
        {
            ++Survivors;
            if ((F.P.X-Eye.X)*(int(Now)%2 ? 1. : -1.)<20.) ++Hidden;
        }
    }
};

static bool Same(float A,float B)
{
    return std::bit_cast<uint32>(A)==std::bit_cast<uint32>(B);
}
static bool Same(FVector A,FVector B)
{
    const auto Bits=[](double V){ return std::bit_cast<std::uint64_t>(V); };
    return Bits(A.X)==Bits(B.X) && Bits(A.Y)==Bits(B.Y) && Bits(A.Z)==Bits(B.Z);
}
static void Compare(const FTransport& A,const FTransport& B)
{
    CHECK(A.Results==B.Results && A.Samples==B.Samples && A.Dry==B.Dry);
    CHECK(A.FoamStream.State==B.FoamStream.State && A.FoamStream.Draws==B.FoamStream.Draws);
    CHECK(A.NextFleck==B.NextFleck && Same(A.SpawnCredit,B.SpawnCredit));
    CHECK(A.Flecks.size()==B.Flecks.size() && A.Flecks.size()<=48);
    for (unsigned I=0;I<A.Flecks.size();++I)
    {
        const auto& X=A.Flecks[I];
        const auto& Y=B.Flecks[I];
        CHECK(Same(X.P,Y.P) && Same(X.Velocity,Y.Velocity) && Same(X.Normal,Y.Normal));
        CHECK(Same(X.Age,Y.Age) && Same(X.Life,Y.Life) && Same(X.Size,Y.Size));
        CHECK(Same(X.Skew,Y.Skew) && X.Id==Y.Id);
    }
}

int main()
{
    unsigned Baseline=0,Cached=0,Survivors=0,Hidden=0,Draws=0;
    for (int Mode=0;Mode<5;++Mode)
    {
        FTransport A,B;
        auto& C=A.Island.Climate;
        C.From.Rain=Mode==3 ? 1.f : 0.f;
        C.To.Rain=Mode==2 || Mode==4 ? 1.f : 0.f;
        C.RainSeconds=9.f;
        C.RainEpoch=Mode==1 ? -1. : 1.5;
        C.InitialWetness=Mode==3 ? .93 : .14;
        C.EndWetness=Coast::SurfaceWater(C.InitialWetness,C.From.Rain,C.To.Rain,9.,9.);
        B.Island.Climate=C;
        double Now=0.;
        for (int I=0;I<720;++I)
        {
            constexpr float Hitches[]{.05f,.051f,.1f,.101f,.15f,.151f,.2f,.201f};
            const float Dt=Mode==4 && I%50<8 ? Hitches[I%50] : 1.f/60.f;
            Now+=Dt;
            const auto Count=B.Island.Calls;
            A.Tick(Dt,Now,false,Mode);
            B.Tick(Dt,Now,true,Mode);
            Compare(A,B);
            CHECK(B.Island.Calls-Count==unsigned(!B.Results.empty()));
        }
        CHECK(A.Island.Calls==A.Samples-A.Dry);
        CHECK(Mode ? A.Island.Calls>B.Island.Calls && A.Hidden>0 : !A.Island.Calls && !B.Island.Calls);
        std::printf("mode %d queries %u skipped_dry %u stock %u trial %u ordered %u\n",
                    Mode,A.Samples,A.Dry,A.Island.Calls,B.Island.Calls,A.Survivors);
        Baseline+=A.Island.Calls;
        Cached+=B.Island.Calls;
        Survivors+=A.Survivors;
        Hidden+=A.Hidden;
        Draws+=A.FoamStream.Draws;
    }
    AIsland A,B;
    AIsland::FFoamWetness Foreign{&A,11.,{}};
    Foreign.Value=1.f;
    CHECK(B.Query(11.,&Foreign,true)==0. && A.Query(12.,&Foreign,true)==0.);
    CHECK(A.Calls==1 && B.Calls==1 && Foreign.Value.GetValue()==1.f);
    std::printf("PASS 3600 synthetic ticks, %u ordered states, %u behind threshold, %u draws, %u -> %u evaluations\n",
                Survivors,Hidden,Draws,Baseline,Cached);
}
