#pragma once
#include "WorkshopLines.h"

namespace WayfinderII::Jig
{
// Movement is measured in viewport pixels relative to the pressed point.
// Once the threshold is crossed, returning to the origin cannot click a control.
struct PointerPull
{
    enum class Phase { Idle, Pending, Crossed, Moving, Drop };
    Phase State=Phase::Idle;
    double Threshold2=0.;
    constexpr void Begin(double Width,double Height)
    {
        const double Scale=std::clamp((std::min)(Width/960.,Height/540.),.75,4.);
        Threshold2=36.*Scale*Scale;
        State=Phase::Pending;
    }
    constexpr void Motion(double X,double Y)
    {
        if (State==Phase::Pending && X*X+Y*Y>=Threshold2) State=Phase::Crossed;
    }
    constexpr bool Held() const {return State!=Phase::Idle;}
    constexpr bool Dragging() const {return Held() && State!=Phase::Pending;}
    constexpr bool Released() const {return State==Phase::Drop;}
    constexpr bool StartMove()
    {
        if (State!=Phase::Crossed) return false;
        State=Phase::Moving;
        return true;
    }
    constexpr bool Drop()
    {
        if (State!=Phase::Moving) return false;
        State=Phase::Drop;
        return true;
    }
    constexpr void Cancel() {State=Phase::Idle;}
};

// Local centimetres, supplied by deprojecting the owning player's cursor
// or reticle into the station. A parallel or backwards ray has no target.
struct Sight
{
    Vec Eye,Direction;
    std::optional<Vec> AtDepth(double X) const
    {
        if (!(std::abs(Direction.X)>1.e-6)) return {};
        const double T=(X-Eye.X)/Direction.X;
        const auto P=Eye+Direction*T;
        if (!(T>0.) || !std::isfinite(P.Norm())) return {};
        return P;
    }
};

// The host's visible part hit selects the actual component, including when
// two shafts overlap on screen. Align the grab to its original depth plane.
struct Grip
{
    Model::Stamp Seen;
    Part Start;
    Vec Grab;
    static std::optional<Grip> Take(const Model::Snapshot& S,Model::Id Visible,Sight Ray)
    {
        if (S.Write.Status!=Model::Result::Available) return {};
        const auto Pick=S.Inspect(Visible);
        if (Pick.State.Status!=Model::Result::Available) return {};
        const auto Point=Ray.AtDepth(Pick.Shape.Pos.X);
        if (!Point) return {};
        return Grip{S.Seen,Pick.Shape,*Point};
    }
    // Never accumulate cursor deltas into the snapped ghost. Free positioning
    // can be recovered exactly after testing one or more magnetic candidates.
    std::optional<Model::Placement> Move(const Model::Snapshot& S,Sight Ray,
        double DepthCm,double YawRadians,double TiltRadians,double SpinRadians) const
    {
        if (S.Write.Status!=Model::Result::Available || Seen!=S.Seen) return {};
        const auto Point=Ray.AtDepth(Start.Pos.X+DepthCm);
        if (!Point || !std::isfinite(YawRadians) || !std::isfinite(TiltRadians) || !std::isfinite(SpinRadians)) return {};
        auto P=Start;
        P.Pos=Start.Pos+(*Point-Grab);
        P.Yaw=std::remainder(Start.Yaw+YawRadians,Tau);
        P.Tilt=std::remainder(Start.Tilt+TiltRadians,Tau);
        P.Spin=std::remainder(Start.Spin+SpinRadians,Tau);
        return Model::Placement{P};
    }
};

// Keep every compatible and incompatible endpoint visible during routing.
// The caller supplies visibility and projects the same marks for picking.
struct LeadStart
{
    Model::Stamp Seen;
    Vec Origin;
    Model::Targets Ends;
    static std::optional<LeadStart> Take(const Model::Snapshot& S,Model::Id Which,int Pin)
    {
        if (S.Write.Status!=Model::Result::Available) return {};
        const auto Pick=S.Inspect(Which);
        for (int I=0;I<Pick.Sockets.Count;++I)
        {
            const auto& P=Pick.Sockets.Items[I];
            if (P.Type==Model::PortKind::Post && P.Pin==Pin && P.Accessible)
                return LeadStart{S.Seen,P.CentreCm,Model::Posts(S,Which,Pin)};
        }
        return {};
    }
    template<class Visible,class Paint>
    const Model::Targets::End* Aim(const Model::Snapshot& S,Sight Ray,Visible CanSee,Paint Line) const
    {
        if (Seen!=S.Seen || S.Write.Status!=Model::Result::Available || !CanSee(Origin)) return nullptr;
        const Model::Targets::End* Best=nullptr;
        double Depth=std::numeric_limits<double>::max();
        for (int I=0;I<Ends.Count;++I)
        {
            const auto& End=Ends.Items[I];
            const auto& W=End.Connection;
            const auto Index=S.Installed.Index(W.B);
            if (Index<0) continue;
            const auto& P=S.Installed.Parts[Index];
            const auto Post=P.Post(W.To);
            if (!CanSee(Post)) continue;
            const auto A=P.Side()*3.,B=P.Up()*3.;
            const auto Point=Ray.AtDepth(Post.X);
            const double Range=(Post-Ray.Eye).Norm();
            if (Point && (*Point-Post).Norm()<=4. && Range<Depth)
            {
                Depth=Range;
                Best=&End;
            }
            if (End.Match.Status==Model::Result::Available)
            {
                Line(Post-A,Post+B,Trace::Socket);
                Line(Post+B,Post+A,Trace::Socket);
                Line(Post+A,Post-B,Trace::Socket);
                Line(Post-B,Post-A,Trace::Socket);
            }
            else
            {
                Line(Post-A-B,Post+A+B,Trace::Blocked);
                Line(Post-A+B,Post+A-B,Trace::Blocked);
            }
        }
        if (Best)
        {
            const auto& W=Best->Connection;
            const auto End=S.Installed.Parts[S.Installed.Index(W.B)].Post(W.To);
            // Dashed guide only. The actual cable follows the returned lead.
            if (Best->Match.Status==Model::Result::Available)
                for (int I=0;I<16;I+=2) Line(Origin+(End-Origin)*(I/16.),Origin+(End-Origin)*((I+1)/16.),Trace::Near);
        }
        return Best;
    }
};
}
