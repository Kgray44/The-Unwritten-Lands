#include "../../Source/UnwrittenLands/Kestrel/WingClearance.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
using namespace Kestrel;using namespace Kestrel::Mechanical;
void Check(bool c,const char* why){if(!c){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
 auto rig=Derive(Example(Archetype::Sparrow)).R;
 for(int i=0;i<=20;++i)for(double flap:{-.31,0.,.663225})for(double gust:{0.,.6,1.5,2.}){
   VisualLoad l{240+gust*120.,1.4+gust*.3,gust,15.2,flap,.9};auto pose=Pose(rig,i/20.,l);auto h=PanelHull(pose);Check(h.Valid,"valid panel hull");
   for(const auto& section:Wing(pose))for(const auto& v:section.Vertices){bool covered=false;for(const auto& box:h.Panels)if(box.Contains(v.P))covered=true;Check(covered,"every real rendered wing vertex covered");}
 }
 auto p=Pose(rig,1.,VisualLoad{240,1.,.5,0.,.663225,0.});auto h=PanelHull(p);auto whole=WholeHull(h);
 double occupied=0,total=0;for(double x=whole.Min.x;x<whole.Max.x;x+=5)for(double y=whole.Min.y;y<whole.Max.y;y+=5)for(double z=whole.Min.z;z<whole.Max.z;z+=5){++total;for(const auto& b:h.Panels)if(b.Contains({x,y,z})){++occupied;break;}}Check(occupied<total*.95,"panel union removes empty swept space");
 Check(!h.Panels[6].Contains({-p.RootChord*.95,p.Span*.49,0.}),"outer tapered panel excludes empty rear corner");
 auto empty=PanelHull({});Check(!empty.Valid,"invalid pose rejected");
 const auto begin=std::chrono::steady_clock::now();double check=0.;for(int i=0;i<10000;++i){auto q=Pose(rig,.8+.2*(i%101)/100.,VisualLoad{240,1.,.5,i*.01,.5,0.});check+=WholeHull(PanelHull(q)).Volume();}
 std::printf("PASS all rendered vertices across 252 load/deployment poses covered, panel volume %.1f%% of broad box; 10000 synthetic hulls %.3f ms (not native collision or FPS), checksum %.2f\n",100*occupied/total,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count(),check);
}
