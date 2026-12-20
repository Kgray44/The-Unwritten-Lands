#pragma once
#include "DistrictPreview.h"
#include <span>
#include "../Terra/ProvinceGround.h"
#include "../Terra/ProvinceSections.h"

namespace Verdant::Ecoregions::District::Bar
{
namespace T=Terra::Province;
static_assert(Revision==3);
using Point=Province::Point;
enum class Zone : unsigned { MainOuter, Between, SideOuter, Outside };

// Section cuts follow Terra's common normal. Hand is relative to the
// downstream chord, never the nearest thalweg or the camera heading.
struct Frame
{
    Point Origin,Along,Across;
    double Length;
    int Split,Hand;
    std::span<const T::Station> Main,Side;
    double Project(double X,double Y) const
    {
        return (X-Origin.X)*Along.X+(Y-Origin.Y)*Along.Y;
    }
    Zone Locate(double X,double Y) const
    {
        const double U=Project(X,Y);
        if (!(U>0. && U<Length)) return Zone::Outside;
        std::size_t Lo=0,Hi=Side.size()-1;
        while (Hi-Lo>1)
        {
            const auto Mid=(Lo+Hi)/2;
            if (Project(Main[Mid].X,Main[Mid].Y)<U) Lo=Mid;
            else Hi=Mid;
        }
        const auto& A=Main[Lo];
        const auto& B=Main[Hi];
        const double L=Project(A.X,A.Y);
        const double F=(U-L)/(Project(B.X,B.Y)-L);
        const auto Offset=[&](const auto& Line){
            return (X-std::lerp(Line[Lo].X,Line[Hi].X,F))*Across.X+
                   (Y-std::lerp(Line[Lo].Y,Line[Hi].Y,F))*Across.Y;
        };
        if (Offset(Main)<0.) return Zone::MainOuter;
        return Offset(Side)>0. ? Zone::SideOuter : Zone::Between;
    }
};

// Borrow only while G is alive and immutable. Require BAR2 runoff API.
// Geometry below deliberately makes no assignment of tributary runoff.
inline std::optional<Frame> Bind(const T::Ground& G)
{
    static_assert(requires { G.Terminal(0,0); });
    const auto Bar=G.Bar();
    const auto Full=G.Course(0),Side=G.Course(3);
    if (!G.Valid() || !Bar || Bar->Split<1 || Bar->Rejoin>=int(Full.size()) ||
        Bar->Rejoin-Bar->Split+1!=int(Side.size()) || Side.size()<4 ||
        (Bar->Hand!=1 && Bar->Hand!=-1)) return {};
    const auto Main=Full.subspan(Bar->Split,Side.size());
    const auto& A=Main.front();
    const auto& B=Main.back();
    const double X=B.X-A.X,Y=B.Y-A.Y,Run=std::hypot(X,Y);
    if (!(Run>0.)) return {};
    const Frame Out{{A.X,A.Y},{X/Run,Y/Run},{-Bar->Hand*Y/Run,Bar->Hand*X/Run},
                    Run,Bar->Split,Bar->Hand,Main,Side};
    for (std::size_t I=0;I<Side.size();++I)
    {
        const auto& M=Main[I];
        const auto& S=Side[I];
        const double Offset=(S.X-M.X)*Out.Across.X+(S.Y-M.Y)*Out.Across.Y;
        if (!(S.StageM==M.StageM && std::abs(Out.Project(M.X,M.Y)-Out.Project(S.X,S.Y))<1.e-7 &&
            (I && I+1<Side.size() ? Offset>0. : S.X==M.X && S.Y==M.Y))) return {};
        if (I && (!(M.StageM<Main[I-1].StageM && S.AlongM>Side[I-1].AlongM &&
            M.AlongM>Main[I-1].AlongM && Out.Project(M.X,M.Y)>Out.Project(Main[I-1].X,Main[I-1].Y)))) return {};
    }
    return Out;
}

struct Interval { double StartM,EndM; };
struct Cut
{
    std::vector<Interval> Runs;
    double LengthM=0.,ExposedM=0.;
    // Signed height relative to one paired design plane. A tangent at
    // zero splits dry intervals even when dry resumes on the next face.
    void Add(double A,double B,double P,double Q)
    {
        if (P<=0. && Q<=0.) return;
        const double Root=(P>0.)!=(Q>0.) ? std::lerp(A,B,std::clamp(P/(P-Q),0.,1.)) : A;
        const double First=P>0. ? A : Root, Last=Q>0. ? B : Root;
        if (!(Last>First)) return;
        if (!Runs.empty() && P>0. && A==Runs.back().EndM) Runs.back().EndM=Last;
        else Runs.push_back({First,Last});
        ExposedM+=Last-First;
    }
};

inline std::optional<Cut> Slice(const T::Ground& G,Point A,Point B,double StageM)
{
    const double Length=std::hypot(B.X-A.X,B.Y-A.Y);
    Cut C;
    const auto Profile=T::Sections::Pieces(G,{A.X,A.Y,StageM},{B.X,B.Y,StageM},
        [&](const T::Triangle&,double I,double J,double P,double Q){
            C.Add(I*Length,J*Length,-P,-Q);
            return true;
        });
    if (!Profile) return {};
    C.LengthM=Profile->LengthM;
    return C;
}

struct Observation
{
    Zone Where;
    double X,Y,GapM,MarginM,Grade,Soil,Moisture,TalusM,LocalGapM;
    int Nearest;
    std::optional<Community> Habitat;
};

// Keep nominal exposure, bank veto and site-local stage separate.
// Do not grant water clearance on the basis of any of these.
inline std::optional<Observation> AtPoint(const Province::Chart& Chart,const T::Ground& G,
    const Frame& F,double X,double Y,double Stage)
{
    const auto S=G.Sample(X,Y);
    if (!S || !std::isfinite(S->ElevationM+S->BankM+S->StageM+S->Grade+S->TalusM)) return {};
    Observation Q{F.Locate(X,Y),X,Y,S->ElevationM-Stage,S->BankM,S->Grade,S->Soil,
        S->Moisture,S->TalusM,S->ElevationM-S->StageM,S->Reach,{}};
    if (S->ElevationM>0. && S->BankM>0. && S->CoastM>0.)
    {
        Q.Habitat=Sample(At(*S,{Chart.Affinity(X,Y)}));
        if (!Q.Habitat) return {};
    }
    return Q;
}

struct Reduction
{
    unsigned Fine=Preview::NonLand,Map=Preview::NonLand;
    unsigned SameZone=0,SameZoneFamily=0;
    bool FineZone=false;
};

// Reconstruct precisely the preview's sixteen constituent centres. A
// modal family can survive on the far bank while the bar vanishes.
template<class Lookup>
std::optional<Reduction> Reduce(const Observation& Q,const Lookup& Read)
{
    if (!Q.Habitat) return {};
    const auto Cell=[](double V){return int(std::floor((V+1024.)/4.));};
    const int A=Cell(Q.X),B=Cell(Q.Y);
    if (A<0 || A>=SurveySide || B<0 || B>=SurveySide) return {};
    Reduction Out;
    std::array<unsigned,FamilyCount> Votes{};
    for (int I=A/4*4;I<A/4*4+4;++I)
    for (int J=B/4*4;J<B/4*4+4;++J)
    {
        const auto V=Read(Metres(I),Metres(J));
        if (!V) return {};
        if (!V->Habitat) continue;
        const auto L=Leading(*V->Habitat);
        ++Votes[unsigned(L)];
        if (V->Where==Q.Where)
        {
            ++Out.SameZone;
            Out.SameZoneFamily+=Leading(*Q.Habitat)==L;
        }
        if (I==A && J==B) {Out.Fine=unsigned(L); Out.FineZone=V->Where==Q.Where;}
    }
    const auto Best=std::max_element(Votes.begin(),Votes.end());
    if (*Best) Out.Map=unsigned(Best-Votes.begin());
    return Out;
}

// Bucket counts are transects and interval midpoints, never square metres.
struct Summary
{
    unsigned Sections=0,Empty=0,Fragmented=0,Intervals=0,MarginVeto=0,LocalVeto=0,Accepted=0;
    unsigned FineLoss=0,ZoneLoss=0,MapLoss=0,Hidden=0,FalseMatch=0;
    double LengthM=0.,ExposedM=0.,Riparian=0.,Marsh=0.,Pioneer=0.,Density=0.,Talus=0.,Moisture=0.;
    std::array<unsigned,FamilyCount> Families{};
};
struct Report
{
    std::uint64_t Layout,Terrain;
    int Split,Rejoin,Hand;
    std::array<std::array<Summary,3>,3> ByThird{};
};
struct WitnessPoint
{
    int MainIndex,SideIndex;
    double Downstream,WidthM;
    Zone Where;
    unsigned Part,Parts;
    Observation Ground;
    std::optional<Reduction> Display;
};

// Call on one retained, fully signed BAR2 ground. Commit the observer's
// readback only after success. No terrain, save, family or station edits.
template<class Visitor>
std::optional<Report> Inspect(const Province::Chart& Chart,const T::Ground& G,const Visitor& Visit)
{
    const auto F=Bind(G);
    if (!F || !G.Digest() || G.Seed()!=Chart.Seed || G.ChartSignature()!=Chart.Signature()) return {};
    Report Out{Chart.Signature(),G.Digest(),F->Split,F->Split+int(F->Side.size())-1,F->Hand};
    const auto& Line=F->Main;
    const double Run=Line.back().AlongM-Line.front().AlongM;
    for (int J=1;J+1<int(Line.size());++J)
    {
        const auto& M=Line[J];
        const auto& S=F->Side[J];
        const double Progress=(M.AlongM-Line.front().AlongM)/Run;
        if (!(Progress>0. && Progress<1.)) return {};
        const unsigned Third=std::min(2u,unsigned(3.*Progress));
        for (unsigned Z=0;Z<3;++Z)
        {
            auto& H=Out.ByThird[Third][Z];
            const Point A=Z==2 ? Point{S.X,S.Y} : Point{M.X,M.Y};
            const double Direction=Z==0 ? -12. : 12.;
            const Point B=Z==1 ? Point{S.X,S.Y} :
                Point{A.X+Direction*F->Across.X,A.Y+Direction*F->Across.Y};
            const auto Section=Slice(G,A,B,M.StageM);
            if (!Section) return {};
            ++H.Sections;
            H.LengthM+=Section->LengthM;
            H.ExposedM+=Section->ExposedM;
            H.Empty+=Section->Runs.empty();
            H.Fragmented+=Section->Runs.size()>1;
            unsigned Part=0;
            for (const auto& Span:Section->Runs)
            {
                ++H.Intervals;
                const double U=.5*(Span.StartM+Span.EndM)/Section->LengthM;
                const auto Q=AtPoint(Chart,G,*F,std::lerp(A.X,B.X,U),std::lerp(A.Y,B.Y,U),M.StageM);
                if (!Q || Q->Where!=Zone(Z) || !(Q->GapM>0.)) return {};
                WitnessPoint W{F->Split+J,J,Progress,Span.EndM-Span.StartM,Zone(Z),
                               ++Part,unsigned(Section->Runs.size()),*Q,{}};
                if (!Q->Habitat) ++H.MarginVeto;
                else if (Q->LocalGapM<=0.) ++H.LocalVeto;
                else
                {
                    W.Display=Reduce(*Q,[&](int X,int Y){
                        return AtPoint(Chart,G,*F,X,Y,0.);
                    });
                    if (!W.Display) return {};
                    const auto& D=*W.Display;
                    const auto& C=*Q->Habitat;
                    const auto Id=unsigned(Leading(C));
                    ++H.Accepted;
                    ++H.Families[Id];
                    H.FineLoss+=D.Fine!=Id;
                    H.ZoneLoss+=!D.FineZone;
                    H.MapLoss+=D.Map!=Id;
                    H.Hidden+=!D.SameZone;
                    H.FalseMatch+=D.Map==Id && !D.SameZoneFamily;
                    const auto P=Pressure(C);
                    H.Riparian+=C.Weight(Family::Riparian);
                    H.Marsh+=C.Weight(Family::Marsh);
                    H.Pioneer+=P.Pioneer;
                    H.Density+=P.Density;
                    H.Moisture+=Q->Moisture;
                    H.Talus+=Q->TalusM;
                }
                if (!Visit(W)) return {};
            }
        }
    }
    if (!G.Valid() || Out.Layout!=G.ChartSignature() || Out.Layout!=Chart.Signature() ||
        Out.Terrain!=G.Digest() || G.Seed()!=Chart.Seed) return {};
    return Out;
}
}
