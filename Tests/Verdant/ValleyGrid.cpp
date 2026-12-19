#include "../../Source/UnwrittenLands/Verdant/ValleyGrid.h"
#include "../../Source/UnwrittenLands/CoastLandform.h"
#include "../../Source/UnwrittenLands/CoastDischarge.h"
#include "../../Source/UnwrittenLands/Verdant/Terra/Valley.h"
#include <chrono>
#include <cassert>
#include <cstdio>
#include <limits>

#ifdef NDEBUG
#error Assertions required
#endif

namespace
{
using Grid=Verdant::FValleyGrid;
struct XY {double X,Y;};
struct Buffer : std::vector<XY>
{
    int Num() const {return int(size());}
    void Reset() {clear();}
    void Reserve(int N) {reserve(N);}
    void Emplace(double X,double Y) {push_back({X,Y});}
};
struct Sample {double Hardness,Bedrock,Moisture,TalusM,SedimentM;};
struct Reference
{
    std::vector<double> Cm;
    bool Bad=false;
    bool Valid() const {return Cm.size()==Grid::Count;}
    double HeightCm(int K) const {return Cm.at(K);}
    std::optional<Sample> MaterialAt(double X,double Y) const
    {
        if (std::abs(X)>512. || std::abs(Y)>512.) return {};
        return Sample{(512.+X)/1024.,(512.+Y)/1024.,.6,0.,Bad && X==.25 ? NAN : .12};
    }
};

void Trial(Coast::U32 Seed,Coast::U32 Expected)
{
    const Coast::Field Field{Seed,512.,84.};
    const auto Start=std::chrono::steady_clock::now();
    const auto Valley=Terra::Valley::Generate(Field);
    const auto A=Grid::Prepare(Field,Valley);
    assert(A && A->Digest()==Valley.Digest && Valley.Digest==Expected);
    const auto Ready=std::chrono::steady_clock::now();
    const auto Z=[&](int K){return A->HeightCm(K);};
    const auto Route=Coast::TraceCreek(Field,Terra::Valley::DrainageVersion,true,Z);
    assert(Route.Count==Valley.Course.Count && Route.Count>=2);
    Coast::Catchment Basin;
    Basin.Gather(Route,Z);
    Coast::Rill River;
    River.Build(Field,Route,Z,true,true,true);
    assert(River.Count>1);
    River.FocusRapids();
    Coast::Discharge Flow;
    Flow.Build(Field,River,[&](double X,double Y){return A->UncutMetres(X,Y).value();},true,&Route,&Basin);
    assert(Flow.End>0 && Flow.AreaM2>0. && Flow.Spring>0. && Flow.Rate>=Flow.Spring);
    assert(std::is_sorted(Flow.Supply.begin(),Flow.Supply.end()));
    Buffer P,U,V;
    int Distinct=0;
    for (int K=0;K<Grid::Count;++K)
    {
        const double X=Terra::Valley::X(K),Y=Terra::Valley::Y(K);
        P.Emplace(X*100.,Y*100.);
        if (std::abs(Coast::TerrainHeight(Field,7,X,Y)-Z(K)*.01)>1.) ++Distinct;
        if (K%257==256 || K/257==256) continue;
        const double SX=X+1.75,SY=Y+(K%2 ? 3.25 : 1.25);
        P.Emplace(100.*SX,100.*SY);
        assert(std::abs(A->UncutMetres(SX,SY).value()-Valley.At(SX,SY)->ElevationM)<1.e-8);
    }
    for (int I=0;I<River.Count;++I) P.Emplace(100.*River.Path[I].X,100.*River.Path[I].Y);
    assert(Verdant::FillValleyFields(Valley,P,U,V) && P.size()==V.size() && P.size()==U.size());
    for (size_t I=0;I<P.size();++I)
    {
        const auto Full=Valley.At(P[I].X*.01,P[I].Y*.01);
        assert(Full);
        const auto M=Verdant::Aesthetica::Watershed(*Full);
        assert(U[I].X==M.Hardness && U[I].Y==M.Bedrock && V[I].X==M.Moisture && V[I].Y==M.Deposit);
    }
    const auto Origin=Valley.At(0.,0.);
    assert(Origin && Origin->NormalZ>.74 && Origin->ElevationM>1.);
    std::printf("PASS %u v8 %08x generation=%.2f ms changed>1m=%d origin=%.2f length=%.2f area=%.2f spring=%.5f mouth=%.5f sections=%d\n",
        Seed,A->Digest(),std::chrono::duration<double,std::milli>(Ready-Start).count(),Distinct,
        Origin->ElevationM,Route.Points[Route.Count-1].DistanceM,Flow.AreaM2,Flow.Spring,Flow.Rate,Flow.End*5);
}
}

int main()
{
    // Feed the existing Windward grid through the new adapter as a control.
    // This verifies the bridge independently of Terra generation.
    const Coast::Field Field{1166,512.,84.};
    Reference R;
    Buffer P,U,V;
    assert(!Grid::Prepare(Field,R));
    auto Old=Coast::Scramble(Field.Seed^7);
    for (int K=0;K<Grid::Count;++K)
    {
        const double X=4.*(K%257-128),Y=4.*(K/257-128);
        const int Cm=int(std::round(100.*Coast::TerrainHeight(Field,7,X,Y)));
        R.Cm.push_back(Cm);
        P.Emplace(X*100.,Y*100.);
        Old=Coast::Scramble(Old^Coast::U32(Cm));
    }
    const auto A=Grid::Prepare(Field,R);
    assert(Old==0x84a44bd3 && A && A->Digest()!=Old && Grid::Prepare(Field,R)->Digest()==A->Digest());
    assert(!Grid::Prepare({1166,256.,84.},R) && !Grid::Prepare({1166,512.,90.},R));
    for (int K=0;K<Grid::Count;++K)
        assert(A->UncutMetres(P[K].X*.01,P[K].Y*.01)==R.Cm[K]*.01);
    assert(!A->UncutMetres(512.01,0.) && !A->UncutMetres(NAN,0.));
    const auto Z=[&](int K){return A->HeightCm(K);};
    const auto Route=Coast::TraceCreek(Field,7,true,Z);
    Coast::Catchment Basin;
    Basin.Gather(Route,Z);
    Coast::Rill River;
    River.Build(Field,Route,Z,true,true,true);
    River.FocusRapids();
    Coast::Discharge Flow;
    Flow.Build(Field,River,[&](double X,double Y){return A->UncutMetres(X,Y).value();},true,&Route,&Basin);
    assert(Flow.End>0 && Flow.AreaM2==5424. && Flow.Rate>Flow.Spring);
    for (int Y=-128;Y<128;++Y)
    for (int X=-128;X<128;++X)
    for (const double Offset:{.25,.5,.75})
    {
        const auto Q=Coast::RillFace(X+Offset,Y+Offset);
        const int K=(Q.Y+128)*257+Q.X+128;
        const double Expected=Q.At(Z(K),Z(K+Q.Step),Z(K+257*Q.Step))*.01;
        assert(std::abs(Expected-A->UncutMetres(4.*(X+Offset),4.*(Y+Offset)).value())<1.e-9);
    }
    R.Cm[128*257+128]+=1.;
    assert(Grid::Prepare(Field,R)->Digest()!=A->Digest() && A->HeightCm(128*257+128)==900.);
    for (double Invalid:{0.,.01,std::numeric_limits<double>::infinity()})
    {
        R.Cm[0]=Invalid;
        assert(!Grid::Prepare(Field,R));
    }
    R.Cm[0]=-2400.;
    P.Emplace(25.,-75.);
    assert(Verdant::FillValleyFields(R,P,U,V) && U.size()==P.size() && V.size()==P.size());
    assert(U.back().X==512.25/1024. && U.back().Y==511.25/1024. && V.back().Y==.25);
    R.Bad=true;
    assert(!Verdant::FillValleyFields(R,P,U,V) && U.empty() && V.empty());
    R.Bad=false;
    P.Emplace(51201.,0.);
    assert(!Verdant::FillValleyFields(R,P,U,V) && U.empty() && V.empty());
    std::printf("PASS Windward control %08x cells=65536 area=%.2f spring=%.6f mouth=%.6f\n",
        Old,Flow.AreaM2,Flow.Spring,Flow.Rate);
    Trial(1166,0xed5ba057u);
    Trial(31,0x03ce88fau);
    Trial(109,0x29f974d6u);
}
