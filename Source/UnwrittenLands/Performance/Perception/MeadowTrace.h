#pragma once

#include "Channels.h"
#include "../Observatory/ViewInterval.h"

namespace Unwritten::Perception
{
// Only registered, populated grass HISM bounds. Repeated counts across
// frames are component observations, never unique assets, draws or pixels.
struct FMeadowRow
{
    std::uint64_t Frame{}, Instances{};
    std::uint32_t ViewKey{}, Outside{}, Potential{}, Unknown{};
    double Microseconds{};

    void Add(const FProjection& Camera, const FBounds& Box, std::uint32_t Population)
    {
        Instances+=Population;
        if (!Camera.Valid || !Box.Valid()) ++Unknown;
        else if (Camera.Potential(Box)) ++Potential;
        else ++Outside;
    }

    FSnapshot Snapshot(const Observatory::FViewSample& View, bool Clean) const
    {
        FSnapshot S;
        S.Photograph=Clean;
        if (View.Frame!=Frame || View.ViewKey!=ViewKey ||
            !std::isfinite(Microseconds) || Microseconds<0.) return S;
        S.Reference=View;
        S.SampleFrame=Frame;
        S.Outside=Outside;
        S.Potential=Potential;
        S.Unknown=Unknown;
        S.Considered=S.Outside+S.Potential+S.Unknown;
        S.Components=S.Considered;
        S.TraversalUs=Microseconds;
        S.Complete=true;
        return S;
    }
};

struct FMeadowSummary
{
    std::uint64_t Instances{}, Components{}, Outside{}, Potential{}, Unknown{};
    double TotalUs{}, MaxUs{};
    std::uint32_t Samples{}, Empty{};
};

class FMeadowTrace
{
    using FViews=Observatory::FViewJournal;
    std::array<FMeadowRow,FViews::Capacity> Slots{};
    std::uint32_t Rows{};
    bool Failed{};

public:
    static constexpr unsigned ComponentLimit=512;
    bool Available() const { return !Failed && Rows<Slots.size(); }
    void Reject() { Failed=true; }

    void Append(FMeadowRow Row)
    {
        const auto N=std::uint64_t(Row.Outside)+Row.Potential+Row.Unknown;
        if (!Available() || (Rows && Slots[Rows-1].Frame>=Row.Frame) ||
            N>ComponentLimit || Row.Instances<N || (!N && Row.Instances) ||
            !std::isfinite(Row.Microseconds) || Row.Microseconds<0.)
            return Reject();
        Slots[Rows++]=Row;
    }

    // Read on GT only, after the independent O00 interval completed. Merge
    // monotonically by full tick and role-specific view key, never by modulo.
    std::optional<FMeadowSummary> Finish(const FViews& Views, std::uint64_t Start,
                                         std::uint32_t Raw) const
    {
        constexpr auto Trim=Observatory::FViewInterval::Trim;
        if (Failed || Raw<=2*Trim || Raw>Observatory::FViewInterval::MaxRows ||
            Start>(std::numeric_limits<std::uint64_t>::max)()-Raw) return {};
        const auto First=Start+Trim, End=Start+Raw-Trim;
        if (Views.Read(First,End).Status!=Observatory::EViewStatus::Complete) return {};
        std::uint32_t G=0, R=0;
        while (G<Rows && Slots[G].Frame<First) ++G;
        Observatory::FViewSample Ref;
        while (Views.Copy(R,Ref) && Ref.Frame<First) ++R;
        FMeadowSummary Result;
        for (auto Frame=First;Frame<End;++Frame,++G,++R)
        {
            if (G>=Rows || Slots[G].Frame!=Frame || !Views.Copy(R,Ref)) return {};
            const auto& Row=Slots[G];
            const auto S=Row.Snapshot(Ref,true);
            if (!S.Complete) return {};
            Result.Instances+=Row.Instances;
            Result.Components+=S.Considered;
            Result.Outside+=S.Outside;
            Result.Potential+=S.Potential;
            Result.Unknown+=S.Unknown;
            Result.TotalUs+=Row.Microseconds;
            Result.MaxUs=(std::max)(Result.MaxUs,Row.Microseconds);
            ++Result.Samples;
            if (!S.Considered) ++Result.Empty;
        }
        if (G>=Rows || Slots[G].Frame<End || !std::isfinite(Result.TotalUs)) return {};
        return Result;
    }
};
}
