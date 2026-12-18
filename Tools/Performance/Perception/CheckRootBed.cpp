// Portable synthetic checks for the reviewed solo height-only path in c633a31.
// Generate RootBed.inl with BedFixture.py in a temporary include directory.
// These shims make backing reads observable. No engine ABI or timing claim.
#include "../../../Source/UnwrittenLands/CoastRill.h"
#include "../../../Source/UnwrittenLands/CoastRoots.h"
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <map>

namespace
{
using int32=std::int32_t;
using uint32=std::uint32_t;
constexpr int32 MIN_int32=std::numeric_limits<int32>::min();
struct FIntPoint
{
    int32 X,Y;
    auto operator<=>(const FIntPoint&) const = default;
};
struct FVector4f { float X,Y,Z,W; };
template<class Key,class Value>
struct TMap
{
    std::map<Key,Value> Items;
    mutable int Reads=0;
    const Value* Find(Key K) const
    {
        ++Reads;
        const auto I=Items.find(K);
        return I==Items.end() ? nullptr : &I->second;
    }
};
#include "RootBed.inl"

using Nodes=TMap<FIntPoint,FVector4f>;
void Require(bool OK,int Line)
{
    if (!OK)
    {
        std::fprintf(stderr,"Bed mismatch at line %d\n",Line);
        std::exit(1);
    }
}
#define CHECK(Condition) Require((Condition),__LINE__)

bool Stock(const Nodes& Grid,const Coast::RillTriangle& F,double& Height)
{
    // Creek.cpp BedAt after bounds checks, no Previous, normal or stream.
    const auto* A=Grid.Find({F.X,F.Y});
    if (!A) return false;
    const auto* B=Grid.Find({F.X+F.Step,F.Y});
    const auto* C=Grid.Find({F.X,F.Y+F.Step});
    if (!B || !C) return false;
    const double HA=A->W-A->X,HB=B->W-B->X,HC=C->W-C->X;
    Height=F.At(HA,HB,HC);
    return true;
}
bool Same(double A,double B)
{
    return std::bit_cast<std::uint64_t>(A)==std::bit_cast<std::uint64_t>(B);
}
struct Run
{
    Nodes Grid;
    FRootBed Bed;
    int Hits=0,Misses=0,Direct=0,Backing=0;

    double Compare(double X,double Y)
    {
        const auto F=Coast::RillFace(X,Y);
        double A=-9876.5,B=A;
        Grid.Reads=0;
        const bool Found=Stock(Grid,F,A);
        Direct+=Grid.Reads;
        Grid.Reads=0;
        const bool Hit=Bed.Sample(Grid,F,B);
        Backing+=Grid.Reads;
        CHECK(Found==Hit && Same(A,B));
        if (Hit) ++Hits;
        else ++Misses;
        return Hit ? B : -12.; // Fixed surrogate floor after a miss.
    }
};

void CheckMisses()
{
    for (int Mask=0;Mask<8;++Mask)
    {
        Run R;
        const FIntPoint Keys[]={{-1,-1},{0,-1},{-1,0}};
        for (int I=0;I<3;++I)
            if (Mask&(1<<I)) R.Grid.Items[Keys[I]]={.011f,0,0,17.f};
        R.Compare(-1.,-1.); // The zero-weight corners must still exist.
        const int After=R.Backing;
        R.Compare(-1.,-1.);
        CHECK(After==R.Backing && R.Hits==(Mask==7 ? 2 : 0));
    }
    Run R;
    for (int X:{-17,-1,15})
        R.Grid.Items[{X,-3}]={0,0,0,float(X)};
    for (int X:{-17,-1,15,-17})
    {
        CHECK(R.Bed.Find(R.Grid,X,-3)->W==float(X));
        CHECK(!R.Bed.Find(R.Grid,X,13));
        const int Before=R.Grid.Reads;
        CHECK(!R.Bed.Find(R.Grid,X,13) && Before==R.Grid.Reads);
    }
    CHECK(R.Grid.Reads==8);
}

struct Vec
{
    double X,Y,Z;
    Vec operator+(Vec B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    Vec operator*(double S) const { return {X*S,Y*S,Z*S}; }
};
void CheckHull(Run& R)
{
    const Vec Base{-11.,-7.,18.},Across{.88,.4,.16},Along{-.4,.88,-.07};
    constexpr double Pitch=25.;
    auto Gap=[&](double Scale,double Sink)
    {
        const Vec Origin=Base+Vec{0.,0.,-Sink};
        const double StockGap=Coast::MarramSeat(Origin,Across*Scale,Along*Scale,Pitch,[&](double X,double Y){
            double Z;
            return Stock(R.Grid,Coast::RillFace(X/Pitch,Y/Pitch),Z) ? Z : -12.;
        });
        const double Local=Coast::MarramSeat(Origin,Across*Scale,Along*Scale,Pitch,[&](double X,double Y){
            return R.Compare(X/Pitch,Y/Pitch);
        });
        CHECK(Same(StockGap,Local));
        return Local;
    };
    const double First=Gap(1.,0.);
    CHECK(First>4.);
    const double Scale=std::clamp(10./(7.+First),.24,.9);
    const double Second=Gap(Scale,0.);
    CHECK(Second>0. && Second!=First && Gap(Scale,Second)<1.e-10);
}

void Sweep(bool Holes)
{
    Run R;
    for (int Y=-20;Y<=20;++Y)
    for (int X=-20;X<=20;++X)
    {
        if (Holes && (X-2*Y)%7==0) continue;
        R.Grid.Items[{X,Y}]={.013f*float(X-2*Y),0,0,5.237f+.17f*float(2*X+Y)};
    }
    for (int J=-21;J<=21;++J)
    for (int I=-21;I<=21;++I)
    for (double X:{double(I),I+.25,I+.75})
    {
        const double Y=J+1.-(X-I);
        for (double B:{std::nextafter(Y,Y-1.),Y,std::nextafter(Y,Y+1.),double(J)})
            R.Compare(X,B);
    }
    CheckHull(R);
    CHECK(R.Hits && R.Misses && R.Direct>R.Backing && R.Backing>0);
    std::printf("sparse=%d hits=%d misses=%d direct=%d backing=%d shim_bytes=%zu\n",
        int(Holes),R.Hits,R.Misses,R.Direct,R.Backing,sizeof(R.Bed));
}
}

int main()
{
    CheckMisses();
    Sweep(false);
    Sweep(true);
}
