#pragma once
#include "Verdant/Ecoregions/Community.h"
#include "Verdant/Biosphere/Woodland.h"
#include "Verdant/Terra/Woodland.h"
#include <algorithm>
#include <vector>
#include <type_traits>

namespace Verdant::Ecoregions::Traverse
{
namespace V=Terra::Valley;
using Trees=Biosphere::Woodland::Canopy;
inline constexpr unsigned Revision=2;
enum class Stop : unsigned { Bank, Interior, Renewal, Opening, Upland, Count };
inline constexpr unsigned Stops=unsigned(Stop::Count);
enum class Survey { Primary, Holdout };
struct Point
{
    int X,Y;
    double GroundM;
    bool operator==(const Point&) const=default;
};
struct Route
{
    std::uint32_t Digest;
    std::uint64_t Parents;
    Survey Area;
    std::vector<Point> Path;
    std::array<unsigned,Stops> Stations{};
    bool operator==(const Route&) const=default;
};

enum class Block : unsigned { Trunk, Setback, Grade, Outbound, Return, Count };
struct Failure
{
    unsigned Count=0;
    Point From{},To{};
};
struct Report
{
    std::array<Failure,unsigned(Block::Count)> Edges{};
    std::array<unsigned,Stops> FailedLegs{};
    unsigned Banks=0;
    bool Refined=false;
    void Reject(Block Why,Point A,Point B)
    {
        auto& F=Edges[unsigned(Why)];
        if (!F.Count++) { F.From=A; F.To=B; }
    }
};

// These are the signed mixed parents on f8a5b6a2. Growth overlays, stones,
// the fitted creek, edits and all additional rights remain caller checks.
inline bool Signed(const V::World& W,const Trees& T)
{
    if (!Terra::Woodland::Supported(W) || !T.Current(W)) return false;
    const auto Key=W.Digest==CoveSelection::Wildwood.Digest ? 0x7a44f0a524e30890ull :
                   W.Digest==CoveSelection::Corrie.Digest ? 0xe42f6a24afc9ca47ull :
                   W.Digest==CoveSelection::Ridge.Digest ? 0xe9206c1404374d35ull : 0ull;
    return Key && T.Snapshot()==Key;
}

namespace Search
{
struct Cell
{
    std::array<float,Stops> Merit{};
    Family Lead=Family::Count;
    double Ground=0.;
    unsigned Links=0;
    bool Used=false;
};
inline constexpr int Delta[]={1,V::Width,-1,-V::Width};

// Split before scoring. Neither the passage nor its holdout can borrow
// samples or path vertices from the opposite bank of the survey strip.
inline bool Inside(int K,Survey Area)
{
    return std::abs(V::X(K))<=464 && std::abs(V::Y(K))<=464 &&
        (Area==Survey::Primary ? V::Y(K)>=-40 : V::Y(K)<=-56);
}

inline Cell Read(const V::World& W,const Trees& T,int K,const Profiles& P)
{
    const int X=V::X(K),Y=V::Y(K);
    const auto S=W.At(X,Y);
    if (!S || S->ElevationM<2.9 || S->ElevationM>89. || S->ChannelM<13. || S->CoastM<5.) return {};
    const auto C=Sample(W,X,Y,*S,std::nullopt,P);
    const auto F=T.At(W,X,Y);
    if (!C || !F) return {};
    // Stand context at walking height. A single shadow is not a grove.
    double Shade=2.*F->Shade;
    for (int D:Delta)
    {
        const auto N=T.At(W,V::X(K+D),V::Y(K+D));
        if (!N) return {};
        Shade+=N->Shade;
    }
    Shade/=6.;
    const float Wood=C->Weight(Family::OldGrowth)+C->Weight(Family::Mixed);
    const float Fresh=C->Weight(Family::Young)+C->Weight(Family::Mossy);
    const float Gap=C->Weight(Family::Clearing)+C->Weight(Family::Meadow);
    const float Hill=C->Weight(Family::Mountain)+C->Weight(Family::Subalpine)+C->Weight(Family::Alpine);
    Cell Out;
    Out.Ground=S->ElevationM;
    const auto& Weights=C->Weights;
    Out.Lead=Family(std::max_element(Weights.begin(),Weights.end())-Weights.begin());
    const auto Leads=[&](Family A,Family B){ return Out.Lead==A || Out.Lead==B; };
    Out.Merit={
        C->Weight(Family::Riparian),
        Leads(Family::Mixed,Family::OldGrowth) && Wood>=.32f && Shade>=.34 && F->Shade>=.28 ? float(Wood*(.45+.55*Shade)) : 0.f,
        Leads(Family::Young,Family::Mossy) && Fresh>=.32f && Shade>=.13 ? float(Fresh*(.62+.38*Shade)) : 0.f,
        Leads(Family::Clearing,Family::Meadow) && Gap>=.32f && Shade<=.25 && F->Shade<=.18 ? float(Gap*(1.-Shade)) : 0.f,
        (Leads(Family::Mountain,Family::Subalpine) || Out.Lead==Family::Alpine) &&
            Hill>=.40f && S->ElevationM>=30. ? float(Hill*(.46+.54*Coast::Ramp(30.,65.,S->ElevationM))) : 0.f};
    return Out;
}

// Mark every axis-aligned edge whose swept capsule could hit an
// existing trunk. Include yaw-independent proxy offset and scale.
inline void MaskTrunks(const Trees& T,double Radius,std::vector<unsigned>& Blocked)
{
    for (std::size_t I=0;I<T.Count();++I)
    {
        const auto Stem=T.Parent(I);
        const auto& A=*Arbor::Stand::Find(Stem->Form);
        if (A.Intent==Arbor::Stand::Collision::Decorative) continue;
        const double Reach=Radius+(A.TrunkRadiusM+.05)*Stem->Scale+.08;
        const int U=int(std::floor((Stem->X+V::Half)/V::Step));
        const int B=int(std::floor((Stem->Y+V::Half)/V::Step));
        for (int J=B-1;J<=B+1;++J)
        for (int L=U-1;L<=U+1;++L)
        {
            if (J<0 || L<0 || J>=V::Width-1 || L>=V::Width-1) continue;
            const int K=V::Index(L,J);
            const double X=Stem->X-V::X(K),Y=Stem->Y-V::Y(K);
            const double DX=X-std::clamp(X,0.,4.),DY=Y-std::clamp(Y,0.,4.);
            if (DX*DX+Y*Y<=Reach*Reach) Blocked[K]|=1;
            if (X*X+DY*DY<=Reach*Reach) Blocked[K]|=2;
        }
    }
}

inline Point Position(int K,const std::vector<Cell>& Grid)
{
    return {V::X(K),V::Y(K),Grid[K].Ground};
}

// Breadth-first distances are integer metres / 4. Prefer a strong local
// example, but never use a disconnected peak or retrace an earlier leg.
inline bool Extend(std::vector<Cell>& Grid,std::vector<int>& Path,unsigned Stage,int Limit=110,unsigned Order=0)
{
    const int Start=Path.back();
    std::vector<int> Parent(V::Count,-1),Queue{Start};
    Parent[Start]=Start;
    int Best=-1,BestScore=-1;
    std::size_t Begin=0;
    for (int Depth=0;Depth<=Limit && Begin<Queue.size();++Depth)
    {
        const auto End=Queue.size();
        while (Begin<End)
        {
            const int K=Queue[Begin++];
            const float Merit=Grid[K].Merit[Stage];
            if (Depth>=5 && Merit>0.f && (Stage+1==Stops || std::popcount(Grid[K].Links)>=2))
            {
                // Count adjoining vertices with the same actual leading
                // family. Require at least eight metres on a continuous leg.
                int Run=0;
                for (int J=K;J!=Start && Run<7 && Grid[J].Lead==Grid[K].Lead;J=Parent[J]) ++Run;
                if (Run>=3)
                {
                    const int Score=Limit-Depth+int(34.f*Merit)+3*Run+(Grid[K].Lead==Family::Clearing ? 16 : 0);
                    if (Score>BestScore) {BestScore=Score;Best=K;}
                }
            }
            for (unsigned I=0;I<4;++I)
            {
                const unsigned D=(I+Order)%4;
                if (!(Grid[K].Links&(1u<<D))) continue;
                const int Next=K+Delta[D];
                if (Grid[Next].Used || Parent[Next]>=0) continue;
                Parent[Next]=K;
                Queue.push_back(Next);
            }
        }
    }
    if (Best<0) return false;
    const auto Offset=Path.size();
    for (int K=Best;K!=Start;K=Parent[K])
    {
        Path.push_back(K);
        Grid[K].Used=true;
    }
    std::reverse(Path.begin()+Offset,Path.end());
    return true;
}
}

// Run once on a worker over immutable inputs. Clear(A,B,RadiusM) must
// certify both directions and the whole swept segment, including any new
// bodies. No missing station substitution, no saving or spawning here.
template<class Clearance>
std::optional<Route> Select(const V::World& W,const Trees& T,Survey Area,const Clearance& Clear,
    double RadiusM=.44,double MaxGrade=.80,const Profiles& P=Defaults,Report* Diagnostics=nullptr)
{
    using namespace Search;
    // A tri-state provider must explicitly turn unknown into a veto.
    static_assert(std::is_same_v<decltype(Clear(Point{},Point{},RadiusM)),bool>);
    if (!Signed(W,T) || !P.Valid() || !(RadiusM>0. && RadiusM<=1.) ||
        !(MaxGrade>0. && MaxGrade<=.80) || (Area!=Survey::Primary && Area!=Survey::Holdout)) return {};
    std::vector<Cell> Grid(V::Count);
    std::vector<unsigned> Blocked(V::Count);
    MaskTrunks(T,RadiusM,Blocked);
    for (int K=0;K<V::Count;++K) if (Inside(K,Area)) Grid[K]=Read(W,T,K,P);
    Report Local;
    auto& Log=Diagnostics ? *Diagnostics : Local;
    for (bool Refine:{false,true})
    {
        Log={};
        Log.Refined=Refine;
        std::vector<int> Banks;
        for (auto& C:Grid) C.Links=0;
        for (int K=0;K<V::Count;++K)
        {
            if (!Grid[K].Ground) continue;
            for (unsigned D=0;D<2;++D)
            {
                const int N=K+Delta[D];
                if (!Grid[N].Ground) continue;
                const auto A=Position(K,Grid),B=Position(N,Grid);
                if (Blocked[K]&(1u<<D)) { Log.Reject(Block::Trunk,A,B); continue; }
                // Preserve the first survey with its conservative enclosing disc.
                // For an incomplete survey only, cover the same swept capsule
                // with one smaller disc per metre plus the two endpoints.
                const int Steps=Refine ? 4 : 0;
                const double Radius=Refine ? std::hypot(.5,RadiusM)+1.e-6 : 2.+RadiusM;
                bool Safe=true;
                for (int I=0;I<=Steps;++I)
                {
                    const double T0=Refine ? I*.25 : .5;
                    const auto Pad=Terra::Woodland::Footprint(W,A.X+T0*(B.X-A.X),A.Y+T0*(B.Y-A.Y),Radius);
                    if (!Pad || Pad->Grade>MaxGrade)
                    {
                        Log.Reject(Pad ? Block::Grade : Block::Setback,A,B);
                        Safe=false;
                        break;
                    }
                }
                if (!Safe) continue;
                if (!Clear(A,B,RadiusM)) { Log.Reject(Block::Outbound,A,B); continue; }
                if (!Clear(B,A,RadiusM)) { Log.Reject(Block::Return,B,A); continue; }
                Grid[K].Links|=1u<<D;
                Grid[N].Links|=4u<<D;
            }
            if (Grid[K].Links && Grid[K].Merit[0]>=.16f) Banks.push_back(K);
        }
        Log.Banks=unsigned(Banks.size());
        std::sort(Banks.begin(),Banks.end(),[&](int A,int B){
            const auto L=Grid[A].Merit[0],R=Grid[B].Merit[0];
            return L!=R ? L>R : A<B;
        });
        // Evaluate a bounded set of separate starting reaches.
        std::vector<int> Tried;
        std::optional<Route> Best;
        for (int K:Banks)
        {
            if (Tried.size()==(Refine ? 48u : 16u)) break;
            if (std::any_of(Tried.begin(),Tried.end(),[&](int Prior){
                return std::abs(V::X(K)-V::X(Prior))+std::abs(V::Y(K)-V::Y(Prior))<(Refine ? 8 : 12);
            })) continue;
            Tried.push_back(K);
            for (unsigned Order=0;Order<(Refine ? 4u : 1u);++Order)
            {
                std::vector<int> Path{K};
                Grid[K].Used=true;
                Route R{W.Digest,T.Snapshot(),Area,{},{}};
                unsigned Stage=1;
                for (;Stage<Stops;++Stage)
                {
                    if (!Extend(Grid,Path,Stage,Refine ? 240 : 110,Order))
                    {
                        ++Log.FailedLegs[Stage];
                        break;
                    }
                    R.Stations[Stage]=unsigned(Path.size()-1);
                }
                for (int I:Path) Grid[I].Used=false;
                if (Stage!=Stops || (Best && Path.size()>=Best->Path.size())) continue;
                for (int I:Path) R.Path.push_back(Position(I,Grid));
                Best=std::move(R);
            }
        }
        if (Best) return Best;
    }
    return {};
}
}
