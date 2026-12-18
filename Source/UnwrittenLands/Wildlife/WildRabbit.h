#pragma once
#include "WildSenses.h"

namespace Wilds
{
bool GuideRabbit(UWorld& World,const AIsland& Land,FWildSite& Site,double Now,
                 TConstArrayView<Walker> Players,SenseWork& Work,bool Audit);
}
