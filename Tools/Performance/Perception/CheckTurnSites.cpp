// CPU-only lower bounds for Windward on 68ec903 and c633a31.
// Recheck the inputs with TurnCrossover before interpreting this fixture.
// These are candidate root centers. No culling, WPO or visibility verdict.
#include "../../../Source/UnwrittenLands/CoastObstacle.h"
#include "../../../Source/UnwrittenLands/StoneClearance.h"
#include <numbers>
#include "../../../Source/UnwrittenLands/Performance/Perception/WindwardIdentity.h"
#include <cstdio>
#include <vector>

namespace
{
constexpr Coast::Field Field{1166,512.,84.};
constexpr double Nominal=4800.;
constexpr double Radius=490.2; // Upper bound for the observed 490.1 cm, printed to one decimal.
struct Point { double X,Y; Coast::StoneSite Site{}; };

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
            Centers.push_back({100.*Site.X,100.*Site.Y,Site});
    }
    return Centers.size()==3000;
}

bool PossibleRim(const std::vector<Point>& Centers,int U,int V)
{
    // StoneOutline::EdgeGap includes the four cardinal axes. A cell
    // center farther outside any one of them cannot pass Gap < 152.
    // Banks never supply fringe. Keep every ambiguous non-bank cell.
    for (const Point& P:Centers)
        if (std::max(std::abs(P.X-(100.*U+50.)),std::abs(P.Y-(100.*V+50.)))<=Radius+152.)
            return true;
    return false;
}

// Conditional only. Tools/GroveArt.py::_boulder source vertices give the
// same plane supports as their ideal convex hull. The installed collision
// shape is not in the receipt. Never use this to discard a review window.
double AuthoredGap(const std::vector<Point>& Centers,double X,double Y)
{
    constexpr double Rad=std::numbers::pi/180.;
    struct Ring { double Z,RadiusFactor; };
    constexpr Ring Layers[]={{-62,.65},{-13,1.},{19,.97},{58,.84},{81,.6},{88,.27}};
    double Closest=1.e9;
    for (const Point& P:Centers)
    {
        const auto& S=P.Site;
        const double Yaw=S.Yaw*Rad,Roll=S.Roll*Rad;
        Coast::StoneOutline Hull;
        auto Include=[&](double A,double B,double C)
        {
            const double U=A*S.Scale;
            const double V=B*S.ScaleY*std::cos(Roll)+C*S.ScaleZ*std::sin(Roll);
            Hull.Include(P.X+U*std::cos(Yaw)-V*std::sin(Yaw),P.Y+U*std::sin(Yaw)+V*std::cos(Yaw));
        };
        for (auto [Z,F]:Layers)
        for (int J=0;J<19;++J)
        {
            const double T=J*20.*Rad;
            const double R=F*(1.+.103*std::sin(3.*T)+.052*std::cos(7.*T+Z*.024));
            const double A=103.*R*std::cos(T),B=81.*R*std::sin(T);
            Include(A+Z*.18,B,Z+.18*A-.067*B+5.*std::sin(5.*T+Z*.13));
        }
        Include(16.,0.,92.);
        Closest=std::min(Closest,Hull.EdgeGap(X,Y));
    }
    return Closest;
}

struct Window
{
    int Start,End; // Inclusive last stock through exclusive last candidate.
    int TileX,LowY,HighY;
    double MinEyeX;
};

bool Review(const std::vector<Point>& Centers,Window W,int ExpectedRoots,int ExpectedPadded,double ExpectedMin,
            int ExpectedNear=0)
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
            if (D<=Nominal)
            {
                // Sensitivity for GrassCover=1 only. Gap attenuation and
                // PathCover cannot exceed one, Habitat.Cover <= 1.02.
                const double Pocket=Coast::Ramp(-.48,.38,Field.Noise(X,B,1.25,413));
                const double Ceiling=1.021*(Part ? .12+.66*Pocket : .52);
                std::printf("  part=%d min_cm=%.3f roll=%.6f default_upper=%.6f\n",
                    Part,D,Rand(2),Ceiling);
                const double Gap=AuthoredGap(Centers,X*100.,B*100.);
                const double Limit=29.+103.*Rand(7);
                std::printf("  authored_gap=%.3f limit=%.3f\n",Gap,Limit);
                if (W.Start!=500 || (Part!=6 && Part!=9) || !(Gap>Limit+25.)) return false;
            }
            Padded+=D<=Nominal+43.;
        }
    }
    std::printf("[%d,%d) all_min_cm=%.2f all_near=%d candidates=%d min_cm=%.2f near=%d plus43=%d\n",
        W.Start,W.End,std::floor(100.*Unfiltered)/100.,AllNear,Roots,
        std::floor(100.*Minimum)/100.,Near,Padded);
    return Near==ExpectedNear && Padded==ExpectedPadded && Roots==ExpectedRoots &&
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
    if (!Review(Centers,{404,410,0,-4,3,4328.74},1800,0,4851.22)) return 5;
    if (!Review(Centers,{452,458,-2,-1,0,3720.74},1710,0,4926.03)) return 6;
    if (!Review(Centers,{500,506,-1,-4,3,3112.74},2016,7,4785.76,2)) return 7;
    if (!Review(Centers,{512,518,-2,-3,2,2960.74},936,1,4833.17)) return 8;
    if (!Review(Centers,{1310,1316,-2,-4,3,1972.74},1503,2,4819.94)) return 9;
    if (!Review(Centers,{1358,1364,-4,-1,0,1364.74},2007,0,4971.31)) return 10;
    if (!Review(Centers,{1382,1388,-4,-2,1,1060.74},828,1,4841.86)) return 11;
}
