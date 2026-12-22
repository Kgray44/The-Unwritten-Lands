#include "../../Source/UnwrittenLands/Quartermaster/TravelFit.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
static void Check(bool b, const char* What) { if (!b) { std::fprintf(stderr,"%s\n", What); std::exit(1); } }
int main()
{
    const PackLimits daypack{8000,18000,{600,350,250},{600,350,250}};
    const PackedForm blanket{1500,12000,{500,180,180}};
    const PackedForm iron{5000,640,{150,100,110}};
    const PackedForm pole{2000,4000,{3000,40,40}};
    Check(AssessFit(daypack,{},blanket)==Fit::Fits,"blanket fits");
    Check(AssessFit(daypack,{1500,12000},iron)==Fit::Fits,"compact iron uses little space");
    Check(AssessFit(daypack,{},pole)==Fit::Aperture,"long rigid piece does not fit despite low volume");
    Check(AssessFit(daypack,{5000,0},iron)==Fit::Mass,"remaining mass is distinct");
    Check(AssessFit(daypack,{0,7000},blanket)==Fit::Volume,"remaining volume is distinct");
    Check(AssessFit(daypack,{}, {1,1,{250,600,350}})==Fit::Fits,"allowed orthogonal rotation");
    Check(AssessFit({8000,18000,{600,200,200},{600,350,250}},{}, {1,1,{300,240,220}})==Fit::Aperture,"shell opening distinct from bay");
    Check(AssessFit(daypack,{8001,1},iron)==Fit::Invalid,"corrupt existing load diagnosed");
    Check(AssessFit(daypack,{}, {0,10,{1,2,3}})==Fit::Invalid,"invalid profile rejected");
    Check(ComfortLoss(8000,8000)==0 && ComfortLoss(8001,8000)<0.000001,"no comfort threshold cliff");
    Check(ComfortLoss(10000,8000)==0.5 && ComfortLoss(12000,8000)==1,"smooth bounded comfort");
    std::puts("PASS Quartermaster TravelFit: shape, capacity, bounded comfort");
}
