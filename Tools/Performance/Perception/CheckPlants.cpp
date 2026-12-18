// Standalone C++20. Synthetic source arrays and the real turnover ledger.
#include "../../../Source/UnwrittenLands/Performance/Perception/PlantJournal.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

using namespace Unwritten::Perception;
static void Check(bool Ok,int Line)
{
    if (!Ok) { std::fprintf(stderr,"FAIL at line %d\n",Line); std::exit(1); }
}
#define EXPECT(Expr) Check(bool(Expr),__LINE__)

namespace
{
using Tiles=std::vector<FTileSample>;
constexpr std::uint64_t Start=1ull<<35;

struct FRun
{
    FTileLedger Keys;
    std::unique_ptr<FPlantJournal> Probe=std::make_unique<FPlantJournal>();
    FKeyTotals Reference{};
    unsigned Step{},Reads{};

    void Add(FTileSample T,int Fault=0)
    {
        Probe->Record(Start+Step,T,T.Plants ? 77+(Fault==3) : 0,[&](unsigned I)
        {
            ++Reads;
            const auto Index=Fault==2 && I<2 ? 1-I : I;
            double X=Index+double(T.X)*10.;
            if (Fault==1 && I==1) X=std::nextafter(X,X+1.);
            if (Fault==4) X=std::numeric_limits<double>::infinity();
            return FPlantJournal::FValues{X,4.,1.,0.,0.,Fault==5 ? -0. : 0.,1.,1.,1.,1.};
        });
    }

    FTurnover Push(Tiles Current,double Time)
    {
        unsigned Populated=0,Plants=0;
        for (auto T:Current) { Plants+=T.Plants; Populated+=T.Plants!=0; }
        const auto R=Keys.Observe(Current,Time,Populated,Plants,&Probe->Changes);
        EXPECT(R && Probe->Push(Start+Step,*R,Current));
        if (Step>=5)
        {
            Reference.Sum.SamePopulation+=R->SamePopulation;
            Reference.Sum.SameBare+=R->SameBare;
        }
        ++Step;
        return *R;
    }

    FPlantMatches Finish()
    {
        const auto R=Probe->Collect(Start,Step+4,Reference);
        EXPECT(R && !Probe->Collect(Start,Step+5,Reference));
        auto Wrong=Reference;
        ++Wrong.Sum.SamePopulation;
        EXPECT(!Probe->Collect(Start,Step+4,Wrong));
        return *R;
    }
};

static FPlantMatches RoundTrip(int Fault,unsigned Population=2,bool Initial=false,double Return=8.5)
{
    FRun R;
    const FTileSample T{-1,3,Population};
    R.Push(Initial ? Tiles{T} : Tiles{},0.);
    if (!Initial) R.Add(T);
    R.Push({T},1.);
    R.Push({},2.);
    R.Push({},3.);
    R.Push({},4.);
    auto Next=T;
    if (Fault==6) ++Next.Plants;
    R.Add(Next,Fault);
    const auto D=R.Push({Next},Return);
    EXPECT(D.Returned==unsigned(Return<=8.5) && D.Expired==unsigned(Return>8.5));
    EXPECT(D.SameBare==unsigned(!Population && !Next.Plants));
    if (Population>FPlantJournal::Limit) EXPECT(!R.Reads);
    R.Push({Next},Return+.01);
    return R.Finish();
}

static void Burst()
{
    FRun R;
    Tiles Current;
    R.Push({},0.);
    // Build 176 active and 24 retired. Reverse generation order relative
    // to sorted census, then turn over four more at peak slot occupancy.
    for (int Group=0;Group<50;++Group)
    {
        if (Group>=44) Current.erase(Current.begin(),Current.begin()+4);
        for (int I=3;I>=0;--I)
        {
            const FTileSample T{Group*4+I,0,144};
            Current.push_back(T);
            R.Add(T);
        }
        std::sort(Current.begin(),Current.end());
        R.Push(Current,R.Step*.01);
    }
    EXPECT(Current.size()==176);
    Current.erase(Current.begin(),Current.begin()+4);
    for (int I:{10,22,0,9})
    {
        FTileSample T{I,0,144};
        Current.push_back(T);
        R.Add(T,I==10 ? 2 : 0);
    }
    const auto D=R.Push(Current,1.);
    EXPECT(D.Returned==4 && !D.Evicted && D.Removed==4);
    const auto E=R.Push({},2.);
    EXPECT(E.Removed==176 && E.Evicted==176);
    R.Add({199,0,144});
    R.Add({0,0,144});
    const auto A=R.Push({{199,0,144},{0,0,144}},2.1);
    EXPECT(A.Returned==1 && A.SamePopulation==1);
    R.Push({},3.);
    const auto V=R.Finish();
    EXPECT(V.Exact==4 && V.Changed==1 && V.Compared()==5);
}

static void Reject()
{
    for (unsigned Fault=0;Fault<6;++Fault)
    {
        FRun R;
        R.Push({},0.);
        const FTileSample T{1,1,2};
        if (Fault==0) R.Add(T,4);
        if (Fault==1) { R.Add(T); R.Add(T); }
        if (Fault==2) R.Add({1,1,3});
        if (Fault==3) R.Add({0,1,2});
        if (Fault==4) R.Probe->Record(Start+2,T,77,[](unsigned){return FPlantJournal::FValues{};});
        // Fault 5 supplies no placement.
        Tiles List{T};
        const auto D=R.Keys.Observe(List,1.,1,2,&R.Probe->Changes);
        EXPECT(D && !R.Probe->Push(Start+1,*D,List) && !R.Probe->Push(Start+1,*D,List));
    }
    FTileLedger L;
    FKeyChanges C;
    EXPECT(L.Observe({},0.,0,0,&C));
    Tiles Many{{0,0,0},{1,0,0},{2,0,0},{3,0,0},{4,0,0}};
    EXPECT(!L.Observe(Many,1.,0,0,&C));
}
}

int main()
{
    EXPECT(RoundTrip(0).Exact==1);
    for (int I:{1,2,3,5}) EXPECT(RoundTrip(I).Changed==1);
    EXPECT(RoundTrip(0,0).Compared()==0);
    EXPECT(RoundTrip(6).Compared()==0);
    EXPECT(RoundTrip(0,2,true).Missing==1);
    EXPECT(RoundTrip(0,144).Exact==1);
    EXPECT(RoundTrip(0,153).Exact==1);
    EXPECT(RoundTrip(1,153).Changed==1);
    EXPECT(RoundTrip(0,160).Exact==1);
    EXPECT(RoundTrip(0,161).Oversize==1);
    EXPECT(RoundTrip(0,1440).Oversize==1);
    EXPECT(RoundTrip(0,2,false,8.50001).Compared()==0);
    Burst();
    Reject();
    std::printf("PASS ordered plant recurrence journal=%zu row=%zu bytes\n",
                sizeof(FPlantJournal),sizeof(FPlantMatches));
}
