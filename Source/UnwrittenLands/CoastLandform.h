#pragma once

#include "CoastField.h"

namespace Coast
{
// Suitability, not mutually exclusive biome IDs. A headland can have both
// a wave-cut shelf at its foot and a cliff above it.
struct ShoreLandform
{
    double Sand, Rock, Cliff, Shelf;
};

namespace LandformV3
{
// Use the generator's 512-unit domain. Each terrain triangle spans four
// units at any supported radius, including the smallest island.
struct Exposure
{
    double Rock, Cliff, Shelf, Reach, Bay;
};

inline Exposure ExposureAt(const Field& field, double u, double v)
{
    const double bay = Ramp(-85.,0.,u)*(1.-Ramp(12.,103.,std::abs(v)));
    const double fracture = field.Noise(u,v,36.,141);
    const double hardness = field.Noise(u+17.*fracture,v-11.*fracture,97.,142)
                          + .32*fracture + .11*Ramp(55.,222.,std::abs(v));
    const double beds = field.Noise(u,v,73.,143);
    const double rock = (1.-bay)*Ramp(-.19,.21,hardness);
    const double cliff = rock*Ramp(.17,.59,hardness);
    const double shelf = rock*Ramp(-.29,.36,beds-.15*fracture);
    const double reach = Ramp(-.48,.49,beds+.25*fracture);
    return {rock,cliff,shelf,reach,bay};
}

inline double SmoothMin(double a, double b, double width)
{
    const double overlap = std::max(0.,width-std::abs(a-b));
    return std::min(a,b)-.25*overlap*overlap/width;
}

inline double SampleHeight(const Field& field, double x, double y, bool erode, Exposure& shore)
{
    const double scale = field.Radius/512.;
    const double u=x/scale, v=y/scale;
    const double radius = std::sqrt(u*u+v*v);
    if (radius>=500.) return -24.;
    shore = ExposureAt(field,u,v);
    const double a = u+39.*field.Noise(u,v,148.,1);
    const double b = v+34.*field.Noise(u,v,120.,2);
    const double inlet = 103.+108.*field.Noise(a,b,193.,3)+24.*field.Noise(a,b,52.,4)
                       + 151.*Ramp(45.,205.,std::abs(b));
    const double rim = 411.+47.*field.Noise(a,b,115.,144)+13.*field.Noise(a,b,43.,145);
    // A sheltered, seed-dependent landing cove on the open east coast.
    // Blend it before shaping the cross-section so it shares one waterline.
    const double arrival = std::clamp(scale*(105.+39.*field.Noise(0.,0.,97.,146)),59.,168.);
    const double inside = Mix(inlet,arrival/scale,shore.Bay)-u;
    const double coast = SmoothMin(inside,rim-radius,41.);
    const double s = -SmoothMin(-coast,radius-55.,21.);
    const double rough = field.Noise(u,v,27.,8);
    const double fine = field.Noise(u,v,11.,9);

    // A long shallow strand gives way to short steep shingle, rock benches
    // and a scarp. Displace the toe along the bench as the bedding changes.
    const double sandGrade = Mix(.241,.042,shore.Reach);
    const double grade = Mix(sandGrade,.164-.124*shore.Shelf,shore.Rock);
    const double run = grade*s;
    const double toe = 1.+21.*shore.Shelf;
    const double rise = (13.+5.*rough+3.*fine)*shore.Cliff
                      * Ramp(toe,toe+13.,s)*(1.-Ramp(35.,143.,s));
    const double ridge = 1.-std::abs(field.Noise(a,b,134.,5));
    const double hills = (.22+.47*ridge*ridge+.29*field.Noise(a,b,180.,6)
                         + .12*field.Noise(a,b,55.,7))*field.Relief;
    const double crags = (2.4*rough+.65*fine)
                       * Mix(.12+.41*shore.Rock,1.,Ramp(6.,73.,s))*Ramp(0.,10.,std::abs(s));
    double z = run/std::sqrt(1.+run*run/289.) + rise + crags
             + (5.+hills)*Ramp(37.,267.,s);
    z = Mix(z,-24.,Ramp(4.,95.,-s));
    // One gentle approach for all supported radii. The same ramp continues
    // underwater through the first few strides before joining deeper water.
    const double route = 8.6*(1.-x/arrival);
    z = Mix(z,route,shore.Bay*Ramp(-52.,-10.,s));
    z = Mix(z,-24.,Ramp(467.,500.,radius));
    const double landing = Mix(9.-.055*x,z,Ramp(10.,46.,std::sqrt(x*x+y*y)));
    if (!erode || s<=65. || landing<=25.) return std::round(100.*landing)*.01;

    // v6. Replace the folded noise cusp with a quadratic crown matching
    // both the old flank and its slope at the join. Vary the erosion radius
    // slowly along the ridge so adjoining peaks keep distinct silhouettes.
    const double width=.226+.052*field.Noise(u,v,126.,312);
    const double crown=std::max(0.,width-(1.-ridge));
    const double worn=ridge-.5*crown*crown/width;
    const double summit=.47*field.Relief*(worn*worn-ridge*ridge)*Ramp(37.,267.,s);
    // The beach gradient and scarp vary rapidly between neighbouring bays.
    // Inland, transition those terms to a broad shoulder with residual rock.
    const double shoulder=.87*(14.4-run/std::sqrt(1.+run*run/289.))-.44*crags-.48*rise;
    const double basin=1.-Ramp(112.,172.,radius);
    const double upland=Ramp(25.+14.*basin,46.+8.*basin,landing);
    const double exposure=(1.-shore.Bay)*Ramp(10.,46.,std::sqrt(x*x+y*y))*Ramp(65.,158.,s)*upland;
    return std::round(100.*(landing+exposure*(summit+shoulder)))*.01;
}

inline double Height(const Field& field, double x, double y, bool erode=false)
{
    Exposure shore;
    return SampleHeight(field,x,y,erode,shore);
}
}

// Use the same centimetre-quantized height for mesh, elevation and digest.
// Version selection and rejection of unknown versions belong to the recipe.
inline double SampleTerrain(const Field& field, int version, double x, double y, LandformV3::Exposure& shore)
{
    return HasCoves(version) ? LandformV3::SampleHeight(field,x,y,version>=6,shore) : field.Height(x,y);
}

inline double TerrainHeight(const Field& field, int version, double x, double y)
{
    LandformV3::Exposure shore;
    return SampleTerrain(field,version,x,y,shore);
}

inline ShoreLandform ShoreMasks(const LandformV3::Exposure& shore, double height)
{
    const double wet = Ramp(-6.,-1.,height);
    const double beach = 1.-Ramp(2.1,4.8,height);
    const double bluff = 1.-Ramp(6.+13.*shore.Cliff,13.+18.*shore.Cliff,height);
    return {(1.-shore.Rock)*wet*beach, shore.Rock*wet*bluff,
            shore.Cliff*wet*bluff, shore.Shelf*wet*(1.-Ramp(1.4,3.6,height))};
}

// Pass the sampled mesh elevation in metres. The masks can be used directly
// for vertex tint or multiplied by local slope suitability during placement.
inline ShoreLandform LandformAt(const Field& field, double x, double y, double height)
{
    // All four masks vanish below the wet ramp or above the highest bluff.
    if (height<=-6. || height>=31.) return {};
    const double scale = field.Radius/512.;
    const auto shore = LandformV3::ExposureAt(field,x/scale,y/scale);
    return ShoreMasks(shore,height);
}
}
