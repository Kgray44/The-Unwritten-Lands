#pragma once
#include "../../Source/UnwrittenLands/Artisan/PaddleStroke.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string_view>

namespace PaddleTrial
{
namespace Q=Quartermaster;
namespace D=Driftwood;
using namespace Artisan;
#define VOYAGE(...) do { if (!(__VA_ARGS__)) { std::fprintf(stderr,"voyage %d: %s\n",__LINE__,#__VA_ARGS__); std::exit(1); } } while(false)

struct Trial { double Forward=0,Impulse=0; };
inline Trial Row(const PaddleGrip& Fitted,PaddleGrip Now)
{
    // Level, still water fixture. This calls the game's hull integrator.
    D::Hull H;
    H.count=1;
    D::State S;
    S.keel.z=-H.draft();
    D::Water Water[D::Contacts];
    const D::Water Wet{true,0.,-3.};
    for (auto& Point:Water) Point=Wet;
    const D::Water Blades[2]{Wet,{}};
    constexpr double Dt=1./120.;
    double Impulse=0;
    for (int Step=0;Step<240;++Step)
    {
        const int Side=Step<120 ? 1 : -1;
        const D::Stroke Input{(Step%120+.5)*Dt,0.,Side,1,Side,true};
        const D::Stroke Crew[2]{EquippedStroke(Fitted,Now,Input),{}};
        const auto Forces=D::advance(S,H,Water,Crew,Blades,{},Dt);
        VOYAGE(Forces.ground==0 && Forces.pressureN[1]==0);
        Impulse+=std::abs(Forces.pressureN[0])*Dt;
    }
    return {S.keel.x,Impulse};
}

struct Journey
{
    PaddlePlan Paddle;
    Q::PackGraph Graph;
    Q::CargoJourney Travel;
    std::array<Q::ItemHistory,5> History; // source, sawn billet, side blank, paddle and strip
};

inline void CheckVoyage(const Journey& J)
{
    const auto& P=J.Paddle;
    const auto& G=J.Graph;
    const auto& E=J.History;
    VOYAGE(ValidPaddleRecord(P) && Q::ValidCargo(J.Travel,G) && J.Travel.Phase==Q::CargoPhase::Arrived);
    VOYAGE(J.Travel.Item==26 && J.Travel.Destination==1 && E[3].Item==26 && E[4].Item==27);
    for (const auto Index : {3,4})
    {
        const auto Origins=Q::TraceOrigins(E[Index],E,true);
        VOYAGE(Origins.Status==Q::HistoryStatus::Complete && Origins.Count==1 && Origins.Origins[0].NaturalSource==4000);
        VOYAGE(E[Index].Parents[0]==Q::ItemRef{24,1004});
    }
    const auto Spare=Q::FindPack(G,P.Request.OffcutId);
    VOYAGE(Spare<G.Count && G.Nodes[Spare].Parent==3 &&
        G.Nodes[Spare].Shell.MassGrams==P.Geometry.DryOffcut+P.Geometry.WaterOffcut &&
        G.Nodes[Spare].Shell.EnvelopeMm==Q::Extents{1400,P.Geometry.OffcutWidthMm,40});
    const PaddleGrip Seat{{26,1006},G.World,G.Revision,9,23,1};
    const auto Grip=FitPaddle(P,E[2],E[3],G,Seat,true);
    VOYAGE(Grip==Seat && Q::FindPack(G,Grip.Canoe)<G.Count);
    VOYAGE(!FitPaddle(P,E[2],E[3],G,Seat,false).Member.Item);
    auto FalseLength=E[3];
    FalseLength.Facts.Known|=Q::KnownLength;
    FalseLength.Facts.LengthMm=1500;
    VOYAGE(!FitPaddle(P,E[2],FalseLength,G,Seat,true).Member.Item);
    for (auto Missing : {1u,26u,27u,999u})
    {
        auto Invalid=Seat;
        Invalid.Canoe=Missing;
        VOYAGE(!FitPaddle(P,E[2],E[3],G,Invalid,true).Member.Item);
    }
    auto Other=Seat;
    Other.Member.History=1007;
    VOYAGE(!FitPaddle(P,E[2],E[3],G,Other,true).Member.Item);
    const auto On=Row(Grip,Seat);
    auto Released=Q::MovePack(G,{G.World,G.Revision,26,3,true,true,true});
    VOYAGE(Released.Status==Q::PackResult::Ready);
    auto Withdrawn=Seat;
    Withdrawn.GraphRevision=Released.Graph.Revision;
    VOYAGE(!FitPaddle(P,E[2],E[3],Released.Graph,Withdrawn,true).Member.Item);
    const auto Off=Row(Grip,Withdrawn);
    VOYAGE(On.Impulse>0. && On.Forward>Off.Forward+.05 && Off.Impulse==0.);
    std::printf("PASS Driftwood CPU, 2 s, paddle 26:1006, offcut 27:1007, forward %.4f m vs %.4f m, blade |impulse| %.4f vs %.4f Ns\n",
        On.Forward,Off.Forward,On.Impulse,Off.Impulse);
}

inline Journey Travel(const PaddlePlan& P,const Q::PackGraph& G,const std::array<Q::ItemHistory,5>& Events)
{
    // The fixture resolves supports 3/2/1 to the rest, carrier and seated grip.
    const auto Start=Q::PrepareCargo(G,52,P.Request.PaddleId,2,1,true);
    const auto Lift=Q::AdvanceCargo(Start,G,{1,52,1,0,G.Revision,Q::CargoStep::Lift},{true,true,true});
    VOYAGE(Lift.Status==Q::CargoResult::Applied);
    const auto Arrive=Q::AdvanceCargo(Lift.Journey,Lift.Graph,{1,52,2,1,Lift.Graph.Revision,Q::CargoStep::Land},{true,true,true});
    VOYAGE(Arrive.Status==Q::CargoResult::Applied);
    Journey J{P,Arrive.Graph,Arrive.Journey,Events};
    CheckVoyage(J);
    return J;
}

inline void Write(const Journey& J,const char* Path)
{
    std::ofstream File(Path,std::ios::binary);
    const auto Put=[&](const auto& Bytes) { File.write(reinterpret_cast<const char*>(Bytes.data()),Bytes.size()); };
    Put(EncodePaddle(J.Paddle));
    Put(Q::EncodePackGraph(J.Graph));
    Put(Q::EncodeCargoJourney(J.Travel,J.Graph));
    for (const auto& E:J.History) Put(Q::EncodeItemHistory(E));
    File.close();
    VOYAGE(File.good());
}

inline void Read(const char* Path)
{
    std::ifstream File(Path,std::ios::binary);
    const auto Get=[&](auto Bytes) {
        File.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size());
        VOYAGE(File.good());
        return Bytes;
    };
    Journey J{};
    VOYAGE(DecodePaddle(Get(PaddleRecord{}),1,J.Paddle));
    VOYAGE(Q::DecodePackGraph(Get(Q::PackGraphRecord{}),1,J.Graph));
    VOYAGE(Q::DecodeCargoJourney(Get(Q::CargoRecord{}),J.Graph,J.Travel));
    for (auto& H:J.History) VOYAGE(Q::DecodeItemHistory(Get(Q::ItemHistoryRecord{}),1,H));
    VOYAGE(File.peek()==std::char_traits<char>::eof());
    CheckVoyage(J);
}
#undef VOYAGE
}
