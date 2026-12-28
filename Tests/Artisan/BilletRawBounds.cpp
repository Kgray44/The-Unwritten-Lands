#include "../../Source/UnwrittenLands/Artisan/FirstPaddle.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <cstring>
using namespace Artisan;
static void Check(bool ok,const char* msg){if(!ok){std::fprintf(stderr,"%s\n",msg);std::exit(1);}}
int main(int argc,char** argv){
    Billet b{1,10,4,1400,200,40,5600,250000,true,{}};
    if(argc==2&&std::strcmp(argv[1],"bounded-red")==0){
        b.LengthMm=5001;Check(Volume(b)==0,"outside supported raw volume bound");return 0;
    }
    int good=0,bad=0;
    for(int l:{500,1100,1400,1800,5000})for(int w:{40,100,200,1000})for(int d:{10,25,40,1000})
    for(std::int64_t ppm:{0,1,250000,1000000,2000000}){
        b.LengthMm=l;b.WidthMm=w;b.DepthMm=d;b.DryGrams=std::int64_t(l)*w*d/2000;
        if(!b.DryGrams)b.DryGrams=1;
        b.MoisturePpm=ppm;b.ExactWaterGrams=-1;
        const auto expect=(b.DryGrams*ppm+500000)/1000000;
        Check(Volume(b)==std::int64_t(l)*w*d&&WaterGrams(b)==expect,"valid raw measurements unchanged");
        b.ExactWaterGrams=expect;Check(WaterGrams(b)==expect,"exact partition retained");++good;
    }
    b={1,10,4,1400,200,40,5600,250000,true,{}};
    for(int v:{std::numeric_limits<int>::min(),-1,0,5001,std::numeric_limits<int>::max()}){
        auto x=b;x.LengthMm=v;Check(!Volume(x),"invalid length");++bad;
    }
    for(int v:{std::numeric_limits<int>::min(),-1,0,1001,std::numeric_limits<int>::max()}){
        auto x=b;x.WidthMm=v;Check(!Volume(x),"invalid width");x=b;x.DepthMm=v;Check(!Volume(x),"invalid depth");bad+=2;
    }
    for(std::int64_t v:{std::numeric_limits<std::int64_t>::min(),std::int64_t(-1),std::int64_t(0),std::int64_t(10000001),std::numeric_limits<std::int64_t>::max()}){
        auto x=b;x.DryGrams=v;Check(WaterGrams(x)==-1&&!ValidBillet(x),"invalid dry mass");++bad;
    }
    for(std::int64_t v:{std::numeric_limits<std::int64_t>::min(),std::int64_t(-1),std::int64_t(2000001),std::numeric_limits<std::int64_t>::max()}){
        auto x=b;x.MoisturePpm=v;Check(WaterGrams(x)==-1&&!ValidBillet(x),"invalid moisture");++bad;
    }
    for(std::int64_t v:{std::numeric_limits<std::int64_t>::min(),std::int64_t(-2),std::int64_t(1397),std::int64_t(1403),std::numeric_limits<std::int64_t>::max()}){
        auto x=b;x.ExactWaterGrams=v;Check(WaterGrams(x)==-1&&!ValidBillet(x),"invalid exact water");++bad;
    }
    for(std::int64_t v:{1398,1399,1400,1401,1402}){auto x=b;x.ExactWaterGrams=v;Check(WaterGrams(x)==v&&ValidBillet(x),"bounded original rounding tolerance");++good;}
    std::printf("PASS %d valid bounded measurements, %d malformed raw getter cases\n",good,bad);
}
