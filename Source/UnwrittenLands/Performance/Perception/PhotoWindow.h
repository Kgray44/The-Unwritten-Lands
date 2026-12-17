#pragma once

#include "Channels.h"
#include "ScreenBounds.h"
#include "../../Camera/GazeProjection.h"

// Optional game-thread consumer. No renderer, residency ownership, waits,
// shutter control or changes to Evaluate()'s normal world/player union.
namespace Unwritten::Perception
{
struct FPhotoSource
{
    std::uint64_t Epoch{}; // fresh for every world, controller or instrument replacement
    std::uint32_t Key{};
    Observatory::EViewRole Role{};
    bool operator==(const FPhotoSource&) const = default;
};

struct FPhotoStamp
{
    FPhotoSource Source{};
    std::uint64_t Frame{};
    std::uint32_t Generation{};
    int Width{}, Height{}; // current full-frame output, not internal raster
    bool operator==(const FPhotoStamp&) const = default;
};

struct FPhotoRegion
{
    std::uint64_t Ordinal{}; // unique O02 reservation within this snapshot
    FBounds Box{};
    FMask Indirect{}, Resident{}; // measured active dependencies at requested detail
    bool IndirectKnown{}, DetailVerified{};
};

struct FPhotoSurvey
{
    FPhotoStamp Stamp{};
    std::span<const FPhotoRegion> Regions;
    bool FullFrameMono{}, Complete{}, Admitted{};
};

struct FPhotoAdvice
{
    // Covered is a local diagnostic only. Stock capture checks always apply.
    enum class EState { Stock, Preview, Covered };
    EState State{};
    FPhotoStamp Stamp{};
    FMask Required{}, Missing{};
    std::uint64_t CurrentPixels{}, PredictedPixels{}; // largest projected box in each view
    std::uint64_t Candidate{}; // at most one optional offer to shared budgeting
    double Until{}; // expire the offer at the next frame or this time, whichever is first
};

class FPhotoWindow
{
    const FPhotoSource Owner;
    std::uint32_t Generation{};
    std::uint64_t Received{}, Capture{}, LastFrame{};
    double LastTime{}, Expires{}, WarmUntil{}, Desired{};
    int Width{}, Height{};
    bool Active{}, Capturing{}, Raising{};

    bool Advance(double Now,std::uint64_t Frame)
    {
        if (!(std::isfinite(Now) && Now>=LastTime) || !Frame || Frame<LastFrame)
        {
            Cancel();
            return false;
        }
        LastTime=Now;
        LastFrame=Frame;
        if (Now>=Expires) Active=false;
        return true;
    }

    static std::uint64_t Pixels(const FScreenBounds& B,int W,int H)
    {
        const auto X=std::ceil(B.Right*W)-std::floor(B.Left*W);
        const auto Y=std::ceil(B.Bottom*H)-std::floor(B.Top*H);
        return std::uint64_t(X)*std::uint64_t(Y);
    }

public:
    explicit FPhotoWindow(FPhotoSource Source) : Owner(Source) {}
    void Cancel() { Active=false; WarmUntil=0.; Capture=0; }
    bool Open(double Now,std::uint64_t Frame) { return Advance(Now,Frame) && Active; }
    FPhotoStamp Stamp() const { return Active ? FPhotoStamp{Owner,LastFrame,Generation,Width,Height} : FPhotoStamp{}; }

    // Compare the actual, unjittered main family before trusting the pair.
    // A modified projection (including a late crop) simply loses advice.
    template<typename Matrix>
    static bool Matches(const FreeGaze::FViewPair& Pair,const Matrix& WorldCmToClip)
    {
        if (!Pair.Current.Frustum.Valid || Pair.Cut) return false;
        for (int R=0;R<4;++R)
            for (int C=0;C<4;++C)
            {
                const double A=Pair.Current.MetresToClip[R][C];
                const double B=WorldCmToClip[R][C]*(R==3 ? 1. : 100.);
                if (!std::isfinite(A) || !std::isfinite(B) ||
                    std::abs(A-B)>1.e-10*(1.+std::abs(A))) return false;
            }
        return true;
    }

    // Direct synchronous UFieldCamera::OnFieldViewIntent only. Generation
    // identifies a raise, not a pose or a print. Rebind on counter wrap.
    template<typename FieldIntent>
    bool Receive(FPhotoSource From,const FieldIntent& Hint,double Now,std::uint64_t Frame)
    {
        using Role=Observatory::EViewRole;
        if (From!=Owner || !Owner.Epoch || !Owner.Key ||
            (Owner.Role!=Role::Host && Owner.Role!=Role::Peer) ||
            !Hint.Generation || Hint.Generation<Generation) return false;
        const bool New=Hint.Generation>Generation;
        if (New)
        {
            Cancel();
            Generation=Hint.Generation;
            Capturing=false;
        }
        if (!Advance(Now,Frame) || Hint.Released || (!New && !Active))
        {
            Cancel();
            return false;
        }
        const int W=Hint.Output.X, H=Hint.Output.Y;
        if (W<=0 || H<=0 || W>8192 || H>8192 || std::int64_t(W)*H>9*1024*1024 ||
            (!New && (W!=Width || H!=Height)) || !(Hint.ExpiresAt>Now && Hint.ExpiresAt<=Now+.35) ||
            !(Hint.DesiredHorizontal>0. && Hint.DesiredHorizontal<180.))
        {
            Cancel();
            return false;
        }
        Active=true;
        Received=Frame;
        Width=W;
        Height=H;
        Expires=Hint.ExpiresAt;
        if (New) WarmUntil=Expires; // a 150 ms refresh cannot extend speculation
        Desired=Hint.DesiredHorizontal;
        Raising=Hint.Raising;
        if (!Hint.Capturing) Capture=0;
        else if (!Capturing) Capture=Frame; // later verification ticks are not shutters
        Capturing=Hint.Capturing;
        return true;
    }

    // Call once after cache commit. Use the unmodified FGazeIntent and pair
    // from the same successful ReadFrusta call. Cancel on lost ownership.
    template<typename GazeIntent>
    FPhotoAdvice Review(const GazeIntent& Gaze,const FreeGaze::FViewPair& Pair,
                        const FPhotoSurvey& Survey,double Now,std::uint64_t Frame)
    {
        if (Survey.Stamp.Source!=Owner || Survey.Stamp.Generation!=Generation) return {};
        if (!Advance(Now,Frame) || !Active) return {};
        if (Pair.Cut || Gaze.bCut || !Survey.FullFrameMono || Survey.Stamp.Frame!=Frame ||
            Pair.Frame!=Frame || Gaze.Current.Frame!=Frame || Gaze.Predicted.Frame!=Frame ||
            Survey.Stamp.Width!=Width || Survey.Stamp.Height!=Height ||
            (Gaze.bEquipment && (Gaze.OutputPixels.X!=Width || Gaze.OutputPixels.Y!=Height)))
        {
            Cancel();
            return {};
        }
        if (!Gaze.bEquipment || Gaze.Current.bObstructed || !Survey.Admitted ||
            Survey.Regions.empty() || Survey.Regions.size()>32) return {};
        const auto& A=Pair.Current;
        const auto& B=Pair.Predicted;
        if (!A.Frustum.Valid || !B.Frustum.Valid || !A.EyeMetres.Valid() || !B.EyeMetres.Valid()) return {};
        const FScreenCamera Current(A.MetresToClip,Frame,Owner.Key,Owner.Role);
        const FScreenCamera Future(B.MetresToClip,Frame,Owner.Key,Owner.Role);
        const FView View{A.Frustum,A.EyeMetres,{},0,false};
        FInputs In{};
        In.Views=std::span<const FView>(&View,1);
        FPhotoAdvice Out{};
        Out.Stamp=Survey.Stamp;
        bool Known=Survey.Complete, Verified=true;
        std::uint64_t Best{},Previous{};
        for (const auto& Region:Survey.Regions)
        {
            if (Region.Ordinal<=Previous || !Region.Box.Valid() || (Region.Indirect&~Lighting)) return {};
            Previous=Region.Ordinal;
            In.IndirectKnown=Region.IndirectKnown;
            In.IndirectMask=Region.Indirect;
            const auto Demand=Evaluate(Region.Box,In);
            constexpr auto Logical=Bit(EChannel::Canonical)|Bit(EChannel::Abstract);
            const auto Need=Demand.Required&~Logical;
            Out.Required|=Need;
            Out.Missing|=Need&~Region.Resident;
            if (!Region.IndirectKnown) Known=false;
            if (Need && !Region.DetailVerified) Verified=false;
            std::uint64_t Area{};
            if (Demand.DirectViews)
            {
                const auto Box=Current.Project(Region.Box);
                if (!Box) return {};
                Area=Pixels(*Box,Width,Height);
                Out.CurrentPixels=(std::max)(Out.CurrentPixels,Area);
            }
            if (B.Frustum.Potential(Region.Box))
            {
                const auto Box=Future.Project(Region.Box);
                if (!Box) return {};
                const auto Next=Pixels(*Box,Width,Height);
                Out.PredictedPixels=(std::max)(Out.PredictedPixels,Next);
                Area=(std::max)(Area,Next);
            }
            // Ranking only. Indirect dependencies remain protected separately.
            if (Area>Best && (!Region.DetailVerified || !(Region.Resident&Bit(EChannel::Visual))))
            {
                Best=Area;
                Out.Candidate=Region.Ordinal;
            }
        }
        if (Capturing)
        {
            Out.Candidate=0;
            if (Capture==Frame && Received==Frame && !Raising && Known && Verified && !Out.Missing &&
                Out.CurrentPixels && std::abs(Gaze.Current.HorizontalFov-Desired)<=.05)
                Out.State=FPhotoAdvice::EState::Covered;
        }
        else
        {
            Out.State=FPhotoAdvice::EState::Preview;
            if (!Known || Now>=WarmUntil) Out.Candidate=0;
            if (Out.Candidate) Out.Until=(std::min)(Expires,WarmUntil);
        }
        return Out;
    }
};
}
