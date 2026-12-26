#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiTerrainSubstrate.h"
#include <cassert>
using namespace WildwoodStudio::HanamiTerrainSubstrate;
int main(){
 Site open{true,true,.7,.1,.94,.36,4.,.15,.52,.2};
 auto a=Evaluate(open);assert(a.Valid&&a.Meadow>.7&&a.Woodland<.05);
 open.DrainageM=.8;a=Evaluate(open);assert(a.Meadow>.2); // authentic dry margin, no root claim
 open.Dry=false;a=Evaluate(open);assert(a.Valid&&a.Meadow==0.&&a.Woodland==0.);
 open.Dry=true;open.DrainageM=4.;open.Rock=.95;a=Evaluate(open);assert(a.Meadow==0.&&a.Woodland==0.);
 open.Rock=.1;open.NormalZ=.60;open.Slope=1.3;a=Evaluate(open);assert(a.Meadow==0.&&a.Woodland==0.);
 Site shade{true,true,.7,.1,.97,.2,4.,.9,.1,.85};a=Evaluate(shade);assert(a.Woodland>.8&&a.Meadow==0.);
 Site generic{true,false,.7,.1,.97,.2,4.,.1,0.,0.};a=Evaluate(generic);assert(a.Meadow>.7&&a.Woodland==0.);
 for(int i=0;i<=10;i++)for(int j=0;j<=10;j++){Site s{true,true,i*.1,j*.1,.9,.3,4.,.3,.6,.5};a=Evaluate(s);assert(a.Valid&&a.Meadow>=0&&a.Meadow<=1&&a.Woodland>=0&&a.Woodland<=1);}
}
