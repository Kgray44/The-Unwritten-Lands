// CPU-only lower bounds for the four late Windward batches on 68ec903.
// Recheck the inputs with TurnCrossover before interpreting this fixture.
// These are candidate root centers. No culling, WPO or visibility verdict.
#include "../../../Source/UnwrittenLands/CoastObstacle.h"
#include "../../../Source/UnwrittenLands/Performance/Perception/WindwardIdentity.h"
#include <cstdio>
#include <vector>

namespace
{
constexpr Coast::Field Field{1166,512.,84.};
constexpr double Nominal=4800.;
constexpr double Radius=490.2; // Upper bound for the observed 490.1 cm, printed to one decimal.
struct Point { double X,Y; };

bool Build(std::vector<Point>& Centers)
{
    std::vector<double> Grid(257*257);
    Coast::U32 Digest=Coast::Scramble(Field.Seed^7u);
    for (int K=0;K<257*257;++K)
    {
        const double X=(K%257-128)*4., Y=(K/257-128)*4.;
        Grid[K]=100.*Coast::TerrainHeight(Field,7,X,Y);
        Digest=Coast::Scramble(Digest^Coast::U32(int(std::floor(Grid[K]+.5))));
    }
    Unwritten::Perception::FWindwardIdentity World;
    if (!World.Observe(7,int(Field.Seed),Field.Radius,Field.Relief,Digest)) return false;
    const auto Z=[&](int K){return Grid.at(K);};
    const int Cells=int(Field.Radius/5.5);
    for (int J=-Cells;J<Cells;++J)
    for (int I=-Cells;I<Cells;++I)
    {
        Coast::StoneSite Site{};
        if (Coast::BoulderAt(Field,I,J,Coast::HasCoves(7),Z,Site))
            Centers.push_back({100.*Site.X,100.*Site.Y});
    }
    return Centers.size()==3000;
}

bool PossibleRim(const std::vector<Point>& Centers,int U,int V)
{
    // StoneOutline::EdgeGap includes the four cardinal axes. A cell
    // center farther outside any one of them cannot pass Gap < 152.
    // Banks never supply fringe. Keep every ambiguous non-bank cell.
    for (Point P:Centers)
        if (std::max(std::abs(P.X-(100.*U+50.)),std::abs(P.Y-(100.*V+50.)))<=Radius+152.)
            return true;
    return false;
}

struct Window
{
    int Start,End; // Inclusive last stock through exclusive last reuse.
    int TileX,LowY,HighY;
    double MinEyeX;
};

bool Review(const std::vector<Point>& Centers,Window W,int ExpectedRoots,int ExpectedPadded,double ExpectedMin)
{
    // All eyes are east of every candidate, Y=0. Round the two-decimal
    // XY log outwards by 0.01 cm in distance, including both components.
    double Minimum=1.e9,Unfiltered=1.e9;
    int Near=0,Padded=0,AllNear=0,Roots=0;
    for (int Y:{W.LowY,W.HighY})
    for (int V=12*Y;V<12*Y+12;++V)
    for (int U=12*W.TileX;U<12*W.TileX+12;++U)
    {
        const bool Rim=PossibleRim(Centers,U,V);
        for (int Part=0;Part<10;++Part)
        {
            const auto Rand=[&](Coast::U32 Salt){return Coast::Unit(Field.Seed,U,V,114+Salt+Part*401);};
            const double X=U+(Part ? ((Part-1)%3+.05+.9*Rand(0))/3. : .04+.92*Rand(0));
            const double B=V+(Part ? ((Part-1)/3+.05+.9*Rand(1))/3. : .04+.92*Rand(1));
            const double D=std::hypot(W.MinEyeX-X*100.,B*100.)-.01;
            Unfiltered=std::min(Unfiltered,D);
            AllNear+=D<=Nominal;
            if (Part && !Rim) continue;
            // Omit terrain, gap, habitat, density and fit rejections.
            // Seat changes elevation and scale only, never X or Y.
            ++Roots;
            Minimum=std::min(Minimum,D);
            Near+=D<=Nominal;
            Padded+=D<=Nominal+43.;
        }
    }
    std::printf("[%d,%d) all_min_cm=%.2f all_near=%d candidates=%d min_cm=%.2f near=%d plus43=%d\n",
        W.Start,W.End,std::floor(100.*Unfiltered)/100.,AllNear,Roots,
        std::floor(100.*Minimum)/100.,Near,Padded);
    return Near==0 && Padded==ExpectedPadded && Roots==ExpectedRoots &&
           Minimum>=ExpectedMin && Minimum<ExpectedMin+.01;
}
}

int main()
{
    std::vector<Point> Centers;
    if (!Build(Centers)) return 1;
    if (!PossibleRim({{692.2,50.}},0,0) || PossibleRim({{692.3,50.}},0,0)) return 2;
    if (!Review(Centers,{608,614,-3,-3,2,1744.74},1188,1,4819.23)) return 3;
    if (!Review(Centers,{656,668,-1,-5,4,1060.74},972,0,4931.24)) return 4;
}
