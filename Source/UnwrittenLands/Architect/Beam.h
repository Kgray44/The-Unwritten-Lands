#pragma once
#include "../Homestead/HomeSpan.h"
#include "../Quartermaster/InstallationReceipt.h"

namespace Architect
{
namespace QM=Quartermaster;
using Key=std::uint64_t;
enum class Provenance { Unknown, Delivered, Atelier, Free };
using namespace HomeSpan;

// Read-only projection supplied by Keystone, the site and the current host.
// Pins on a proposal are compared in full, never used as grants.
using Id=std::array<std::uint32_t,4>;
struct Survey
{
    Key World=0, Rules=0, Site=0, SiteVersion=0, Assembly=0, Slot=0, Neighbor=0;
    Key StockTile=0, SiteTile=0, Stack=0, StockOwner=0, Owner=0, Material=0, DefinitionVersion=0;
    Key StockRevision=0, SiteRevision=0, HomeSerial=0, SpecimenRevision=0;
    QM::ItemRef Delivered{};
    Timber Stock{};
    Opening Seats{};
    Frame Datum{};
    unsigned Socket=0,OpenSocket=0;
    Id Masonry{},Left{},Right{};
    bool operator==(const Survey&) const = default;
};
template<class Bay>
bool SameBay(const Survey& S,const Bay& B)
{
    return S.World && S.World==B.World && S.Rules && S.Rules==B.Rules &&
        S.Site && S.Site==B.Site && S.SiteVersion && S.SiteVersion==B.SiteVersion &&
        S.Assembly && S.Assembly==B.Assembly && S.Slot && S.Slot==B.Slot &&
        S.Neighbor && S.Neighbor==B.Neighbor && S.Slot!=S.Neighbor &&
        S.StockTile && S.StockTile==B.StockTile && S.SiteTile && S.SiteTile==B.SiteTile &&
        S.Stack && S.Stack==B.Stack && S.StockOwner && S.StockOwner==B.StockOwner &&
        S.Owner && S.Owner==B.Owner && S.Material && S.Material==B.Material &&
        S.DefinitionVersion && S.DefinitionVersion==B.DefinitionVersion &&
        S.Masonry==B.Masonry && S.Left==B.Left && S.Right==B.Right &&
        S.Socket==B.Socket && S.OpenSocket==B.OpenSocket;
}
struct Intent
{
    Survey Seen{};
    Pose Draft{};
    bool operator==(const Intent&) const = default;
};
struct Preview
{
    Check Fit{};
    Point Centre{},Left{},Right{};
    Pose Alternative{};
    bool CanAlign=false;
};

// Homestead supplies the actual clearance and walkable exit test. A cut is a
// request to Artisan, never a consume or a shortened copy of a delivered item.
template<class Clearance>
Preview Inspect(const Intent& I,const Survey& Current,unsigned Posts,Clearance&& Test,bool TryEdges=false)
{
    const auto& S=I.Seen;
    if (S!=Current) return {{Block::Stale}};
    if (!SameBay(S,S) || !S.SpecimenRevision || S.Masonry==Id{} || S.Left==Id{} || S.Right==Id{} ||
        S.Masonry==S.Left || S.Left==S.Right || S.Masonry==S.Right || !S.StockRevision || !S.SiteRevision || !S.HomeSerial ||
        !S.Delivered.Item || !S.Delivered.History || S.Socket>=4 || S.OpenSocket>=4 ||
        S.Socket==S.OpenSocket || S.Datum.Turn<0 || S.Datum.Turn>=24 ||
        !Same(S.Datum.Base,S.Datum.Base)) return {};
    const auto Evaluate=[&](Pose P)
    {
        Check C=Bearing(S.Seats,P,Posts,S.Socket);
        if (P.Size.Width!=S.Stock.Width || P.Size.Depth!=S.Stock.Depth || P.Size.Length>S.Stock.Length)
            C.Reason=Block::Stock;
        if (C.Ready()) C.Reason=Test(P);
        if (C.Ready() && P.Size.Length!=S.Stock.Length) C.Reason=Block::Cut;
        // Free transverse scribing is stored in the existing island-local
        // position. Keep the ends out of the roof's corner pads.
        if (C.Ready() && std::abs(double(P.Y))+P.Size.Length*.5>ClearLength*.5)
            C.Reason=Block::Datum;
        return C;
    };
    const auto C=Evaluate(I.Draft);
    Preview P{C,S.Datum.Member(I.Draft,S.Seats.Left.Top),S.Datum.Mark(C.Left,S.Seats.Left.Top),
              S.Datum.Mark(C.Right,S.Seats.Right.Top),{S.Stock}};
    if (C.Ready() || C.Reason==Block::Rights || C.Reason==Block::Stale) return P;
    const auto Centered=P.Alternative==I.Draft ? C : Evaluate(P.Alternative);
    P.CanAlign=Centered.Ready();
    // Preview only. If the centre is occupied, try the two limits at which
    // the entire section is still borne by BOTH seats. Do not run a sweep on
    // every frame, spend stock, or move the draft without the player's input.
    if (!TryEdges || Centered.Reason!=Block::Collision) return P;
    const int W=S.Stock.Width;
    const auto& L=S.Seats.Left;
    const auto& R=S.Seats.Right;
    if (W<=0 || W>L.Width || W>R.Width || !Valid(L) || !Valid(R)) return P;
    const int Stop=PostHalf-(W+1)/2;
    int Low=std::max({-Stop,L.CentreX-(L.Width-W)/2,R.CentreX-(R.Width-W)/2});
    int High=std::min({Stop,L.CentreX+(L.Width-W)/2,R.CentreX+(R.Width-W)/2});
    if (Low>High) return P;
    if (std::abs(double(High)-I.Draft.X)<std::abs(double(Low)-I.Draft.X)) std::swap(Low,High);
    for (const int X : {Low,High})
    {
        const Pose Next{S.Stock,X};
        if (X && Next!=I.Draft && Evaluate(Next).Ready())
        {
            P.Alternative=Next;
            P.CanAlign=true;
            break;
        }
        if (Low==High) break;
    }
    return P;
}

inline const char* Reason(Block B)
{
    switch (B)
    {
    case Block::Clear: return "Both ends seated";
    case Block::Aim: return "Aim at the right end on the level of the seats";
    case Block::Post: return "Restore both corner posts";
    case Block::Section: return "Choose a section that fits the seat";
    case Block::Turn: return "Turn the timber along the opening";
    case Block::Left: return "Too little timber on the left seat";
    case Block::Right: return "Too little timber on the right seat";
    case Block::Collision: return "Clear the occupied span";
    case Block::Passage: return "Keep a clear way through";
    case Block::Stock: return "Choose a longer or matching timber";
    case Block::Cut: return "Mark this cut at the bench first";
    case Block::Datum: return "Centre the beam on both sockets";
    case Block::Stale: return "The bay changed. Inspect it again";
    case Block::Rights: return "Ask for permission to repair this bay";
    default: return "Survey the bearing faces first";
    }
}

enum class Action { Turn,Length,Across,Along,ToggleFree,HoldFree,Align,Undo,Redo,Cancel };
class Fieldbook
{
    std::array<Pose,32> Steps{};
    int Cursor=0,Last=0;
    Survey Selected{};
    bool Active=false,Free=false,Held=false;
    void Change(Pose P)
    {
        if (P==Steps[Cursor]) return;
        if (Cursor==int(Steps.size())-1)
        {
            std::move(Steps.begin()+1,Steps.end(),Steps.begin());
            --Cursor;
        }
        Steps[++Cursor]=P;
        Last=Cursor;
    }
public:
    void Select(const Survey& S)
    {
        *this={};
        Selected=S;
        Active=S.Stock.Length>0 && S.Stock.Length<=5000;
        Steps[0]={S.Stock};
    }
    bool Open() const { return Active; }
    bool Bypass() const { return Free || Held; }
    Intent View() const { return Active ? Intent{Selected,Steps[Cursor]} : Intent{}; }
    // Stick, pointer and exact dimensions all refer to the same local datum.
    bool Drag(int X,int Y,int Length)
    {
        if (!Active || Length<=0 || Length>Selected.Stock.Length ||
            X<-5000 || X>5000 || Y<-5000 || Y>5000) return false;
        auto P=Steps[Cursor];
        P.Size.Length=Length;
        auto Snap=[&](int V,int Previous){return !Bypass() && std::abs(V)<=(Previous ? 10 : 20) ? 0 : V;};
        P.X=Snap(X,P.X);
        P.Y=Snap(Y,P.Y);
        Change(P);
        return true;
    }
    // Intersect the view ray with the horizontal bearing plane. Never use
    // terrain behind the opening or let a miss commit the last valid aim.
    // Both points and the survey are island-local cm. Ray is a unit direction.
    bool Aim(Point Eye,Point Ray)
    {
        if (!Active || !Bypass() || Selected.Datum.Turn<0 || Selected.Datum.Turn>=24 ||
            !Same(Eye,Eye) || !Same(Ray,Ray) || std::abs(Ray.Z)<1.e-6 ||
            std::abs(Ray.X*Ray.X+Ray.Y*Ray.Y+Ray.Z*Ray.Z-1.)>.0001) return false;
        const Point Origin=Selected.Datum.Member({Selected.Stock},Selected.Seats.Left.Top);
        const double Distance=(Origin.Z-Eye.Z)/Ray.Z;
        if (!(Distance>0. && Distance<=1200.)) return false;
        const double A=Selected.Datum.Turn*3.14159265358979323846/12.;
        const double U=Eye.X+Ray.X*Distance-Origin.X,V=Eye.Y+Ray.Y*Distance-Origin.Y;
        const double X=10.*(U*std::cos(A)+V*std::sin(A));
        const double Y=10.*(V*std::cos(A)-U*std::sin(A));
        if (!(std::abs(X)<=5000. && std::abs(Y)<=5000.)) return false;
        const int Length=std::clamp(int(std::lround(Selected.Stock.Length*.5-Y)),1,Selected.Stock.Length);
        return Drag(int(std::lround(X)),(Selected.Stock.Length-Length)/2,Length);
    }
    // Copy only a full measured pose. The preview and final host barrier
    // recheck clearance after this edit, which can be undone like any drag.
    bool AlignChecked(const Preview& Shown)
    {
        const auto& P=Shown.Alternative;
        if (!Active || !Shown.CanAlign || P.Size!=Selected.Stock || P.Turn || P.Y ||
            !Bearing(Selected.Seats,P,15,Selected.Socket).Ready()) return false;
        Change(P);
        return true;
    }
    bool Input(Action A,int Amount=1)
    {
        if (!Active || Amount < -5000 || Amount>5000) return false;
        auto P=Steps[Cursor];
        switch (A)
        {
        case Action::Turn: P.Turn=(P.Turn+Amount%24+24)%24; Change(P); break;
        case Action::Length: return Drag(P.X,P.Y,P.Size.Length+Amount);
        case Action::Across: return Drag(P.X+Amount,P.Y,P.Size.Length);
        case Action::Along: return Drag(P.X,P.Y+Amount,P.Size.Length);
        case Action::ToggleFree: Free=!Free; break;
        case Action::HoldFree: Held=Amount!=0; break;
        case Action::Align: Change({Selected.Stock}); break;
        case Action::Undo: if (!Cursor) return false; --Cursor; break;
        case Action::Redo: if (Cursor>=Last) return false; ++Cursor; break;
        case Action::Cancel: *this={}; break;
        default: return false;
        }
        return true;
    }
};
}
