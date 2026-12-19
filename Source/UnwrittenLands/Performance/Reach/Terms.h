#pragma once

#include <bit>
#include <cstdint>

namespace Unwritten::Reach
{
// Element zero describes Path[0] -> Path[1]. Keep divisions in the
// original order. A rounded reciprocal can change a nearest-reach tie.
#if defined(_MSC_VER)
#pragma float_control(precise, on, push)
#endif
struct FTerms
{
    double X,Y,Length,TX,TY,Fall,Expansion;

    template<class Course>
    static FTerms Read(const Course& R,int I)
    {
        const auto& A=R.Path[I-1];
        const auto& B=R.Path[I];
        const double L=B.Along-A.Along;
        return {A.X,A.Y,L,(B.X-A.X)/L,(B.Y-A.Y)/L,(A.Z-B.Z)/L,
                (R.Width[I]-R.Width[I-1])/L};
    }
};
#if defined(_MSC_VER)
#pragma float_control(pop)
#endif

// Only for opt-in verification. Compare fields individually, including
// signed zero. Never depend on compiler padding or rounded log output.
template<class Vertex>
inline bool Same(const Vertex& A,const Vertex& B)
{
    const auto Equal=[](double X,double Y)
    {
        return std::bit_cast<std::uint64_t>(X)==std::bit_cast<std::uint64_t>(Y);
    };
    return Equal(A.Depth,B.Depth) && Equal(A.Along,B.Along) && Equal(A.Cross,B.Cross) &&
           Equal(A.VX,B.VX) && Equal(A.VY,B.VY) && Equal(A.Bed,B.Bed) &&
             Equal(A.Gravel,B.Gravel) && Equal(A.Wet,B.Wet) && Equal(A.Eddy,B.Eddy) && Equal(A.Impact,B.Impact);
}
}
