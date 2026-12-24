#include "Verdant/LanternMaterialAdmission.h"
#include <cassert>
#include <iostream>
using namespace Verdant::Lantern::MaterialAdmission;
int main()
{
    assert(NeedsStock(false) && !NeedsStock(true));
    assert(Accept(true,true,true,false)); // real scan without stock Stem3 MID
    assert(!Accept(true,true,false,true)); // stock MID cannot qualify scan
    assert(Accept(false,true,false,true)); // ordinary stock weather binding
    assert(!Accept(false,true,true,false));
    assert(!Accept(true,false,true,true));
    assert(!Accept(false,false,true,true));
    std::cout<<"Lantern material admission: independent source/stock contracts pass\n";
}
