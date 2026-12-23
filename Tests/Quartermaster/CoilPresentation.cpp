#include "../../Source/UnwrittenLands/Quartermaster/CoilPresentation.h"
#include <cstdio>
#include <cstdlib>
using namespace Quartermaster;
int main(){const auto C=CoilFor(12000);if(!C.Valid||C.Points.size()<500||C.OuterRadiusCm>12||C.HalfWidthCm>10)return 1;double Sum=0;for(std::size_t I=1;I<C.Points.size();++I){const auto A=C.Points[I-1],B=C.Points[I];Sum+=std::hypot(B.X-A.X,std::hypot(B.Y-A.Y,B.Z-A.Z));}if(std::abs(Sum-1200.)>2.||CoilFor(-1).Valid||CoilFor(12000,NAN,8).Valid)return 1;std::printf("12m exact line coil: %.3fcm polyline, %.1fcm dia, %.1fcm width; %zu points\n",Sum,C.OuterRadiusCm*2,C.HalfWidthCm*2,C.Points.size());}
