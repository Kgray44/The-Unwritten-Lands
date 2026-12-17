#pragma once
#include "CoastField.h"

namespace Coast
{
struct Habitat
{
    double Woods, Meadow, Cover, Height;
};

// Scale in metres. Blend adjacent habitats instead of thresholding a biome ID.
// The same moisture and shelter break up the grassy floor below the canopy.
inline Habitat HabitatAt(const Field& field,double x,double y,double elevation,double slope)
{
    const double soil=field.Noise(x,y,13.,56);
    const double edge=field.Noise(x,y,33.,57);
    const double grove=field.Noise(x+17.*edge,y+11.*soil,81.,55);
    const double shelter=grove+.39*edge+.17*soil;
    const double beach=Ramp(1.05,3.95,elevation);
    const double soilDepth=1.-Ramp(.28,.73,slope);
    const double woods=Ramp(-.05,.39,shelter)*Ramp(3.7,8.,elevation)*soilDepth;
    const double tall=Ramp(.04,.53,-shelter+.19*soil)*beach*soilDepth;
    const double tuft=field.Noise(x,y,3.4,58);
    const double lush=Ramp(-.65,.38,.6*soil+.68*tuft);
    const double cover=(.36+.37*lush+.29*tall-.29*woods)*soilDepth*beach;
    const double height=.69+.46*lush+1.1*tall-.23*woods+.17*tuft;
    return {woods,tall,cover,height};
}

// One near-field tile is 12 m. Keep the landing and the way down to the sea
// walkable. These distances affect only seed version 2.
inline double PathCover(double x,double y)
{
    const double path=x>=0. ? std::abs(y) : std::hypot(x,y);
    return .16+.84*Ramp(.7,2.28,path);
}
}
