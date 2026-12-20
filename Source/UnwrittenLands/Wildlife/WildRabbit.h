#pragma once
#include "WildSenses.h"

namespace Wilds
{
bool RefugeFit(UWorld& World,const AIsland& Land,FVector From,FVector To,double Now);
bool CheckRabbitStep(UWorld& World,const AIsland& Land,FWildSite& Site,double Before,double Now,
                     TConstArrayView<FVector> Feet,bool Audit);
void ReleaseRabbit(FWildSite& Site,double Now);
bool GuideRabbit(UWorld& World,const AIsland& Land,FWildSite& Site,double Now,
                 TConstArrayView<Walker> Players,SenseWork& Work,bool Audit);
}
