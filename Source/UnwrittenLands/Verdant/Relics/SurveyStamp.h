#pragma once
#include <bit>
#include <cstdint>

namespace Verdant::Relics
{
// Diagnostic only. Match the full precision reservation input, including
// hidden footprints, before considering a different placement order.
struct FSurveyStamp
{
    std::uint64_t Value=14695981039346656037ull;
    void Word(std::uint64_t V) { Value=(Value^V)*1099511628211ull; }
    void Number(double V) { Word(std::bit_cast<std::uint64_t>(V)); }
    void Disc(double X,double Y,double R) { Number(X); Number(Y); Number(R); }
    template<class Offer>
    static std::uint64_t Lip(const Offer& M)
    {
        FSurveyStamp Stamp;
        Stamp.Word(M.Id); Stamp.Word(M.TreeId); Stamp.Word(M.Key);
        Stamp.Number(M.X); Stamp.Number(M.Y); Stamp.Number(M.Z);
        Stamp.Number(M.OutX); Stamp.Number(M.OutY);
        return Stamp.Value;
    }
};
}
