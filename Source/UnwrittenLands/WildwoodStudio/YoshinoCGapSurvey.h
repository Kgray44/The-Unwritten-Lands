#pragma once
// Independent C juvenile-stock SURVEY. This does not alter canonical
// PlanTile, activate an owner flag, or substitute any existing Aspen root.
#include "ForestArt.h"
#include <map>
#include <set>
#include <bit>
#include <unordered_map>
namespace WildwoodStudio::YoshinoCGap {
namespace A=ForestArt;
struct Evidence {unsigned Sampled=0,Habitat=0,Seat=0,CanopyLight=0,GroundLight=0,FarClear=0,NearClear=0,Accepted=0;};
struct Candidate {A::Placement Item;double CanopyLight=0.,GroundLight=0.;};
struct Survey {Evidence Counts;std::vector<Candidate> Candidates;};
inline constexpr double Step=9.;inline constexpr unsigned PerTileCap=2;
inline bool Habitat(const A::Site& H){
    const auto& B=H.Biome;
    return B.Active&&YoshinoBC::LineageHabitat(YoshinoBC::C,B.YoshinoShare,B.Age,B.SignatureDistrictInterior,B.SignatureCore)&&
        B.Age>=0.&&B.Age<=.72&&A::Safe(H,.10,3.)&&!H.Wet&&!H.Channel&&H.WaterDepthM<=.001&&H.NormalZ>=.995&&
        H.Moisture>=.28&&H.Moisture<=.90&&H.RockPotential<=.52;
}
template<class Sample,class Clear,class NearClear>
Survey Propose(std::uint64_t seed,const Sample& sample,const Clear& clear,const NearClear& nearClear,
               const A::CrownMetrics& M,const std::vector<A::Placement>& crowns,const std::vector<A::Placement>& midstory,
               const std::vector<A::Placement>& farObstacles,double halfExtentM)
{
    Survey out;
    if(!M.YoshinoBC||!M.Yoshino||!M.Valid()||!M.Scan(A::Role::Yoshino,YoshinoBC::C)||!YoshinoBC::Exact(YoshinoBC::C,YoshinoBC::MeasuredC)||
       !std::isfinite(halfExtentM)||halfExtentM<=0.||halfExtentM>256.)return out;
    const auto F=YoshinoBC::MeasuredC;
    std::map<std::pair<int,int>,std::vector<Candidate>> cells;
    for(int J=int(std::floor(-halfExtentM/Step));J<=int(std::floor(halfExtentM/Step));++J)
      for(int I=int(std::floor(-halfExtentM/Step));I<=int(std::floor(halfExtentM/Step));++I){
        const auto K=A::Key(I,J,seed,UINT64_C(0x7C72BF5C13A11731));
        const double CX=(I+.5)*Step+1.5*(A::Unit(K^1ull)-.5),CY=(J+.5)*Step+1.5*(A::Unit(K^2ull)-.5);
        Candidate Best;bool Found=false;
        // A single coherent cell nominates its best real gap. Even worst
        // jitter/sub-site spacing exceeds the legacy mature-body 4.4m reserve.
        for(double DY:{0.,-1.1,1.1})for(double DX:{0.,-1.1,1.1}){
            const double X=CX+DX,Y=CY+DY;if(X<=-halfExtentM+1.||X>=halfExtentM-1.||Y<=-halfExtentM+1.||Y>=halfExtentM-1.)continue;
            ++out.Counts.Sampled;const auto H=sample(X,Y);if(!Habitat(H))continue;++out.Counts.Habitat;
            bool Dry=true;for(unsigned Q=0;Q<8;++Q){const double Ang=Q*A::Pi/4.;const auto S=sample(X+F.SeatM*std::cos(Ang),Y+F.SeatM*std::sin(Ang));
                if(!A::Safe(S,.10,3.)||S.Wet||S.Channel||S.WaterDepthM>.001||S.NormalZ<.995||std::abs(S.HeightM-H.HeightM)>.025)Dry=false;}
            if(!Dry)continue;++out.Counts.Seat;
            Ecology::CanopyContext C;std::vector<A::Placement> LocalCrowns,LocalMidstory;
            for(const auto& T:crowns){const double D=std::hypot(X-T.X,Y-T.Y);if(D>20.)continue;LocalCrowns.push_back(T);
                if(D<=10.){const auto* Native=M.Scan(T.Kind,T.Variant);const double Width=T.Kind==A::Role::Yoshino&&Native?std::sqrt(Native->WidthM*Native->DepthM)*T.Scale:T.Kind==A::Role::Aspen?M.AspenWidthM[T.Variant]*T.Scale:T.Kind==A::Role::Spruce?M.SpruceWidthM[T.Variant]*T.Scale:Native?std::sqrt(Native->WidthM*Native->DepthM)*T.Scale:0.;
                    if(Width>0.)C.Add(D,Width,T.Kind==A::Role::Aspen||T.Kind==A::Role::Yoshino||T.Kind==A::Role::OakCohort);}}
            const double Light=C.Light();if(Light<.23)continue;++out.Counts.CanopyLight;
            for(const auto& T:midstory)if(std::hypot(X-T.X,Y-T.Y)<=20.)LocalMidstory.push_back(T);
            const double Ground=A::GroundLightAt(X,Y,H,M,crowns,midstory);
            if(Ground<.23)continue;++out.Counts.GroundLight;
            A::Placement P{A::Mix(K^UINT64_C(0x554E495155454343)),K,A::Assembly::Midstory,A::Role::Yoshino,YoshinoBC::C,X,Y,H.HeightM-F.EmbedM,H.NormalX,H.NormalY,H.NormalZ,2.*A::Pi*A::Unit(K^3ull),1.,0.,F.SeatM,F.EmbedM,A::Contact::Trunk};
            P.YoshinoProxyRadiusM=F.RadiusM;P.YoshinoProxyHalfHeightM=F.HalfM;P.YoshinoBCOffsetX=F.OffsetX;P.YoshinoBCOffsetY=F.OffsetY;
            P.HabitatPriority=.55*Light+.35*Ground+.10*H.Moisture;P.GroundCanopyLight=Ground;
            // New stock, not a hidden substitution; original fields remain Count.
            if(!clear(P)||!A::BiomeAdmits(H,P))continue;
            bool Conflict=false;
            for(const auto& T:LocalCrowns)if(A::PhysicalConflict(P,T)||std::hypot(P.X-T.X,P.Y-T.Y)<2.4){Conflict=true;break;}
            if(Conflict)continue;
            for(const auto& T:LocalMidstory)if(A::PhysicalConflict(P,T)){Conflict=true;break;}
            if(Conflict)continue;
            for(const auto& T:farObstacles)if(A::PhysicalConflict(P,T)){Conflict=true;break;}
            if(Conflict)continue;++out.Counts.FarClear;
            if(!nearClear(P))continue;++out.Counts.NearClear;
            if(!Found||P.HabitatPriority>Best.Item.HabitatPriority){Best={P,Light,Ground};Found=true;}
        }
        if(Found){const int TX=int(std::floor(Best.Item.X/A::TileM)),TY=int(std::floor(Best.Item.Y/A::TileM));cells[{TX,TY}].push_back(Best);}
    }
    for(auto& [Tile,Rows]:cells){
        std::sort(Rows.begin(),Rows.end(),[](const auto& X,const auto& Y){return X.Item.HabitatPriority!=Y.Item.HabitatPriority?X.Item.HabitatPriority>Y.Item.HabitatPriority:X.Item.Id<Y.Item.Id;});
        if(Rows.size()>PerTileCap)Rows.resize(PerTileCap);
        for(const auto& P:Rows){if(A::Owns(P.Item,Tile.first,Tile.second))out.Candidates.push_back(P);}
    }
    out.Counts.Accepted=unsigned(out.Candidates.size());return out;
}

// Full immutable signed stock, prepared once for the private diagnostic;
// never rerun on streaming-frame or choose coordinates from prior receipts.
struct FrozenStock {
    Evidence Counts;bool Valid=false;unsigned BudgetRejected=0,CanonicalA=0,CanonicalB=0,CanonicalC=0;
    std::map<std::pair<int,int>,std::vector<Candidate>> ByTile;
};
template<class Sample,class Clear>
FrozenStock PrepareStock(std::uint64_t seed,const Sample& sample,const Clear& clear,const A::CrownMetrics& metrics){
    FrozenStock out;if(!metrics.YoshinoCGapStock)return out;
    struct Coord{std::uint64_t X,Y;bool operator==(const Coord&)const=default;};
    struct Hash{std::size_t operator()(Coord K)const{return std::size_t(A::Mix(K.X^A::Mix(K.Y)));}};
    std::unordered_map<Coord,A::Site,Hash> cache;
    const auto Cached=[&](double X,double Y){const Coord K{std::bit_cast<std::uint64_t>(X),std::bit_cast<std::uint64_t>(Y)};if(const auto I=cache.find(K);I!=cache.end())return I->second;auto H=sample(X,Y);cache.emplace(K,H);return H;};
    std::vector<A::Placement> crowns,midstory,obstacles;
    std::set<std::uint64_t> canonical;
    for(int Y=-16;Y<16;++Y)for(int X=-16;X<16;++X){
        const auto plan=A::PlanTile(seed,X,Y,Cached,clear,&metrics,true,true,true,true);
        if(plan.Truncated)return out;
        for(const auto& P:plan.Items){
            if(!canonical.insert(P.Id).second)return out;
            if(P.Kind==A::Role::Yoshino){if(P.Variant==0)++out.CanonicalA;else if(P.Variant==YoshinoBC::B)++out.CanonicalB;else if(P.Variant==YoshinoBC::C)++out.CanonicalC;}
            if(P.Group==A::Assembly::Canopy)crowns.push_back(P);
            else if(P.Group==A::Assembly::Midstory)midstory.push_back(P);
            else if(P.Interaction==A::Contact::Obstacle||P.Interaction==A::Contact::Trunk)obstacles.push_back(P);
        }
        cache.clear();
    }
    if(out.CanonicalC!=0||out.CanonicalB==0||out.CanonicalA<=out.CanonicalB)return out;
    std::map<std::pair<int,int>,std::vector<A::Placement>> near;
    bool malformed=false;
    const auto NearClear=[&](const A::Placement& P){
        const int TX=int(std::floor(P.X/A::TileM)),TY=int(std::floor(P.Y/A::TileM));
        if(canonical.contains(P.Id))return false;
        for(int Y=std::max(-16,TY-1);Y<=std::min(15,TY+1);++Y)for(int X=std::max(-16,TX-1);X<=std::min(15,TX+1);++X){
            const auto K=std::pair{X,Y};auto I=near.find(K);
            if(I==near.end()){
                auto plan=A::PlanTile(seed,X,Y,Cached,clear,&metrics,true,true,false,true);
                if(plan.Truncated){malformed=true;return false;}
                I=near.emplace(K,std::move(plan.Items)).first;cache.clear();
            }
            for(const auto& Q:I->second)if(Q.Id==P.Id||A::PhysicalConflict(P,Q))return false;
        }
        return true;
    };
    const auto result=Propose(seed,Cached,clear,NearClear,metrics,crowns,midstory,obstacles,256.);
    out.Counts=result.Counts;if(malformed)return out;
    std::set<std::uint64_t> newIds;
    for(const auto& row:result.Candidates){
        const auto& P=row.Item;const auto K=std::pair{int(std::floor(P.X/A::TileM)),int(std::floor(P.Y/A::TileM))};
        const auto I=near.find(K);if(I==near.end()||canonical.contains(P.Id)||!newIds.insert(P.Id).second||!A::FarLayer(P))return out;
        auto& stock=out.ByTile[K];
        if(I->second.size()+stock.size()>=A::TileBudget){++out.BudgetRejected;continue;}
        if(stock.size()>=PerTileCap)return out;
        stock.push_back(row);
    }
    out.Valid=true;return out;
}
inline bool AppendStock(A::TilePlan& plan,const FrozenStock& stock,bool farLayer){
    if(!stock.Valid)return false;
    if(!farLayer)return true;
    const auto I=stock.ByTile.find({plan.X,plan.Y});if(I==stock.ByTile.end())return true;
    for(const auto& row:I->second){
        const auto& P=row.Item;
        if(!A::Owns(P,plan.X,plan.Y)||!A::FarLayer(P)||plan.Items.size()>=A::TileBudget||
           std::any_of(plan.Items.begin(),plan.Items.end(),[&](const auto& Q){return Q.Id==P.Id||A::PhysicalConflict(P,Q);}))return false;
        plan.Items.push_back(P);
    }
    std::sort(plan.Items.begin(),plan.Items.end(),[](const auto& X,const auto& Y){return X.Id<Y.Id;});
    return true;
}
}
