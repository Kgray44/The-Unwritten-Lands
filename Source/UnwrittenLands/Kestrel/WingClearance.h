#pragma once
#include "MechanicalWing.h"
namespace Kestrel::Mechanical {
struct PanelBox {Vec Min{1e9,1e9,1e9},Max{-1e9,-1e9,-1e9};
    void Include(Vec p){Min={std::min(Min.x,p.x),std::min(Min.y,p.y),std::min(Min.z,p.z)};Max={std::max(Max.x,p.x),std::max(Max.y,p.y),std::max(Max.z,p.z)};}
    void Include(const PanelBox& b){Include(b.Min);Include(b.Max);}
    void Expand(double m){Min=Min-Vec{m,m,m};Max=Max+Vec{m,m,m};}
    Vec Center()const{return (Min+Max)*.5;}Vec Half()const{return (Max-Min)*.5;}
    bool Contains(Vec p)const{return p.x>=Min.x&&p.x<=Max.x&&p.y>=Min.y&&p.y<=Max.y&&p.z>=Min.z&&p.z<=Max.z;}
    double Volume()const{const auto d=Max-Min;return d.x*d.y*d.z;}
};
struct PanelClearance {bool Valid=false;std::array<PanelBox,7> Panels{};};
// The centre bridge plus six mechanically articulated panels. Include every
// actual mesh lattice point and hinge, frame/cable margins and fabric camber.
// This removes the enormous empty tip/back corners of a full-span rectangle.
inline PanelClearance PanelHull(const WingPose& p){
    PanelClearance out;if(!p.Valid)return out;
    auto& center=out.Panels[0];center.Include(Vec{-9,-9,-5});center.Include(Vec{9,9,5});
    for(std::size_t side=0;side<2;++side){
        for(int c=0;c<=8;++c)center.Include(Skin(p,side,0,0,c/8.));center.Include(Skin(p,side,0,0,FlapHinge));
        for(std::size_t i=0;i<3;++i){auto& box=out.Panels[1+side*3+i];
            for(int t=0;t<=3;++t){for(int c=0;c<=8;++c)box.Include(Skin(p,side,i,t/3.,c/8.));box.Include(Skin(p,side,i,t/3.,FlapHinge));}
            box.Include(p.Leading[side][i]);box.Include(p.Leading[side][i+1]);
        }
    }
    for(auto& b:out.Panels)b.Expand(12.);out.Valid=true;return out;
}
inline PanelBox WholeHull(const PanelClearance& h){PanelBox all;for(const auto& b:h.Panels)all.Include(b);return all;}
}
