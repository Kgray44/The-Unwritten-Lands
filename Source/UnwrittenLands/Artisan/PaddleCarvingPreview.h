#pragma once
#include "FirstPaddle.h"
#include <optional>
#include <algorithm>

namespace Artisan::PaddleCarvingPreview
{
// Read-only game carving preview, not inventory or tool authority.
// Coordinates in the original stock, in mm. Before the last pass the
// full-width throat is the bridge to the retained side strip.
struct Block
{
    std::int32_t X=0,Y=0,Length=0,Width=0,Depth=0;
    bool operator==(const Block&) const=default;
};
struct Surface
{
    std::array<Block,8> Parts{};
    std::size_t Count=0;
    std::int64_t Solid=0,Removed=0,Dry=0,Water=0,DryShavings=0,WetShavings=0;
    std::uint64_t WearPpm=0;
    bool operator==(const Surface&) const=default;
};
inline std::optional<Surface> Pare(const Billet& Oriented,bool Turn,std::uint8_t Pass,
                                   std::uint64_t EdgeVolume,bool OtherEdge=false)
{
    if (Pass>3 || EdgeVolume>1'000'000'000'000ULL || !ValidBillet(Oriented)) return {};
    const auto& B=Oriented;
    const auto P=DefaultPaddle(B);
    const auto Final=AssessPaddle(B,P,true);
    if (P.Count!=4 || Final.Status!=FitStatus::Ready || P.StripMm<=0) return {};
    Surface S;
    const auto Put=[&](Block Part){
        if (Turn)
        {
            Part.X=B.LengthMm-Part.X-Part.Length;
            Part.Y=B.WidthMm-Part.Y-Part.Width;
        }
        if (OtherEdge) Part.Y=B.WidthMm-Part.Y-Part.Width;
        S.Parts[S.Count++]=Part;
        S.Solid+=std::int64_t(Part.Length)*Part.Width*Part.Depth;
    };
    const auto Face=B.WidthMm-P.StripMm;
    std::int32_t X=0;
    for (std::size_t I=0;I<P.Count;++I)
    {
        const auto& A=P.Parts[I];
        const bool Cut=Pass==3 || (Pass>=1 && I>=2) || (Pass>=2 && I==0);
        if (Cut)
        {
            Put({X,(Face-A.WidthMm)/2,A.LengthMm,A.WidthMm,A.DepthMm});
            Put({X,Face,A.LengthMm,P.StripMm,B.DepthMm});
        }
        else Put({X,0,A.LengthMm,B.WidthMm,B.DepthMm});
        X+=A.LengthMm;
    }
    const auto Total=Volume(B),Water=WaterGrams(B);
    if (X!=B.LengthMm || S.Solid<=0 || S.Solid>Total) return {};
    S.Removed=Total-S.Solid;
    // Floor cumulative losses once, never round and add three independent
    // portions. The final physical plan owns all gram residuals.
    S.DryShavings=Pass==3 ? Final.DryWaste : B.DryGrams*S.Removed/Total;
    S.WetShavings=Pass==3 ? Final.WaterWaste : Water*S.Removed/Total;
    S.Dry=B.DryGrams-S.DryShavings;
    S.Water=Water-S.WetShavings;
    if (S.Dry<=0 || S.Water<0 || S.DryShavings>Final.DryWaste || S.WetShavings>Final.WaterWaste ||
        (Pass==3 && (S.Dry!=Final.DryOutput+Final.DryOffcut || S.Water!=Final.WaterOutput+Final.WaterOffcut)))
        return {};
    if (EdgeVolume)
        S.WearPpm=(std::uint64_t(S.Removed)*1'000'000+EdgeVolume-1)/EdgeVolume;
    return S;
}

// A presentation clock for one surveyed cut. No intermediate inventory,
// wear or dust. A separate runtime owner is required for any actual commit.
struct KnifeTravel
{
    std::int32_t Distance=0;
    std::int64_t Removed=0;
    bool Ready=false;
};

class KnifePass
{
    Surface From{},To{};
    std::int32_t Start=0,Span=0;
    std::optional<Surface> Dressed;
    std::int32_t BladeSpan=0,ThroatStart=0;
    static std::int64_t Left(const Surface& S,std::int32_t X)
    {
        std::int64_t Solid=0;
        for (std::size_t I=0;I<S.Count;++I)
        {
            const auto& P=S.Parts[I];
            Solid+=std::int64_t(std::clamp(X-P.X,0,P.Length))*P.Width*P.Depth;
        }
        return Solid;
    }
    std::int64_t Sweep(std::int32_t Distance) const
    {
        if (!Dressed) return Left(From,Start+Distance)-Left(To,Start+Distance);
        if (Distance<=BladeSpan) return Left(From,Start+Distance)-Left(*Dressed,Start+Distance);
        // In a turned layout the second stroke lies to the left of the
        // first. Transfer the knife to the throat without cutting across.
        const auto X=ThroatStart+Distance-BladeSpan;
        return Dressed->Removed-From.Removed+Left(*Dressed,X)-Left(To,X);
    }
public:
    static std::optional<KnifePass> Plan(const Billet& Oriented,bool Turn,bool OtherEdge,
        std::uint8_t Stage,std::uint64_t EdgeVolume,const Surface& Before,const Surface& After)
    {
        if (OtherEdge || Stage<1 || Stage>3) return {};
        const auto A=Pare(Oriented,Turn,std::uint8_t(Stage-1),EdgeVolume);
        const auto B=Pare(Oriented,Turn,Stage,EdgeVolume);
        if (!A || !B || Before!=*A || After!=*B || After.Removed<=Before.Removed) return {};
        const auto Pattern=DefaultPaddle(Oriented);
        const auto Blade=Pattern.Parts[0].LengthMm;
        const auto Neck=Blade+Pattern.Parts[1].LengthMm;
        const auto Low=Stage==1 ? Neck : Stage==2 ? 0 : Blade;
        const auto High=Stage==1 ? Oriented.LengthMm : Stage==2 ? Blade : Neck;
        KnifePass P;
        P.Start=Turn ? Oriented.LengthMm-High : Low;
        P.Span=High-Low;
        P.From=Before;
        P.To=After;
        if (P.Span<=0 || P.Sweep(0)!=0 || P.Sweep(P.Span)!=P.VolumeMm3()) return {};
        return P;
    }
    static std::optional<KnifePass> Finish(const Billet& Oriented,bool Turn,bool OtherEdge,
        std::uint64_t EdgeVolume,const Surface& Saved,const Surface& Blade,const Surface& Final)
    {
        if (!EdgeVolume || OtherEdge) return {};
        auto First=Plan(Oriented,Turn,OtherEdge,2,EdgeVolume,Saved,Blade);
        const auto Last=Plan(Oriented,Turn,OtherEdge,3,EdgeVolume,Blade,Final);
        if (!First || !Last) return {};
        First->Dressed=Blade;
        First->BladeSpan=First->Span;
        First->ThroatStart=Last->Start;
        First->Span+=Last->Span;
        First->To=Final;
        if (First->Sweep(First->BladeSpan)!=Blade.Removed-Saved.Removed ||
            First->Sweep(First->Span)!=First->VolumeMm3()) return {};
        return First;
    }
    const Surface* BladeFace() const {return Dressed ? &*Dressed : nullptr;}
    std::int32_t BladeMm() const {return BladeSpan;}
    std::int32_t LengthMm() const {return Span;}
    std::int64_t VolumeMm3() const {return To.Removed-From.Removed;}
    double Seconds() const {return (Dressed ? 1.30 : .65)+.0012*Span;}
    KnifeTravel At(double Time) const
    {
        if (!Span || !std::isfinite(Time) || Time<=0) return {};
        if (Time>=Seconds()) return {Span,VolumeMm3(),true};
        // Equal slices of time pare equal volumes. The wider grip and
        // slender shaft travel at different speeds, in either orientation.
        const auto Target=std::int64_t(double(VolumeMm3())*(Time/Seconds()));
        std::int32_t Lo=0,Hi=Span;
        while (Lo+1<Hi)
        {
            const auto Mid=(Lo+Hi)/2;
            if (Sweep(Mid)<=Target) Lo=Mid;
            else Hi=Mid;
        }
        return {Lo,Sweep(Lo),false};
    }
};
}
