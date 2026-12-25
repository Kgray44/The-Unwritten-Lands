#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <span>
namespace WildwoodStudio::HanamiPassage
{
// Private exact source export raster, never a collider or full visual crown.
// A bit means the cell intersects a conservative source triangle envelope.
struct WoodCell{int X,Y;std::uint16_t Bands;};
struct Profile {
    double CellM=.25,BandM=.20,TopM=1.80;
    std::span<const WoodCell> Cells{};
    bool Valid()const{
        if(CellM!=.25||BandM!=.20||TopM!=1.80||Cells.empty())return false;
        for(std::size_t I=0;I<Cells.size();++I){
            const auto& C=Cells[I];
            if(!C.Bands||C.Bands>=512||std::abs(C.X)>100||std::abs(C.Y)>100)return false;
            if(I){const auto& P=Cells[I-1];if(C.Y<P.Y||(C.Y==P.Y&&C.X<=P.X))return false;}
        }
        return true;
    }
};
struct GroundPoint{double X,Y,Z;};
struct Tree{double X,Y,HeelZ,Yaw,Scale;};
struct Witness{bool KnownWoodIntersects=false,Valid=false;unsigned Samples=0;};
// Body envelope includes root-to-eye physical passage as well as a 0.45m
// horizontal shoulder/camera margin. Unknown geometry above the exported
// slab remains explicitly unverified; only positive known-wood is rejected.
template<class Sample>
Witness KnownWoodPassage(const Profile& P,const Tree& T,GroundPoint A,GroundPoint B,const Sample& Terrain)
{
    Witness W;
    const double D=std::hypot(B.X-A.X,B.Y-A.Y);
    if(!(D>0.&&D<100.&&T.Scale==1.&&std::isfinite(T.X+T.Y+T.HeelZ+T.Yaw+D)))return W;
    const double dx=B.X-A.X,dy=B.Y-A.Y;
    const double q=std::clamp(((T.X-A.X)*dx+(T.Y-A.Y)*dy)/(D*D),0.,1.);
    // Bounds from the exact admitted cells; no global crown radius assumption.
    double Reach=0.;for(const auto& C:P.Cells)Reach=std::max(Reach,P.CellM*std::hypot(double(std::max(std::abs(C.X),std::abs(C.X+1))),double(std::max(std::abs(C.Y),std::abs(C.Y+1)))));
    constexpr double Radius=.65; // walking shoulder + observed candidate branch motion margin, NOT a solved wind envelope
    if(std::hypot(T.X-A.X-q*dx,T.Y-A.Y-q*dy)>Reach+Radius){W.Valid=true;return W;}
    const double c=std::cos(T.Yaw),s=std::sin(T.Yaw);
    const int N=std::max(1,int(std::ceil(D/.20)));
    for(int I=0;I<=N;++I){
        const double u=double(I)/N,x=A.X+u*dx,y=A.Y+u*dy;
        if(std::hypot(x-T.X,y-T.Y)>Reach+Radius)continue;
        const auto H=Terrain(x,y);if(!H.Valid||!std::isfinite(H.HeightM))return W;
        const double lo=H.HeightM+.55-T.HeelZ,hi=H.HeightM+2.10-T.HeelZ;
        if(lo>=P.TopM||hi<=0.)continue;
        const int z0=std::clamp(int(std::floor(lo/P.BandM)),0,8),z1=std::clamp(int(std::floor(hi/P.BandM)),0,8);
        const unsigned mask=((1u<<(z1-z0+1))-1u)<<z0;
        const double lx=c*(x-T.X)+s*(y-T.Y),ly=-s*(x-T.X)+c*(y-T.Y);
        const int x0=int(std::floor((lx-Radius)/P.CellM)),x1=int(std::floor((lx+Radius)/P.CellM));
        const int y0=int(std::floor((ly-Radius)/P.CellM)),y1=int(std::floor((ly+Radius)/P.CellM));
        ++W.Samples;
        for(int yy=y0;yy<=y1;++yy){
            auto it=std::lower_bound(P.Cells.begin(),P.Cells.end(),WoodCell{x0,yy,0},[](const WoodCell& L,const WoodCell& R){return L.Y<R.Y||(L.Y==R.Y&&L.X<R.X);});
            for(;it!=P.Cells.end()&&it->Y==yy&&it->X<=x1;++it){
                if(!(it->Bands&mask))continue;
                const double ax=std::max({it->X*P.CellM-lx,lx-(it->X+1)*P.CellM,0.});
                const double ay=std::max({it->Y*P.CellM-ly,ly-(it->Y+1)*P.CellM,0.});
                if(ax*ax+ay*ay<=Radius*Radius){W.Valid=true;W.KnownWoodIntersects=true;return W;}
            }
        }
    }
    W.Valid=true;return W;
}
}
