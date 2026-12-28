#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <type_traits>

// Portable projection of Atelier's Free build controls. Coordinates are cm.
// A floating mark is transient wire geometry only; a repeat is a request
// for a fresh ordinary preview, never a physical edit or a replay of a commit.
namespace Architect::AtelierDraft
{
using Point=std::array<double,3>;
inline bool Finite(const Point& P)
{
    return std::isfinite(P[0]) && std::isfinite(P[1]) && std::isfinite(P[2]);
}
inline std::optional<Point> Snap(Point Aim,bool IncludeElevation)
{
    if (!Finite(Aim)) return {};
    for (std::size_t I=0;I<(IncludeElevation ? 3u : 2u);++I)
        Aim[I]=std::floor((Aim[I]+5.)/10.)*10.;
    return Finite(Aim) ? std::optional<Point>{Aim} : std::nullopt;
}
struct GroundScope
{
    bool Grid=false,Hit=false,Part=false,Moving=false,Ruler=false,Plan=false,Refitting=false;
    bool Returning=false,TableEdge=false,Socket=false,MillBed=false,FreeStudio=false;
};
inline std::optional<Point> GroundAim(Point Aim,const GroundScope& S)
{
    if (!S.Grid || !S.Hit || S.Part || S.Moving || S.Ruler || S.Plan || S.Refitting ||
        S.Returning || S.TableEdge || S.Socket || S.MillBed || !S.FreeStudio) return {};
    return Snap(Aim,false); // preserve the hit height exactly
}
struct RepeatScope
{
    bool Enabled=false,Accepted=false,Atelier=false,FreeStudio=false,Live=false,CameraBusy=false;
    bool Moving=false,Plan=false,PriorPanel=false,Finish=false,Ruler=false,Joined=false,TopAxis=false,PuttingBack=false;
    bool Kit=false,Floating=false;
};
inline bool RequestFreshPreview(const RepeatScope& S)
{
    return S.Enabled && S.Accepted && S.Atelier && S.FreeStudio && S.Live && !S.CameraBusy &&
        !S.Moving && !S.Plan && !S.PriorPanel && !S.Finish && !S.Ruler && !S.Joined &&
        !S.TopAxis && !S.PuttingBack && !S.Kit && !S.Floating;
}
struct DraftScope
{
    bool SameSite=false,Running=false,FreeStudio=false,CatalogAllowed=false,CameraBusy=false;
    std::uint64_t Painted=0,Frame=0;
    bool Fresh() const
    {
        return SameSite && Running && FreeStudio && CatalogAllowed && !CameraBusy &&
            Painted && Frame>=Painted && Frame-Painted<=1;
    }
};

template<class Kind> struct Mark
{
    Kind Tool=Kind::Count;
    Point At{};
    std::uint8_t Turn=0;
    bool operator==(const Mark&) const=default;
    bool Valid() const
    {
        using U=std::underlying_type_t<Kind>;
        if constexpr (std::is_signed_v<U>)
            if (static_cast<U>(Tool)<0) return false;
        return static_cast<U>(Tool)<static_cast<U>(Kind::Count) && Turn<24 && Finite(At);
    }
};

template<class Kind> class Draft
{
public:
    static constexpr std::size_t Limit=24;
    static constexpr unsigned Ranges=6;
private:
    std::array<Mark<Kind>,Limit> Marks{},Redo{};
    std::size_t Count=0,Undone=0;
    std::uint64_t LastPainted=0;
    std::uint8_t Turn=0;
    unsigned Range=2;
    bool Grid=true,ResetArmed=false;
public:
    std::span<const Mark<Kind>> Read() const {return {Marks.data(),Count};}
    std::size_t RedoCount() const {return Undone;}
    unsigned Rotation() const {return Turn;}
    unsigned DepthMetres() const {return Range+1;}
    bool GridOn() const {return Grid;}
    bool Armed() const {return ResetArmed;}
    bool Rotate(int Direction)
    {
        ResetArmed=false;
        if (Direction!=1 && Direction!=-1) return false;
        Turn=std::uint8_t((int(Turn)+24+Direction)%24);
        return true;
    }
    void NextDepth() {Range=(Range+1)%Ranges;ResetArmed=false;}
    void ToggleGrid() {Grid=!Grid;ResetArmed=false;}
    std::optional<Mark<Kind>> Aim(Point Eye,Point Forward,Kind Tool) const
    {
        if (!Finite(Eye) || !Finite(Forward)) return {};
        const double Norm=std::hypot(Forward[0],Forward[1],Forward[2]);
        if (std::abs(Norm-1.)>1.e-6) return {};
        for (std::size_t I=0;I<3;++I) Eye[I]+=Forward[I]*(100.*DepthMetres());
        const auto At=Grid ? Snap(Eye,true) : (Finite(Eye) ? std::optional<Point>{Eye} : std::nullopt);
        if (!At) return {};
        const Mark<Kind> M{Tool,*At,Turn};
        return M.Valid() ? std::optional<Mark<Kind>>{M} : std::nullopt;
    }
    bool Accept(const DraftScope& Scope,const Mark<Kind>& Seen,const Mark<Kind>& Now)
    {
        ResetArmed=false;
        if (!Scope.Fresh() || Scope.Painted<=LastPainted) return false;
        LastPainted=Scope.Painted; // consume the presented frame even on a declined mark
        if (Count>=Limit || !Seen.Valid() || !Now.Valid() ||
            Seen.Tool!=Now.Tool || Seen.Turn!=Now.Turn || Now.Turn!=Turn) return false;
        for (std::size_t I=0;I<3;++I)
            if (std::abs(Seen.At[I]-Now.At[I])>.1) return false;
        Marks[Count++]=Seen;
        Undone=0;
        return true;
    }
    bool Undo()
    {
        ResetArmed=false;
        if (!Count) return false;
        Redo[Undone++]=Marks[--Count];
        return true;
    }
    bool Again()
    {
        ResetArmed=false;
        if (!Undone || Count>=Limit) return false;
        Marks[Count++]=Redo[--Undone];
        return true;
    }
    bool Clear()
    {
        if (!ResetArmed) {ResetArmed=true;return false;}
        Count=Undone=0;ResetArmed=false;
        return true;
    }
};
}
