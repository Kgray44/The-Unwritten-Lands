#pragma once
#include "WalkControl.h"

namespace Ingenuity::Forge::Spatial
{
// No editor focus, no generated contacts. This is the player's loose end
// while walking. The origin remains a real post of the closed installation.
struct WalkEnd
{
    Serial Binding=0;
    Stamp Seen{};
    Id Item=0;
    int Pin=-1;
    Vec At{};
    bool Current(const Workbench& W,Grant G) const
    {
        if (!Binding || !Item || Pin<0 || Pin>1 || Seen!=Detail::Mark(G,W.C)) return false;
        const auto& L=W.C.Built;
        const int I=L.Index(Item);
        return I>=0 && WireDetail::Accessible(L.Parts[I]) &&
            (At-L.Parts[I].Post(Pin)).Norm()<1.e-6 && Detail::Check(G,W.C,W.Blade,true).Status==Result::Available;
    }
};

struct WalkInstall : WalkControl
{
    enum class Tool {Handle,Upper,Bed,Start,Finish};
    Tool Mode=Tool::Handle;
    int Pin=-1;
    Serial Source=0;
    Stamp Seen{};
    bool PreviewRefused=false;
    bool SameDraft(const WalkInstall& Other) const
    {
        return Installing() && Item && Item==Other.Item && Mode==Other.Mode && Pin==Other.Pin &&
            Source==Other.Source && Seen==Other.Seen && (Target-Other.Target).Norm()<1.e-6;
    }
    bool Installing() const {return Mode==Tool::Upper || Mode==Tool::Bed || Mode==Tool::Finish;}
    const char* Verb() const
    {
        if (Mode==Tool::Bed) return "Fit lower limit";
        if (Mode==Tool::Upper) return "Fit upper limit";
        if (Mode==Tool::Start) return "Start wire";
        if (Mode==Tool::Finish) return "Attach wire";
        return WalkControl::Verb();
    }
    bool Same(const WalkInstall& Other) const
    {
        return Mode==Other.Mode && Pin==Other.Pin && Source==Other.Source &&
            (Mode==Tool::Handle || (Seen==Other.Seen && (Target-Other.Target).Norm()<1.e-6)) &&
            WalkControl::Same(Other);
    }
    static bool Reach(const Layout& L,Vec Eye,Vec Camera,Vec Point,Id Ignore)
    {
        return (Point-Eye).Norm()<=250. && Clear(L,Eye,Point,Ignore) && Clear(L,Camera,Point,Ignore);
    }
    static WalkInstall Aim(const Workbench& W,Grant G,Vec Eye,Vec Camera,Vec Direction,const WalkEnd& End)
    {
        WalkInstall Out;
        if (G.Mode!=Access::Edit || !G.Installation || !G.Binding ||
            !(Eye.X<=-110. && Eye.X>=-405. && Camera.X< -100. && Direction.X>0.) ||
            !(std::abs(Direction.Norm()-1.)<1.e-5)) return Out;
        const auto& L=W.C.Built;
        const auto& H=W.C.Network.Lift;
        if (End.Binding && (!End.Current(W,G) || !Reach(L,Eye,Camera,End.At,End.Item))) return Out;
        const auto Hit=Nearest(L,Camera,Direction);
        if (Hit.Item && Hit.Pin<0)
        {
            if (!End.Binding) static_cast<WalkControl&>(Out)=WalkControl::Query(W,G,Eye,Camera,Direction);
            return Out;
        }
        Out.Seen=Detail::Mark(G,W.C);
        Out.Source=End.Binding;
        if (Hit.Item)
        {
            const int I=L.Index(Hit.Item);
            if (I<0 || !WireDetail::Accessible(L.Parts[I])) return {};
            Out.Mode=End.Binding ? Tool::Finish : Tool::Start;
            Out.Pin=Hit.Pin;
            Out.Target=L.Parts[I].Post(Hit.Pin);
            if (!Reach(L,Eye,Camera,Out.Target,Hit.Item)) return {};
            Out.Item=Hit.Item;
        }
        else
        {
            if (End.Binding || H.Load<0 || H.Drum<0 || H.MaxM<=0.) return {};
            const auto& S=L.Parts[H.Load];
            const Vec Where=Camera+Direction*((33.-Camera.X)/Direction.X);
            // Aim directly at a free socket. Use the same mounting planes,
            // stop heights, clearance, and stock as the editor.
            const auto Lower=Vec{33.,S.Pos.Y+22.,S.Pos.Z};
            const auto Upper=Vec{33.,S.Pos.Y,S.Pos.Z+std::min(50.,12.+H.MaxM*100.)};
            // Hint at the nearer empty seat, but never issue an offer beyond the original 10 cm.
            const double Down=H.Bed<0 ? (Where-Lower).Norm() : 1000.;
            const double Up=H.Limit<0 && Upper.Z-S.Pos.Z>=25. ? (Where-Upper).Norm() : 1000.;
            const double Offset=std::min(Down,Up);
            if (!(Offset<=36.)) return {};
            Out.Mode=Down<Up ? Tool::Bed : Tool::Upper;
            Out.Target=Down<Up ? Lower : Upper;
            if (!Reach(L,Eye,Camera,Out.Target,0)) return {};
            Out.Item=S.Id;
            if (Offset>10.)
            {
                Out.Gate=Reject(Reason::Clearance,Down<Up ? "Aim at the lower diamond to fit the bed stop" :
                    "Aim at the upper diamond to fit the top stop");
                return Out;
            }
        }
        Out.Gate=Detail::Check(G,W.C,W.Blade,true);
        return Out;
    }
    void Preview(Workbench& W,Grant G,const WalkEnd& End)
    {
        if (!Installing() || Gate.Status!=Result::Available || Seen!=Detail::Mark(G,W.C)) return;
        Part P=Make(Kind::Limit);
        P.Pos=Target;
        const auto Q=Mode==Tool::Finish ? Request{Wire{0,End.Item,Item,End.Pin,Pin}} : Request{Placement{P}};
        const auto ResultNow=W.Preview(G,Seen,Q);
        PreviewRefused=ResultNow.State.Status==Result::Rejected;
        if (ResultNow.State.Status!=Result::Preview) Gate=ResultNow.State;
    }
    Reply Use(Workbench& W,Grant G,WalkEnd& End,Serial NewBinding) const
    {
        if (!Item || Gate.Status!=Result::Available || Source!=End.Binding)
            return Reject(Reason::Stale,"Aim again");
        if (Mode==Tool::Handle) return W.Act(G,Detail::Mark(G,W.C),Op,Item);
        if (Seen!=Detail::Mark(G,W.C) || (Source && !End.Current(W,G)))
            return Reject(Reason::Stale,"Workshop changed");
        if (Mode==Tool::Start)
        {
            WalkEnd Next{NewBinding,Seen,Item,Pin,Target};
            if (End.Binding || !NewBinding || !Next.Current(W,G)) return Reject(Reason::BadPost,"Choose a free post");
            End=Next;
            return {Result::Committed,Reason::None,"Aim at the second post"};
        }
        auto Check=*this;
        Check.Preview(W,G,End);
        if (Check.Gate.Status!=Result::Available) {W.ClearDraft();return Check.Gate;}
        const auto Answer=W.Submit(G,W.Previewed.Key);
        if (Answer.Status==Result::Committed) End={};
        return Answer;
    }
};
}
