#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAstraScreenEnvelope.h"
#include <cassert>
using namespace WildwoodStudio::AstraScreen;
int main(){
 Box Near{3.,-.5,.5,5.,.5,1.3,31,14},Tall{7.,-.3,.5,9.,.3,1.9,42,3};
 assert(Intersect(Near,0,0,1.,1,0).Distance==3.);
 assert(!Intersect(Near,0,0,1.55,1,0).Id);
 assert(!Intersect(Near,0,0,1.,-1,0).Id);
 assert(!Intersect(Near,0,0,1.,1,0,2.).Id);
 assert(Intersect(Tall,0,0,1.55,1,0).Distance==7.);
 Hit H;Nearest(H,Intersect(Tall,0,0,1.,1,0));Nearest(H,Intersect(Near,0,0,1.,1,0));assert(H.Id==31);
 Box Bad=Near;Bad.Id=0;assert(!Intersect(Bad,0,0,1.,1,0).Id);
}
