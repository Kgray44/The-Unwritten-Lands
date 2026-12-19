#pragma once
#include "StockFixture.h"
#include "Verdant/Biosphere/Walk.h"
#include "Glade.h"
#include "Strand.h"
#include "Riffle.h"
#include "Scarp.h"
#include "Valley.h"
#include "ArrivalGrid.h"

// Test-only carriers for the immutable local lookup portion of the writer.
// Rotation is discarded after seating. The retention index only consumes
// the pivot and scale. The island has identity rotation and metre axes.
struct FVector
{
    double X,Y,Z;
    FVector(double x=0.):X(x),Y(x),Z(x){}
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    FVector operator+(FVector v) const {return {X+v.X,Y+v.Y,Z+v.Z};}
    FVector operator-(FVector v) const {return {X-v.X,Y-v.Y,Z-v.Z};}
    FVector operator-() const {return {-X,-Y,-Z};}
    FVector operator*(double k) const {return {X*k,Y*k,Z*k};}
    friend FVector operator*(double k,FVector v) {return v*k;}
    FVector operator^(FVector a) const {return {Y*a.Z-Z*a.Y,Z*a.X-X*a.Z,X*a.Y-Y*a.X};}
    FVector GetAbs() const {return {std::abs(X),std::abs(Y),std::abs(Z)};}
    FVector GetSafeNormal() const {const double n=std::hypot(X,Y,Z);return n>0. ? *this*(1./n) : FVector{};}
    FVector GetSafeNormal2D() const {return FVector(X,Y,0.).GetSafeNormal();}
    bool IsNearlyZero() const {return std::hypot(X,Y,Z)<1.e-8;}
    struct Angle {double Yaw;};
    Angle Rotation() const {return {std::atan2(Y,X)*57.29577951308232};}
    static const FVector ZeroVector;
};
inline const FVector FVector::ZeroVector{};
struct FMath
{
    static double Abs(double x){return std::abs(x);}
    static float Min(float x,float y){return std::min(x,y);}
};
struct FRotator
{
    double Yaw;
    FRotator(double,double yaw,double):Yaw(yaw){}
    FVector Vector() const {return {std::cos(Yaw*.017453292519943295),std::sin(Yaw*.017453292519943295),0.};}
};
using FQuat=int;
struct FRotationMatrix
{
    static FRotationMatrix MakeFromZX(FVector,FVector){return {};}
    FQuat ToQuat() const {return 0;}
};
namespace Living {constexpr int Floor=5,Wrack=23,Scarp=24,Beach=25;}
struct PoseSample
{
    FVector Location,Scale;
    FVector GetLocation() const {return Location;}
    FVector GetScale3D() const {return Scale;}
    bool ContainsNaN() const {return !std::isfinite(Location.X+Location.Y+Location.Z+Scale.X+Scale.Y+Scale.Z);}
};
template<class T> struct List:std::vector<T>
{
    int Num() const {return int(this->size());}
    void Add(T value){this->push_back(value);}
    void Emplace(FQuat,FVector p,FVector s){this->push_back({p,s});}
};

struct WalkStand:StockFixture
{
    struct Island {float GrassCover=2.35f;} Settings;
    const Island* Owner=&Settings;
    const double ClumpCover=1.;
    const bool Shingle=false,WithScarp=true;
    bool VariedBeach=true;
    struct Local
    {
        FVector GetLocation() const {return {};}
        FVector InverseTransformPosition(FVector p) const {return p;}
    } Origin;
    struct ReachSample {FVector Location;Mosaic::Reach Section;double Shelter;};
    List<FVector> Course;
    List<ReachSample> WaterSites;
    List<PoseSample> Plants[31];
    Mosaic::Patch Site(double x,double y,double z,double wet,double shade) const
    {
        const double e=Ground(x+1.,y),w=Ground(x-1.,y),n=Ground(x,y+1.),s=Ground(x,y-1.);
        return Mosaic::Survey(Field,x,y,z,(e-w)*.5,(n-s)*.5,e+w+n+s-4.*z,wet,shade);
    }
    bool Touches(double,double,double) const {return false;}
    bool ValleyReview=false,UseRock=false,TouchScarp=false;

#include "LivingReplay.inl"

    template<class World>
    WalkStand(TerrainOnly tag,const World& world):StockFixture(tag,world) {}
    WalkStand() {Populate(false);}
    template<class World,class Keep>
    WalkStand(const World& world,const Keep& keep,bool west=false):StockFixture(world,keep,west) {Populate(true,west);}
    void Populate(bool wide,bool includeWest=false)
    {
        for (int k=0;k<River.Count;++k)
        {
            const auto& a=River.Path[k];
            Course.Add({a.X*100.,a.Y*100.,a.Z*100.});
        }
        const Mosaic::ArrivalGrid grid{72};
        constexpr double pitch=512./72;
        const int west=includeWest ? -20 : -6,east=wide ? 26 : 13,side=wide ? 12 : 5;
        auto colony=[&](auto cell){
            const int i=cell.X,j=cell.Y;
            if (i<west || i>east || std::abs(j)>side) return;
            Colony((i+Coast::Unit(Field.Seed,i,j,911))*pitch,(j+Coast::Unit(Field.Seed,i,j,912))*pitch,i,j,0.,0.);
        };
        for (int i=0;i<grid.Nearby();++i) colony(grid.Early(i));
        for (int i=0;i<grid.Turf();++i) ShortTurf(i);
        for (int i=0;i<grid.All();++i)
        {
            const auto c=grid.Island(i);
            if (c.X<west || c.X>east || std::abs(c.Y)>side) continue;
            for (int k=0;k<4;++k) FacesOfRock(2*c.X+k%2,2*c.Y+k/2,.5*pitch);
            if (!grid.IsEarly(c)) colony(c);
        }
        for (int k=1;k+1<Course.Num();++k)
            if (wide || (std::abs(Course[k].X-3600.)<8000. && std::abs(Course[k].Y)<4400.)) DressReach(k);
        for (int k=0;k<384;++k) Strand(k);
    }
};
