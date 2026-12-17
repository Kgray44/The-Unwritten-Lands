// C++20. No engine, renderer, game state, or access to private recordings.
#include "../../../Source/UnwrittenLands/Performance/Perception/Channels.h"
#include "../../../Source/UnwrittenLands/Performance/Perception/MeadowTrace.h"
#include "../../../Source/UnwrittenLands/Performance/Perception/TileLedger.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <utility>

using namespace Unwritten::Perception;
namespace S=Unwritten::Streaming;

static void Check(bool Ok,int Line)
{
    if (!Ok) { std::fprintf(stderr,"FAIL line %d\n",Line); std::exit(1); }
}
#define EXPECT(Expr) Check(bool(Expr),__LINE__)

// +Z forward, reverse-Z perspective. Near can be the only depth plane.
static FProjection Camera(double Horizontal, double Aspect, double Near, double Far, double Sign=1.)
{
    FProjection::FMatrix M{};
    M[0][0]=1./std::tan(Horizontal*.5);
    M[1][1]=M[0][0]*Aspect;
    M[2][3]=Sign;
    M[2][2]=Far ? -Sign*Near/(Far-Near) : 0.;
    M[3][2]=Far ? Far*Near/(Far-Near) : Near;
    return FProjection::From(M);
}

static void Views()
{
    const auto C=Camera(1.5707963267948966,2.,.1,100.);
    EXPECT(C.Valid);
    EXPECT(!C.Potential({{0,0,101},{.1,.1,.2}}));
    EXPECT(!C.Potential({{0,0,-10},{1,1,1}}));
    EXPECT(C.Potential({{0,0,.02},{.1,.1,.1}}));
    EXPECT(C.Potential({{11,0,10},{1,.5,0}}));
    EXPECT(!C.Potential({{0,6,10},{.1,.5,.1}}));
    EXPECT(C.Potential({{0,6,10},{.1,.5,.1},1.}));
    EXPECT(C.Potential({{0,6,10},{-1,.5,.1}}));
    EXPECT(FProjection::From({}).Potential({{0,0,-8},{1,1,1}}));
    EXPECT(Camera(.3,4.,.01,0.).Potential({{0,0,1.e6},{.1,.1,.1}}));
    // Test against independently evaluated world-space corners. No box
    // containing any strictly visible corner may be rejected.
    int Seen=0;
    for (double Fov:{.18,1.2,2.9}) for (double Aspect:{.32,1.,4.})
    {
        const auto V=Camera(Fov,Aspect,.1,900.);
        for (int I=-55; I<=55; ++I) for (int J=-17; J<=17; ++J)
        {
            FBounds B{{I*2.,J*3.,20.+I*.5},{2.,3.,4.}};
            for (int K=0;K<8;++K)
            {
                const double X=B.Center.X+((K&1)?2.:-2.);
                const double Y=B.Center.Y+((K&2)?3.:-3.);
                const double Z=B.Center.Z+((K&4)?4.:-4.);
                if (Z>=.1 && Z<=900. && (std::max)(std::abs(X),std::abs(Y)*Aspect)<=Z*std::tan(.5*Fov))
                {
                    EXPECT(V.Potential(B));
                    ++Seen;
                }
            }
        }
    }
    EXPECT(Seen>1000);
    std::printf("visible corner witnesses %d\n",Seen);
}

static void Interest()
{
    const auto Yaw=[](double Degrees) {
        const double A=Degrees*3.141592653589793/360.;
        return FOrientation{0,std::sin(A),0,std::cos(A)};
    };
    const auto P=FForecast::Predict(Yaw(179),Yaw(-179),.1,.5,12.,8.,.05,2.,false);
    EXPECT(P.Usable && std::abs(P.Metres-9.)<1.e-9 && std::abs(P.Radians-.2245329252)<1.e-7);
    EXPECT(!FForecast::Predict({},Yaw(180),.01,.5,10.,8.,0.,0.,false).Usable);
    EXPECT(!FForecast::Predict({},Yaw(1),0.,.1,0.,0.,0.,0.,false).Usable);
    EXPECT(!FForecast::Predict({},Yaw(1),.03,.1,0.,0.,0.,0.,true).Usable);
    std::array<FView,2> Views{{{Camera(1.,1.,.1,500.),{},P,5,false},
                                {Camera(1.,1.,.1,500.,-1.),{},P,5,false}}};
    const std::array<FPlayer,2> Players{{{{0,0,-9},3},{{100,0,0},5}}};
    const FBounds Behind{{0,0,-10},{1,1,1}};
    FInputs Inputs{};
    Inputs.AuthorityPlayers=Players;
    Inputs.InterestedConnections=2;
    auto D=Evaluate(Behind,Inputs);
    EXPECT((D.Required&PhysicalChannels)==PhysicalChannels && !(D.Required&(Lighting|Bit(EChannel::Gpu))));
    EXPECT(D.PlayerUnion==1 && D.DirectViews==0 && D.Connections==2);
    const auto Remote=Evaluate({{101,0,0},{1,1,1}},Inputs);
    EXPECT(Remote.PlayerUnion==2 && !Remote.DirectViews);
    Inputs.Views=std::span(Views).first(1);
    Inputs.IndirectKnown=true;
    Inputs.IndirectMask=Bit(EChannel::Shadow)|Bit(EChannel::Reflection);
    Inputs.AudibleSource=true;
    D=Evaluate(Behind,Inputs);
    EXPECT(!D.DirectViews && D.PlayerUnion==1 && (D.Required&PhysicalChannels)==PhysicalChannels);
    EXPECT((D.Required&Inputs.IndirectMask)==Inputs.IndirectMask && (D.Required&Bit(EChannel::Audio)));
    EXPECT(!(D.Required&Bit(EChannel::Visual)) && (D.Required&Bit(EChannel::Gpu)));
    Inputs.Views=Views;
    D=Evaluate(Behind,Inputs);
    EXPECT(D.DirectViews==2 && D.PlayerUnion==1 && D.Connections==2 && !(D.Required&D.Optional));
    D=Evaluate({{0,0,300},{1,1,1}},Inputs);
    EXPECT(D.DirectViews==1 && !D.PlayerUnion && !(D.Required&Bit(EChannel::Collision)));
    Inputs.IndirectKnown=false;
    EXPECT((Evaluate(Behind,Inputs).Required&Lighting)==Lighting);
    FObservation O{1,5,80,true};
    EXPECT(O.CanDeferDetail(1,Views[0],82));
    EXPECT(!O.CanDeferDetail(1,Views[0],83) && !O.CanDeferDetail(2,Views[0],82));
    Views[0].Cut=true;
    EXPECT(!O.CanDeferDetail(1,Views[0],81));
    FSnapshot Snapshot{};
    Snapshot.Complete=true;
    EXPECT(!Snapshot.MayDisplay(false) && Snapshot.MayDisplay(true) && !Snapshot.Visible && !Snapshot.Submitted);
    Snapshot.Photograph=true;
    EXPECT(!Snapshot.MayDisplay(true));
}

static void Lifetime()
{
    const FRegion R{{1166,3,512.,84.,17,3,true},-1,1,0};
    auto K=R.LegacyChunk(S::ELayer::Terrain);
    EXPECT(K && K->Chunk.X==-1);
    FRegion V5=R;
    V5.Recipe.Version=5;
    EXPECT(!V5.LegacyChunk(S::ELayer::Terrain));
    S::TChunkQueue<4> Queue(65536,8192);
    EXPECT(Queue.Begin(K->Recipe));
    auto A=Queue.Request(K->Chunk,8192);
    EXPECT(A && Queue.Take({}).has_value());
    Queue.Reset();
    EXPECT(!Queue.Complete(*A,4096));
    FChannelState Active, Replacement;
    FToken Old{V5,1,1,EChannel::Collision};
    FToken New{V5,1,2,EChannel::Collision};
    EXPECT(Active.Begin(Old,1,Safety) && Active.Confirm(Old,2,true) && Active.Activate(Old,10,true));
    EXPECT(!Active.Retire(11,true) && !Active.Cancel(Old));
    EXPECT(Replacement.Begin(New,3,Safety));
    EXPECT(!Replacement.Confirm(Old,4,true) && !Replacement.Confirm(New,4,false));
    EXPECT(Replacement.Confirm(New,5,true));
    EXPECT(!Active.Retire(11,true,&Replacement) && !Replacement.Activate(New,9,false));
    EXPECT(Replacement.Activate(New,12,true) && !Active.Retire(9,true,&Replacement));
    auto Wrong=Replacement;
    Wrong.Ticket.Channel=EChannel::Visual;
    EXPECT(!Active.Retire(11,true,&Wrong));
    EXPECT(Active.Retire(11,true,&Replacement));
    EXPECT(!Active.Release(Old,true,false,0) && !Active.Release(Old,true,true,1));
    EXPECT(Active.Release(Old,true,true,0) && !Active.Begin(Old,12,Safety));
    New.Epoch=2;
    EXPECT(Active.Begin(New,13,Safety) && Active.Cancel(New) && !Active.Confirm(New,14,true));
    EXPECT(Active.Release(New,true,true,0));
}

static void Scale()
{
    using FKey=std::pair<std::int64_t,std::int64_t>;
    std::set<FKey> Oracle;
    const auto V=Camera(1.3,1.6,.1,120.);
    const auto Query=[&](const FBounds& B){return B.Touches({-5,7,0},94.) && V.Potential(B);};
    for (int I=-32;I<32;++I) for (int J=-32;J<32;++J)
        if (Query({{I*12.+6.,J*12.+6.,4.},{6.,6.,12.},2.})) Oracle.emplace(I,J);
    EXPECT(!Oracle.empty());
    for (unsigned Depth:{6u,10u,15u,20u})
    {
        std::set<FKey> Found;
        const std::int64_t Min=-(std::int64_t{1}<<(Depth-1));
        const auto R=Traverse(Min,Min,Depth,12.,-8.,16.,2.,4096,Query,
            [&](auto X,auto Y,const FBounds&){Found.emplace(X,Y);});
        EXPECT(R.Complete && Found==Oracle && R.Leaves==Oracle.size());
        std::printf("depth %u tested %llu leaves %llu\n",Depth,
                    static_cast<unsigned long long>(R.Tested),static_cast<unsigned long long>(R.Leaves));
    }
    EXPECT(!Traverse(0,0,18,12.,-8.,16.,2.,32,[](const auto&){return true;},[](auto...){ }).Complete);
}

static void Trace()
{
    namespace O=Unwritten::Observatory;
    const auto Projection=Camera(1.,1.,.1,500.);
    const auto Render=std::make_unique<O::FViewJournal>(O::EViewRole::Host);
    const O::FViewLayout Layout{500,300,800,480,1.f};
    for (unsigned T=105;T<=109;++T) Render->Append({T,Layout,T+3,75.f,false});
    for (unsigned Fault=0;Fault<=8;++Fault)
    {
        auto Game=std::make_unique<FMeadowTrace>();
        for (unsigned T=105;T<=109;++T)
        {
            if ((Fault==1 && T==106) || (Fault==2 && T==109)) continue;
            FMeadowRow Row{};
            Row.Frame=T;
            Row.ViewKey=T+3+(Fault==3 && T==107 ? 1:0);
            Row.Microseconds=T-100.;
            if (T!=107)
            {
                Row.Add(Projection,{{0,0,8},{1,1,1}},7);
                Row.Add(Projection,{{0,0,-10},{1,1,1}},10);
                Row.Add({},{{0,0,-8},{1,1,1}},12);
            }
            if (Fault==4) Row.Microseconds=-1.;
            if (Fault==5) Row.Potential=513;
            if (Fault==6) Row.Instances=1;
            Game->Append(Row);
            if (Fault==7) Game->Append(Row);
        }
        if (Fault==8) Game->Reject();
        const auto Result=Game->Finish(*Render,100,14);
        EXPECT(bool(Result)==(Fault==0));
        if (!Result) continue;
        EXPECT(Result->Samples==4 && Result->Empty==1 && Result->Components==9);
        EXPECT(Result->Instances==87 && Result->Outside==3 && Result->Unknown==3 && Result->Potential==3);
        EXPECT(Result->MaxUs==8. && Result->TotalUs==26.);
        EXPECT(!Game->Finish(*Render,101,14) && !Game->Finish(*Render,100,10));
    }
    std::printf("trace bytes per world %zu\n",sizeof(FMeadowTrace));
}

static void Keys()
{
    constexpr int MeadowLimit=Unwritten::Meadow::MaxResident;
    FTileLedger Ledger;
    std::array<FTileSample,3> First{{{2,1,0},{-1,0,9},{0,1,1}}};
    auto R=Ledger.Observe(First,1.,2,10);
    EXPECT(R && R->Keys==3 && R->Bare==1 && !R->Added && !R->Removed);
    std::swap(First[0],First[2]);
    R=Ledger.Observe(First,2.,2,10);
    EXPECT(R && !R->Added && !R->Removed);
    std::array<FTileSample,1> Only{{{0,1,3}}};
    R=Ledger.Observe(Only,3.,1,3);
    EXPECT(R && R->Removed==2 && R->Resized==1);
    R=Ledger.Observe(First,9.5,2,10);
    EXPECT(R && R->Returned==2 && R->SamePopulation==2 && R->ReturnedPlants==9 && R->Added==2);
    EXPECT(Ledger.Observe({},10.,0,0));
    First[0].Plants=5;
    R=Ledger.Observe(First,10.1,2,6);
    EXPECT(R && R->Returned==3 && R->SamePopulation==2 && R->ReturnedPlants==1);
    EXPECT(Ledger.Observe({},11.,0,0));
    R=Ledger.Observe(First,17.51,2,6);
    EXPECT(R && !R->Returned && R->Expired==3);
    EXPECT(!Ledger.Observe(First,17.,2,6) && !Ledger.Observe(First,18.,2,6));
    std::array<FTileSample,MeadowLimit> Full{};
    for (int I=0;I<MeadowLimit;++I) Full[I].X=I-90;
    FTileLedger Capacity;
    EXPECT(Capacity.Observe(Full,0.,0,0));
    R=Capacity.Observe({},1.,0,0);
    EXPECT(R && R->Removed==MeadowLimit && R->Evicted==MeadowLimit-24);
    R=Capacity.Observe(Full,1.1,0,0);
    EXPECT(R && R->Returned==24 && R->SamePopulation==24 && R->SameBare==24 && R->Bare==MeadowLimit);
    Full[1]=Full[0];
    EXPECT(!FTileLedger{}.Observe(Full,0.,0,0));
    EXPECT(!FTileLedger{}.Observe(First,0.,1,6));
    EXPECT(!FTileLedger{}.Observe(First,0.,2,5));
    std::array<FTileSample,MeadowLimit+1> Excess{};
    EXPECT(!FTileLedger{}.Observe(Excess,0.,0,0));
    Only[0].Plants=1441;
    EXPECT(!FTileLedger{}.Observe(Only,0.,1,1441));

    auto J=std::make_unique<FKeyJournal>();
    FMeadowSummary Ref{};
    Ref.Samples=4;
    Ref.Components=5;
    for (unsigned F=104;F<=109;++F)
    {
        const FTurnover Row{F==106 ? 3u : 2u,1u,F==106 ? 1u : 0u,F==107 ? 1u : 0u};
        EXPECT(J->Push(F,Row,double(F-100)));
    }
    auto T=J->Collect(100,14,Ref);
    EXPECT(T && T->Sum.Keys==9 && T->Sum.Bare==4 && T->PeakKeys==3 && T->MaxRemoved==1);
    EXPECT(T->StartKeys==2 && T->EndKeys==2 && T->TotalUs==26. && T->PeakUs==8.);
    EXPECT(!J->Collect(101,14,Ref));
    --Ref.Components;
    EXPECT(!J->Collect(100,14,Ref));
    ++Ref.Components;
    EXPECT(!J->Push(111,{},2.) && !J->Collect(100,14,Ref));
    J=std::make_unique<FKeyJournal>();
    EXPECT(!J->Push(104,{},-1.));
    J=std::make_unique<FKeyJournal>();
    EXPECT(!J->Push(104,{},std::numeric_limits<double>::quiet_NaN()));
    J=std::make_unique<FKeyJournal>();
    for (unsigned F=105;F<=109;++F) EXPECT(J->Push(F,{},.01));
    Ref.Components=0;
    EXPECT(!J->Collect(100,14,Ref)); // absent predecessor
    EXPECT(!J->Collect((std::numeric_limits<std::uint64_t>::max)()-10,14,Ref));
    EXPECT(J->Push(110,{},.01) && J->Collect(101,14,Ref));
    EXPECT(!J->Push(110,{},.01) && !J->Collect(101,14,Ref));
    std::printf("key ledger %zu journal %zu bytes per world\n",sizeof(FTileLedger),sizeof(FKeyJournal));
}

int main()
{
    Views();
    Interest();
    Lifetime();
    Scale();
    Trace();
    Keys();
    std::puts("PASS");
}
