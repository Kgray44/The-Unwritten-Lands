#include "../../Source/UnwrittenLands/Kestrel/LaunchSurvey.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
static void Check(bool Good,const char* Reason){if(!Good){std::fprintf(stderr,"%s\n",Reason);std::exit(1);}}
int main(){
    const auto Hill=[](Vec P){
        const double D=std::max(0.,P.x-8.);
        return LaunchGround{true,true,true,45.-.5*D};
    };
    auto R=SurveyLaunch({0,0,0},0.,{-5,0,0},Hill);
    Check(R.Valid&&R.Start.z==45.&&R.Jump.z==45.&&R.Drop10>=4.&&R.Drop25>=10.,"gentle run-up toward substantial downhill terrain");
    Check(!SurveyLaunch({0,0,0},Pi,{-5,0,0},Hill).Valid,"reverse has no launch drop");
    const auto Wet=[&](Vec P){auto A=Hill(P);if(P.x>=16.)A.Dry=false;return A;};
    Check(!SurveyLaunch({0,0,0},0.,{},Wet).Valid,"flooded flight corridor excluded");
    const auto Wall=[&](Vec P){auto A=Hill(P);if(P.x>=12.&&P.x<=14.)A.Height+=12.;return A;};
    Check(!SurveyLaunch({0,0,0},0.,{},Wall).Valid,"intermediate rising terrain excluded");
    const auto Steep=[&](Vec P){auto A=Hill(P);if(P.x<8.)A.Walkable=false;return A;};
    Check(!SurveyLaunch({0,0,0},0.,{},Steep).Valid,"unsafe approach excluded");
    const auto Missing=[&](Vec P){auto A=Hill(P);if(P.x>=30.)A.Valid=false;return A;};
    Check(!SurveyLaunch({0,0,0},0.,{},Missing).Valid,"unknown ground not treated as open air");
    Check(!SurveyLaunch({0,0,0},NAN,{},Hill).Valid,"invalid bearing rejected");
    Check(R.Score>SurveyLaunch({0,0,0},0.,{5,0,0},Hill).Score,"prefers headwind for same terrain");
    std::puts("Natural terrain launch survey PASS");
}
