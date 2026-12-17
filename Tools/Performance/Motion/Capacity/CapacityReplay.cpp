// Compile both growth blocks from Rainfall.cpp with size-only array stubs.
// No allocator, Unreal component, rendering, timing or RNG is simulated here.
#include <algorithm>
#include <cassert>
#include <cstdio>

#ifdef NDEBUG
#error Assertions required for this probe
#endif
#define UE_BUILD_DEVELOPMENT 1
using int32 = int;
constexpr int Capacity=7200+448;
namespace FMath
{
constexpr int Max(int A,int B) { return std::max(A,B); }
constexpr int Min(int A,int B) { return std::min(A,B); }
}
struct Buffer
{
    int Size;
    int Num() const { return Size; }
    void SetNumUninitialized(int N)
    {
        assert(N>Size && N<=4*Capacity && N%4==0);
        Size=N;
    }
};
#include "CapacityTrial.h"

struct Section
{
    Buffer P, C;
    int Previous=0, Creates=0;
    explicit Section(int Quads) : P{Quads*4}, C{Quads*4} {}
    template<bool Trial>
    void Quad(int Written)
    {
        Append<Trial>(Written,P,C);
        assert(P.Num()==C.Num() && Written+4<=P.Num());
    }
    void Finish()
    {
        Creates+=Previous!=P.Num();
        Previous=P.Num();
    }
};

void Compare(const Section& A,const Section& B,int Quads)
{
    const int N=Quads*4;
    assert(B.P.Num()>=N && B.P.Num()<=A.P.Num());
    assert((A.P.Num()>N)==(B.P.Num()>N)); // Eye anchor is present in both or neither.
    assert(A.P.Num()==B.P.Num() || (A.P.Num()==8192 && B.P.Num()==6144 && Quads<1536));
}

int main()
{
    // Every prefix represents a different first-frame demand. Include both
    // production starts and the editor-only forced growth override.
    int Tests=0;
    for (bool Small : {false,true})
    for (bool Compact : {false,true})
    {
        Section A(Small ? 64 : 2048), B(Small ? 64 : (Compact ? CompactQuads : 2048));
        for (int Q=0; Q<=Capacity; ++Q)
        {
            if (Q)
            {
                A.Quad<false>(4*(Q-1));
                B.Quad<true>(4*(Q-1));
            }
            Compare(A,B,Q);
            if (Small || !Compact || Q>=1536) assert(A.P.Num()==B.P.Num());
            else assert(B.P.Num()==6144 && A.P.Num()==8192);
            ++Tests;
        }
    }
    Section A(2048),B(CompactQuads);
    for (int Q : {0,4,1253,1438,1535,1536,1537,0,7,2048,2049,4096,4097,7648,1,0})
    {
        for (int J=0; J<Q; ++J)
        {
            A.Quad<false>(4*J);
            B.Quad<true>(4*J);
        }
        A.Finish();
        B.Finish();
        Compare(A,B,Q);
        if (Q==1535) assert(B.P.Num()==6144);
        if (Q==1536) assert(B.P.Num()==8192);
        assert(B.Creates>=A.Creates && B.Creates<=A.Creates+1);
    }
    assert(A.Creates==3 && B.Creates==4);
    std::printf("PASS prefixes=%d stock_creates=%d compact_creates=%d\n",Tests,A.Creates,B.Creates);
}
