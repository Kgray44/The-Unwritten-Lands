#pragma once
#include "BermudaSharedSeatAtlas.h"
namespace WildwoodStudio::Ecology::BermudaSharedSeatFollow {
namespace G=BermudaSharedSeatAtlas;
inline constexpr double ReplaceBeyondM=6.,PreferredWithinM=3.,MinGainM=2.;
inline double Distance(const G::Candidate& P,double X,double Y){return std::hypot(P.X-X,P.Y-Y);}
inline bool Improves(const G::Candidate& Old,const G::Candidate& New,double X,double Y){
    if(!Old.Id||!New.Id||Old.Id==New.Id||!std::isfinite(X+Y))return false;
    const double Far=Distance(Old,X,Y),Near=Distance(New,X,Y);
    return std::isfinite(Far+Near)&&Far>=ReplaceBeyondM&&Near<=PreferredWithinM&&Far-Near>=MinGainM;
}
struct Victim{unsigned Row=G::MaxCells,Generation=0;std::uint64_t Id=0;};
inline Victim Select(const std::array<G::Cell,G::MaxCells>& Cells,double X,double Y){
    Victim Out;double Farthest=ReplaceBeyondM;
    for(unsigned Row=0;Row<G::MaxCells;++Row){
        const auto& C=Cells[Row];if(!C.Valid||C.Row!=Row||!C.Place.Id||!C.Generation)continue;
        const double D=Distance(C.Place,X,Y);
        if(std::isfinite(D)&&D>=ReplaceBeyondM&&(Out.Row==G::MaxCells||D>Farthest||(D==Farthest&&C.Place.Id<Out.Id))){
            Out={Row,C.Generation,C.Place.Id};Farthest=D;
        }
    }
    return Out;
}
inline bool StillValid(const Victim& V,const std::array<G::Cell,G::MaxCells>& Cells,const G::Candidate& New,double X,double Y){
    if(V.Row>=G::MaxCells)return false;
    const auto& C=Cells[V.Row];return C.Valid&&C.Row==V.Row&&C.Generation==V.Generation&&C.Place.Id==V.Id&&Improves(C.Place,New,X,Y);
}
// Exact next visible stock, not simultaneous old+new geometry. Old cells
// remain visible until committed GPU row; only the resource staging overlaps.
inline bool Fits(const std::array<G::Cell,G::MaxCells>& Cells,const Victim& V,const G::Candidate& New,const G::TileTriangleMap& Broad,unsigned ActualBroadTriangles){
    if(V.Row>=G::MaxCells||!Broad.count({New.TileX,New.TileY}))return false;
    const auto Limit=G::Residual(ActualBroadTriangles);G::Budget Used;auto ByTile=Broad;
    for(unsigned Row=0;Row<G::MaxCells;++Row)if(Row!=V.Row&&Cells[Row].Valid){
        const auto& C=Cells[Row];if(!G::Spend(Used,Limit,C.Place.Variant))return false;
        ByTile[{C.Place.TileX,C.Place.TileY}]+=C.SubmittedTriangles;
    }
    const auto Picks=G::Select({New},{},New.X,New.Y,{Limit.Cells-Used.Cells,Limit.SourceTriangles-Used.SourceTriangles,Limit.SourceRoots-Used.SourceRoots},ByTile);
    return Picks.size()==1&&Picks.front().Id==New.Id;
}
}
