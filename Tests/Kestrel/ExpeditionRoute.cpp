#include "../../Source/UnwrittenLands/Kestrel/ExpeditionRoute.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;
void Check(bool c,const char* why){if(!c){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
 auto At=[](Vec p){return LaunchGround{true,!(p.x>=8&&p.x<=18&&std::abs(p.y)<8),true,.04*p.x};};
 const auto a=FindExpeditionRoute({0,0,0},{30,0,0},At);
 Check(a.Valid&&a.Points.size()>2&&a.DistanceM>30,"dogleg around water");
 Check(a.Points.back().x==30&&a.Points.back().y==0,"exact target");
 for(auto p:a.Points)Check(At(p).Dry,"dry waypoint");
 auto wet=[](Vec p){return LaunchGround{true,p.x<5||p.x>20,true,0};};
 Check(!FindExpeditionRoute({0,0,0},{30,0,0},wet).Valid,"no crossing flooded infinite barrier");
 auto steep=[](Vec p){return LaunchGround{true,true,true,p.x>9?20.:0.};};
 Check(!FindExpeditionRoute({0,0,0},{24,0,0},steep).Valid,"no cliff crossing");
 auto safe=[](Vec){return LaunchGround{true,true,true,0};};
 Check(!FindExpeditionRoute({0,0,0},{1000,0,0},safe).Valid,"bounded route radius");
 const LaunchCandidate tail{true,{-63,0,30},{-55,0,32},{1,0,0},7,18,30};
 const LaunchCandidate head{true,{21,168,83},{15,162,84},{-.707,-.707,0},8,20,40};
 Check(ExpeditionLaunchRank(tail,{0,0,0},{6,2,0})< -1.e8,"nearest tailwind rejected");
 Check(ExpeditionLaunchRank(head,{0,0,0},{6,2,0})> -1.e8,"headwind ridge within expanded bounded walking radius");
 Check(FindExpeditionRoute({0,0,0},{180,0,0},safe).Valid,"reachable 180m route");
 auto b=FindExpeditionRoute({0,0,0},{30,0,0},At);Check(a.Points==b.Points,"deterministic replay");
 std::printf("PASS expedition dry route %.2f m, %zu waypoints, %d examined cells\n",a.DistanceM,a.Points.size(),a.Expanded);
}
