// Standalone replay against Core's actual island inputs and native seam checks.
#include "Stock.h"
#include "ShoreGrid.h"
#include <array>
#include <bit>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <string_view>
#include <vector>

namespace
{
bool Timing=false;
std::array<int,256> Scratch;
struct Call
{
    char Op;
    int A,B,C;
    std::uint64_t Bits;
    bool operator==(const Call&) const = default;
};

enum class Path { Stock, Generic, Rows };

template<int W,Path Mode,class Depth,class Insert,class Emit>
void Run(const std::vector<int>& Indices,Depth Read,Insert Add,Emit Output)
{
    const int Count=int(Indices.size());
    if constexpr (Mode==Path::Rows)
    {
        if (Coast::ShoreRowOrder<W>(Indices.data(),Count))
        {
            std::vector<int> Row(W-1,-1);
            Coast::ShoreRows<W>(5.,Row.data(),Read,Add,Output);
            return;
        }
    }
    std::vector<int> Full(3*W*W,-1);
    if constexpr (Mode==Path::Stock)
        Stock::ShoreGrid<W>(Indices.data(),Count,5.,Full.data(),Read,Add,Output);
    else
        Coast::ShoreGrid<W>(Indices.data(),Count,5.,Full.data(),Read,Add,Output);
}

template<int W,Path Mode,class Depth>
std::vector<Call> Transcript(const std::vector<int>& Base,Depth Sample)
{
    std::vector<Call> All;
    All.reserve(12*W*W);
    int Next=W*W;
    auto Read=[&](int I)
    {
        assert(I>=0 && I<W*W);
        const double V=Sample(I);
        All.push_back({'d',I,0,0,std::bit_cast<std::uint64_t>(V)});
        return V;
    };
    auto Add=[&](int A,int B,double D)
    {
        assert(A<B);
        All.push_back({'m',A,B,Next,std::bit_cast<std::uint64_t>(D)});
        return Next++;
    };
    auto Output=[&](int A,int B,int C){All.push_back({'f',A,B,C,0});};
    Run<W,Mode>(Base,Read,Add,Output);
    return All;
}

template<int W,class Depth>
void Verify(const std::vector<int>& Base,Depth Read,unsigned Seed)
{
    static_assert(W==257 && sizeof(int)==4);
    const int Count=int(Base.size());
    assert(Coast::ShoreRowOrder<W>(Base.data(),Count));
    assert(!Coast::ShoreRowOrder<W>(nullptr,Count));
    assert(!Coast::ShoreRowOrder<W>(Base.data(),Count-3));
    {
        const auto Reference=Transcript<W,Path::Stock>(Base,Read);
        assert((Reference==Transcript<W,Path::Generic>(Base,Read)));
        assert((Reference==Transcript<W,Path::Rows>(Base,Read)));
        std::printf("PASS seed %u calls=%zu full=%zu row=%zu bytes\n",Seed,Reference.size(),
                    sizeof(int)*3*W*W,sizeof(int)*(W-1));
    }
    // Corrupt only the ordering of the final pair. Generic topology stays
    // valid and the selected trial must fall back before emitting a prefix.
    auto Other=Base;
    std::rotate(Other.end()-6,Other.end()-3,Other.end());
    assert(!Coast::ShoreRowOrder<W>(Other.data(),Count));
    assert((Transcript<W,Path::Stock>(Other,Read)==Transcript<W,Path::Rows>(Other,Read)));
}

volatile double Sink;
template<int W,Path Mode,class Depth>
__declspec(noinline) double Measure(const std::vector<int>& Base,Depth Read)
{
    using Clock=std::chrono::steady_clock;
    std::vector<std::array<int,3>> Faces;
    std::vector<std::array<double,3>> Points;
    Faces.reserve(8*W*W);
    Points.reserve(3*W*W);
    auto Add=[&](int A,int B,double D)
    {
        Points.push_back({double(A),double(B),D});
        return W*W+int(Points.size())-1;
    };
    auto Output=[&](int A,int B,int C){Faces.push_back({A,B,C});};
    const auto Start=Clock::now();
    Run<W,Mode>(Base,Read,Add,Output);
    const auto End=Clock::now();
    double Sum=0.;
    for (const auto& V:Points) Sum+=V[0]+V[1]+V[2];
    for (const auto& V:Faces) Sum+=V[0]+V[1]+V[2];
    Sink=Sum;
    return std::chrono::duration<double,std::milli>(End-Start).count();
}

template<int W,class Depth>
void Benchmark(const std::vector<int>& Base,Depth Read,unsigned Seed)
{
    std::printf("case %u first pass\n",Seed);
    for (int I=-2;I<12;++I)
    {
        double A,B;
        if (I%2) {B=Measure<W,Path::Rows>(Base,Read); A=Measure<W,Path::Stock>(Base,Read);}
        else {A=Measure<W,Path::Stock>(Base,Read); B=Measure<W,Path::Rows>(Base,Read);}
        if (I>=0) std::printf("pair %d %.9f %.9f\n",I,A,B);
    }
}
}

#include "Fixture.inl"

int main(int argc,char** argv)
{
    if (argc!=2) return 2;
    Timing=std::string_view(argv[1])=="--pairs";
    if (!Timing && std::string_view(argv[1])!="--verify") return 2;
    NativeTests();
}
