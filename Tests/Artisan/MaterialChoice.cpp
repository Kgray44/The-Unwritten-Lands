#include "../../Source/UnwrittenLands/Artisan/MaterialChoice.h"
#include <cstdio>
#include <cstdlib>
using namespace Artisan;
static void Check(bool b,const char* s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    Billet a{1,10,4,1400,200,40,5600,250000,true,{}};
    auto p=DefaultPaddle(a);
    // A knot clips the wide blade but a smaller matched profile may fit.
    a.Defects[0]={5,100,2,25};
    auto n=SuggestPaddle(a,true);
    Check(n.Valid&&n.Shape.Parts[0].WidthMm<p.Parts[0].WidthMm,"narrow alternative around knot");
    Check(!SuggestPaddle(a,false).Valid,"no inaccessible material suggestion");
    MaterialProperties timber{Family::Timber,500,10e9,1e9,.25,.1};
    auto along=CompareOrientation(timber,0);
    auto across=CompareOrientation(timber,90);
    Check(along.Valid&&across.Valid&&along.EffectivePa>across.EffectivePa,"grain effect");
    Check(!CompareOrientation(timber,NAN).Valid,"invalid grain");
    auto m=MaterialMass(timber,.012,500000);
    Check(m.Valid&&m.DryGrams==6000&&m.WaterGrams==3000,"density and water meaningful");
    std::puts("PASS Artisan material choice: accessible defect fallback, directional elastic modulus, conserved mass");
}
