#include "../../Source/UnwrittenLands/WildwoodStudio/StudioHanamiCompoundArtContract.h"
#include <cassert>
using namespace WildwoodStudio::HanamiCompoundArt;
int main(){
 static_assert(Encode(31,true,true,0,false)==127);
 static_assert(Encode(31,true,true,1,false)==255);
 static_assert(Encode(31,true,true,2,false)==383);
 static_assert(Encode(31,true,true,1,true)==767);
 static_assert(Encode(31,true,true,2,true)==895);
 static_assert(!Encode(31,false,false,0,false)&&!Encode(30,true,true,0,true)&&!Encode(31,true,true,3,false));
 for(unsigned Mask=0;Mask<2048;++Mask){
  const bool Expected=(Mask&31)==31&&(Mask&~1023u)==0&&(Mask&~31u)!=0&&(Mask&384u)!=384u;
  assert(Valid(Mask)==Expected);
 }
}
