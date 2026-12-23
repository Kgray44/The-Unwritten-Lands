#include "../../Source/UnwrittenLands/Kestrel/WingClearance.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include <cstdio>
#include <cstdlib>
using namespace Kestrel;using namespace Kestrel::Mechanical;
void Check(bool c,const char* why){if(!c){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
int main(){
 auto rig=Derive(Example(Archetype::Sparrow)).R;
 for(int i=0;i<=20;++i)for(double flap:{-.31,0.,.663225}){
   VisualLoad l{240,1.4,.6,15.2,flap,.9};auto pose=Pose(rig,i/20.,l);auto h=PanelHull(pose);Check(h.Valid,"valid panel hull");
   for(const auto& section:Wing(pose))for(const auto& v:section.Vertices){bool covered=false;for(const auto& box:h.Panels)if(box.Contains(v.P))covered=true;Check(covered,"every real rendered wing vertex covered");}
 }
 auto p=Pose(rig,1.,VisualLoad{240,1.,.5,0.,.663225,0.});auto h=PanelHull(p);auto whole=WholeHull(h);
 double occupied=0,total=0;for(double x=whole.Min.x;x<whole.Max.x;x+=5)for(double y=whole.Min.y;y<whole.Max.y;y+=5)for(double z=whole.Min.z;z<whole.Max.z;z+=5){++total;for(const auto& b:h.Panels)if(b.Contains({x,y,z})){++occupied;break;}}Check(occupied<total*.95,"panel union removes empty swept space");
 Check(!h.Panels[6].Contains({-p.RootChord*.95,p.Span*.49,0.}),"outer tapered panel excludes empty rear corner");
 auto empty=PanelHull({});Check(!empty.Valid,"invalid pose rejected");
 std::printf("PASS all rendered vertices across 63 poses covered, panel volume %.1f%% of broad box\n",100*occupied/total);
}
