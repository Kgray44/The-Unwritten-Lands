#include "../../Source/UnwrittenLands/Artisan/Dugout.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
static void Check(bool b,const char* why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    Billet b{1,10,4,4600,1000,600,1380000,200000,true,{}};
    DugoutShape d;d.Count=3;d.PaddleLengthMm=1400;d.PaddleWidthMm=200;d.PaddleDepthMm=40;d.MinWallMm=30;d.MinFloorMm=35;d.SeatMm=2300;
    d.Parts[0]={800,450,350,0,0};d.Parts[1]={3000,750,500,650,420};d.Parts[2]={800,450,350,0,0};
    auto r=AssessDugout(b,d,true);
    Check(r.Status==FitStatus::Ready,"sound hull and separately reserved paddle stock");
    Check(r.DryHull+r.DryPaddle+r.DryRemnants==b.DryGrams,"no material creation");
    Check(r.WaterHull+r.WaterPaddle+r.WaterRemnants==276000,"water accounted");
    auto deeper=d;deeper.Parts[1].HollowDepthMm=450;
    auto s=AssessDugout(b,deeper,true);
    Check(s.Status==FitStatus::Ready && s.Hull.Kg<r.Hull.Kg && s.ExteriorM3==r.ExteriorM3,"hollowing changes mass not exterior displacement");
    auto tooThin=d;tooThin.Parts[1].HollowWidthMm=740;
    Check(AssessDugout(b,tooThin,true).Status==FitStatus::DoesNotFit,"wall thickness");
    auto overlap=d;overlap.Parts[1].OuterWidthMm=900;
    Check(AssessDugout(b,overlap,true).Status==FitStatus::DoesNotFit,"reserved paddle stock not overlapped");
    auto seat=d;seat.SeatMm=50;
    Check(AssessDugout(b,seat,true).Status==FitStatus::DoesNotFit,"closed end cannot seat");
    auto wet=b;wet.MoisturePpm=98;
    auto wetHull=AssessDugout(wet,d,true);
    auto paddleStock=wetHull.PaddleBlank;paddleStock.Id=11;
    auto carved=AssessPaddle(paddleStock,DefaultPaddle(paddleStock),true);
    Check(carved.Status==FitStatus::Ready&&carved.WaterOutput+carved.WaterOffcut+carved.WaterWaste==wetHull.WaterPaddle,"nested exact water accounting");
    Check(r.Hull.CenterM[2]>0 && r.Hull.DiagonalKgM2[1]>0,"body mass descriptors");
    std::puts("PASS Artisan AT03: hull/paddle partition, wall limits, mass and exterior geometry, seat clearance");
}
