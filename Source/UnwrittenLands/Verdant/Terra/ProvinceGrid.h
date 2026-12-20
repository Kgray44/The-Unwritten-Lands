#pragma once

#include "ContactDisc.h"
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace Terra::Province
{
inline constexpr std::uint32_t Producer=0x54530201u;
inline constexpr int Half=1024,Span=64,Across=32,Width=2*Half+1;

// Metres in the island frame. Stage is a longitudinal design level, not
// a signed depth or a claim of wetness. The owner supplies the water.
struct Station
{
    double X,Y,AlongM,StageM,HalfWidthM,DepthM;
    std::uint32_t AreaM2=0;
    double LeftM=0.,RightM=0.; // signed from the original axis by +left and -right
};
// Indices in Course(reach), including the last station on each interval.
// Upper -> Lower is one falling reach. LiftM excludes its ordinary grade.
struct Fall
{
    int Upper=-1,Lower=-1,Pool=-1,Tail=-1;
    double LiftM=0.;
    bool operator==(const Fall&) const=default;
};
struct Spring
{
    int Centre=-1,Exit=-1;
    bool operator==(const Spring&) const=default;
};
// The side path follows main station Split+j. Positive Hand is left
// looking downstream. Cut and retained loose cover use node-volume proxies.
struct GravelBar
{
    int Split=-1,Rejoin=-1,Hand=0;
    double CutM3=0.,RetainedM3=0.;
    bool operator==(const GravelBar&) const=default;
};
struct Lip
{
    double ShoreGrade=0.,Hardness=0.,RunM=0.,WidenM=0.;
};
struct MouthForm
{
    Lip Left,Right;
    double Obliquity=0.,Turn=0.;
    unsigned Revision=0;
};
struct Site
{
    double X,Y,ElevationM;
    double Grade,NormalX,NormalY,NormalZ; // containing triangle
    double LandscapeGrade,SmoothX,SmoothY,SmoothZ,CurvaturePerM;
    double Soil,Bedrock,Hardness,Moisture,Exposure,Solar,Drainage; // 0..1
    double SedimentM,TalusM,AreaM2;
    double CoastM,ChannelM,BankM,AlongM,CrossM,HalfWidthM,StageM;
    int Reach;
    bool operator==(const Site&) const=default;
};

// At (X,Y), (X+Step,Y), (X,Y+Step). The other diagonal never spans
// across the valley. At an exact tie choose the lower-left half.
struct Triangle
{
    int X,Y,Step;
    double A,B,C;
    double Height(double x,double y) const
    {
        return A+Step*((x-X)*(B-A)+(y-Y)*(C-A));
    }
    bool operator==(const Triangle&) const=default;
};
struct Support
{
    double ElevationM,MaxGrade=0.,RiseM=0.,DropM=0.,MinSoil=1.,MaxBedrock=0.;
    double MinBankM=4096.,MinCoastM=4096.;
};
struct Budget
{
    std::uint64_t ResidentBytes=0,RoutingBytes=0;
    double FluvialM3=0.,TalusM3=0.,FillM3=0.;
    std::uint32_t LandM2=0,SeaOutletM2=0,RiverM2=0;
};

namespace Detail
{
struct Cell
{
    int Mm=0;
    std::uint32_t Area=0;
    std::int16_t CoastDm=0;
    std::uint16_t LooseMm=0,TalusMm=0;
    std::uint8_t Hard=0,Soil=0,Rock=0,Damp=0,Exposure=0;
    std::uint8_t To=0;
};
static_assert(sizeof(Cell)<=20);
inline int Key(int x,int y){return x+Half+(y+Half)*Width;}
inline bool Inside(double x,double y){return std::abs(x)<=Half && std::abs(y)<=Half;}
inline constexpr int Edges[]={-1,1,-Width,Width,1-Width,Width-1};
inline constexpr unsigned Sea=7,Channel=8;
inline double Unit(std::uint8_t v){return v/255.;}
inline std::uint8_t Pack(double v){return std::uint8_t(std::clamp(v,0.,1.)*255.+.5);}

// First 31 tiles on an axis own 64 samples. The last owns the outer
// endpoint as well. No copy of any 65th sample in neighbouring tiles.
class Grid
{
    struct Block {std::vector<Cell> V;};
    std::vector<Block> Blocks;
public:
    void Allocate()
    {
        Blocks.resize(Across*Across);
        for (int j=0;j<Across;++j)
        for (int i=0;i<Across;++i)
            Blocks[j*Across+i].V.resize((Span+(i==Across-1))*(Span+(j==Across-1)));
    }
    std::uint64_t Bytes() const
    {
        std::uint64_t n=Blocks.capacity()*sizeof(Block);
        for (const auto& b:Blocks) n+=b.V.capacity()*sizeof(Cell);
        return n;
    }
    const Cell& operator[](int k) const
    {
        const int x=k%Width,y=k/Width;
        const int i=std::min(x/Span,Across-1),j=std::min(y/Span,Across-1);
        return Blocks[j*Across+i].V[(y-j*Span)*(Span+(i==Across-1))+x-i*Span];
    }
    Cell& operator[](int k){return const_cast<Cell&>(static_cast<const Grid&>(*this)[k]);}
    double Z(int k) const {return .001*(*this)[k].Mm;}
    Triangle Plane(int x,int y,int d) const
    {
        const int k=Key(x,y);
        return {x,y,d,Z(k),Z(k+d),Z(k+d*Width)};
    }
    Triangle Face(double x,double y) const
    {
        const int u=std::min(int(std::floor(x)),Half-1),v=std::min(int(std::floor(y)),Half-1);
        return (x-u)+(y-v)<=1.?Plane(u,v,1):Plane(u+1,v+1,-1);
    }
    // Each clipped affine field has its own extrema, including tangent
    // contacts with a second cell and corners shared by four tiles.
    std::optional<Support> Disc(double x,double y,double r) const
    {
        if (!(r>0. && r<=8. && std::abs(x)+r<=Half && std::abs(y)+r<=Half)) return {};
        Support out{Face(x,y).Height(x,y)};
        const bool valid=Contacts::UnitDisc(Half,x,y,r,[&](int u,int v,int d,const Contacts::Clip& clip){
            const int k=Key(u,v);
            const auto range=[&](auto f){
                return clip.Range((*this)[k].*f,(*this)[k+d].*f,(*this)[k+d*Width].*f);};
            const auto z=range(&Cell::Mm);
            const auto t=Plane(u,v,d);
            out.MaxGrade=std::max(out.MaxGrade,std::hypot(t.B-t.A,t.C-t.A));
            out.RiseM=std::max(out.RiseM,.001*z.Hi-out.ElevationM);
            out.DropM=std::max(out.DropM,out.ElevationM-.001*z.Lo);
            out.MinSoil=std::min(out.MinSoil,range(&Cell::Soil).Lo/255.);
            out.MaxBedrock=std::max(out.MaxBedrock,range(&Cell::Rock).Hi/255.);
            out.MinCoastM=std::min(out.MinCoastM,.1*range(&Cell::CoastDm).Lo);
            return true;
        });
        if (!valid) return {};
        return out;
    }
};
}
}
