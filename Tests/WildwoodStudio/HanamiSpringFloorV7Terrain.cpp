#include "../../Source/UnwrittenLands/WildwoodStudio/HanamiMappedBiome.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioBiomePopulation.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/Verdant/Zephyr/HanamiGroundDeposit.h"
#include <cassert>
#include <cstdio>
#include <map>
#include <set>
#include <bit>
#include <unordered_map>
namespace W=WildwoodStudio;namespace H=Unwritten::Hanami;namespace A=W::ForestArt;
namespace P=Verdant::Zephyr::HanamiGround;
// Exact actual d19f native STUDIO_GROUND_SOURCE dimensions, independent
// historical log SHA256 244cbed60b321479b64ee10a8038e5c365225c2900a93226e3b098e51776d0d1.
// Source geometry sizes are observations, not projected foliage area or a
// claim that this portable plan is native registered, rendered or optical.
static A::CrownMetrics Metrics()
{
    A::CrownMetrics M{{10.050,10.137,7.001},{5.304,3.927,2.764}};
    M.SpatialLayers=true;M.GeologicalLayers=true;M.CC0Production=true;M.CanopyGroundResponse=true;M.Yoshino=true;
    // Native crown and juvenile source dimensions from the same exact d19f log.
    M.Scans[0][0]={10.022,10.078,28.845};M.Scans[0][1]={10.583,9.710,23.170};M.Scans[0][2]={7.118,6.886,18.087};
    M.Scans[1][0]={5.430,5.181,14.632};M.Scans[1][1]={3.996,3.858,10.868};M.Scans[1][2]={2.816,2.712,7.682};
    M.Scans[2][0]={3.21357,3.74560,7.70675};M.Scans[3][0]={1.78753,1.78271,4.99879};
    M.Scans[unsigned(A::Role::Yoshino)][0]={13.67588135,13.84561401,8.462453};
    M.YoshinoProxyRadiusM=.11;M.YoshinoProxyHalfHeightM=.18;M.YoshinoProxyEmbedM=.06;
    const A::ScanDimensions fern[]={
        {.55194,.61342,.28680},{.98975,.89369,.42769},{.87433,.76523,.34902},{.57278,.59328,.21309}};
    const A::ScanDimensions grass[]={
        {.31701,.32656,.14669},{.28410,.27574,.16926},{.27879,.25507,.14235},
        {.21562,.22138,.21774},{.18779,.20103,.17772},{.19233,.20286,.14464},
        {.18484,.16231,.14043},{.16596,.18989,.09990},{.16096,.15853,.32255},
        {.14995,.13479,.28566},{.15303,.12816,.23626},{.06735,.07377,.11245},
        {.02357,.03440,.06021},{.01603,.02900,.08239},{.04304,.08858,.04783},
        {.08527,.07415,.04945},{.05520,.06889,.04707}};
    const A::ScanDimensions flower[]={
        {.22035,.25766,.16423},{.20180,.21796,.11387},{.16987,.16713,.10094},
        {.12211,.14354,.05544},{.21387,.20529,.04747}};
    for(unsigned I=0;I<4;++I)M.Scans[unsigned(A::Role::Fern)][I]=fern[I];
    for(unsigned I=0;I<17;++I)M.Scans[unsigned(A::Role::Grass)][I]=grass[I];
    for(unsigned I=0;I<5;++I)M.Scans[unsigned(A::Role::Flower)][I]=flower[I];
    return M;
}
struct Counts
{
    unsigned Grass=0,Fern=0,Flowers=0,OpenGrass=0,OpenTotal=0,ShadeGrass=0,ShadeTotal=0;
    double GroundEnvelope=0.;
    void Add(const A::Placement& p,const A::CrownMetrics& m)
    {
        if(p.Group!=A::Assembly::GroundMass)return;
        if(p.Kind!=A::Role::Grass&&p.Kind!=A::Role::Fern&&p.Kind!=A::Role::Flower)return;
        Grass+=unsigned(p.Kind==A::Role::Grass);Fern+=unsigned(p.Kind==A::Role::Fern);Flowers+=unsigned(p.Kind==A::Role::Flower);
        if(p.GroundCanopyLight>=.65){++OpenTotal;OpenGrass+=unsigned(p.Kind==A::Role::Grass);}
        if(p.GroundCanopyLight<=.35&&p.GroundCanopyLight>=0.){++ShadeTotal;ShadeGrass+=unsigned(p.Kind==A::Role::Grass);}
        const auto* d=m.Scan(p.Kind,p.Variant);assert(d);
        GroundEnvelope+=d->WidthM*d->DepthM*p.Scale*p.Scale; // bounding envelope only
    }
};
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    Counts TotalOld,TotalNew;unsigned TotalWet=0,TotalGrove=0,TotalBackground=0;
    for(std::uint64_t seed:{UINT64_C(0x48414e414d493031),UINT64_C(0x48414e414d493032)})
    {
        W::TerrainRecipe T;T.Seed=seed;T.Version=W::RosewaterTerrainVersion;T.HalfExtentM=256.;T.ReliefM=84.;T.MicroReliefM=.42;T.FineReliefM=.055;
        W::TerrainField Field;assert(Field.Build(T));const auto& Layout=Field.GetRosewaterLayout();
        const auto Source=[&](double X,double Y){return Field.SampleMesh(X,Y,1.);};
        const auto Walk=W::Rosewater::FindWalk(Layout,Source);assert(Walk.Found&&Walk.MeadowFound);
        const auto Pt=[](const W::Rosewater::Point& p){return H::Point{p.X,p.Y,p.Z};};
        H::RegionAnchors R;R.First={Pt(Walk.Approach),Pt(Walk.Grove),Pt(Walk.Bank),Pt(Walk.WetReach),Pt(Walk.Meadow),true,true,false,false,false};
        R.IslandCrown=Pt(Layout.IslandCrown);R.Ridge=Pt(Layout.Ridge);R.ActualIslandDry=H::Dry(Source(R.IslandCrown.X,R.IslandCrown.Y));R.ActualRidgeDry=H::Dry(Source(R.Ridge.X,R.Ridge.Y));
        const auto Outlet=Layout.Local(Layout.OutletSill.X,Layout.OutletSill.Y);
        for(double Offset:{6.,-6.,9.,-9.,12.,-12.}){const auto Pnt=Layout.World(Outlet.X+Offset,Outlet.Y);const auto Q=Source(Pnt.X,Pnt.Y);if(H::Dry(Q)){R.OutletBank={Pnt.X,Pnt.Y,Q.HeightM};R.ActualOutletDry=true;break;}}
        const auto Recipe=H::AuthorRosewaterInteriorCohorts(T,R,Layout,Source);assert(Recipe&&Recipe->Name=="rosewater-hollow-v7");
        W::BiomePopulation::Frozen Spring;assert(Spring.Begin(*Recipe,T,H::YoshinoLineage,true));
        W::AdaptiveMesh Mesh;W::AdaptivePlan MP;assert(W::BuildStudioAdaptive(Field,Mesh,MP));
        const auto Physical=[&](double X,double Y){
            W::TerrainSample P;const auto Q=Mesh.Query(X,Y);if(!Q.Valid)return P;
            P.Valid=true;P.HeightM=Q.HeightM;P.WaterSurfaceM=Q.WaterM;P.WaterDepthM=Q.DepthM;P.Wet=Q.Wet;P.Channel=Q.Channel;
            P.NormalX=Q.NX;P.NormalY=Q.NY;P.NormalZ=Q.NZ;P.Slope=std::hypot(Q.NX,Q.NY)/Q.NZ;
            P.Moisture=Q.Moisture;P.Exposure=Q.Exposure;P.CanopyPotential=Q.Canopy;P.FernPotential=Q.Fern;P.RockPotential=Q.Rock;P.DrainageDistanceM=Q.DrainageM;return P;
        };
        const auto Old=[&](double X,double Y){return Spring.Sample(Field,X,Y,Physical(X,Y),false);};
        const auto New=[&](double X,double Y){return Spring.Sample(Field,X,Y,Physical(X,Y),true);};
        const auto PopulationSeed=Spring.Seed(T.Seed);
        auto M=Metrics();M.YoshinoRootedMicrocells=true;M.YoshinoConnectedGroves=true;M.YoshinoInteriorCohorts=true;M.YoshinoLandmark=true;
        M.YoshinoLandmarkX=Layout.IslandCrown.X;M.YoshinoLandmarkY=Layout.IslandCrown.Y;
        // Both arms use one exact population seed and the same physical map;
        // only the named spring-floor composition is changed.
        unsigned Grove=0,Background=0,Wet=0;
        std::map<std::uint32_t,unsigned> DistrictSamples;
        for(int Y=-240;Y<=240;Y+=8)for(int X=-240;X<=240;X+=8){
            const auto Q=Physical(X,Y);const auto N=New(X,Y),O=Old(X,Y);
            if(!Q.Valid)continue;
            assert(N.HeightM==O.HeightM&&N.NormalX==O.NormalX&&N.NormalY==O.NormalY&&N.NormalZ==O.NormalZ&&N.WaterDepthM==O.WaterDepthM);
            assert(N.CanopyPotential==O.CanopyPotential&&N.Biome.YoshinoShare==O.Biome.YoshinoShare&&
                N.Biome.SignatureCore==O.Biome.SignatureCore&&N.Biome.SignatureGroveIntent==O.Biome.SignatureGroveIntent&&N.Biome.SignatureDistrictInterior==O.Biome.SignatureDistrictInterior&&O.Biome.HanamiFloor==0.);
            if(!Q.Wet&&!Q.Channel&&Q.WaterDepthM<=.001&&N.Biome.HanamiFloor>.35){
                const auto Region=Recipe->Sample(Field,X,Y,Q);std::uint32_t Id=0;double Weight=0.;
                for(std::size_t I=0;I<Region.RegionCount;++I)if(Region.RegionWeights[I].Weight>Weight){Id=Region.RegionWeights[I].RegionId;Weight=Region.RegionWeights[I].Weight;}
                if(Weight>=.5)++DistrictSamples[Id];
            }
            if(Q.Wet||Q.Channel||Q.WaterDepthM>.001){assert(N.Biome.HanamiFloor==0.);++Wet;}
            else if(N.Biome.HanamiFloor>.45)++Grove;
            else if(N.Biome.HanamiFloor==0.)++Background;
        }
        assert(Grove>5&&Background>100&&Wet>0);
        for(const auto ID:{0x48410112u,0x48410208u,0x48410309u,0x48410117u,0x48410114u}){
            std::printf("HANAMI_V7_FLOOR_DISTRICT seed=%llu id=%u dominant_dry_samples=%u\n",static_cast<unsigned long long>(seed),ID,DistrictSamples[ID]);assert(DistrictSamples[ID]>0);
        }
        TotalGrove+=Grove;TotalBackground+=Background;TotalWet+=Wet;
        std::set<std::pair<int,int>> Tiles;
        for(std::size_t I=0;I<Recipe->Size;++I){
            const auto& Reg=Recipe->Regions[I];if(W::HanamiSpringFloor::RegionStrength(Reg.Definition.RegionId)<=0.)continue;
            const int X=int(std::floor(Reg.X/A::TileM)),Y=int(std::floor(Reg.Y/A::TileM));
            Tiles.emplace(X,Y);Tiles.emplace(X+1,Y);Tiles.emplace(X,Y+1);
        }
        const auto Distance=[](double X,double Y,const H::Point& P,const H::Point& Q){const double DX=Q.X-P.X,DY=Q.Y-P.Y;const double U=std::clamp(((X-P.X)*DX+(Y-P.Y)*DY)/(DX*DX+DY*DY),0.,1.);return std::hypot(X-P.X-U*DX,Y-P.Y-U*DY);};
        const auto ClearPlacement=[&](const A::Placement& V){if(std::hypot(V.X-R.First.Approach.X,V.Y-R.First.Approach.Y)<=2.+V.HeelRadiusM)return false;return (V.Interaction!=A::Contact::Trunk&&V.Interaction!=A::Contact::Obstacle)||(Distance(V.X,V.Y,R.First.Approach,R.First.Grove)>=.9+V.HeelRadiusM&&Distance(V.X,V.Y,R.First.Grove,R.First.Bank)>=.9+V.HeelRadiusM);};
        // Confirm the exact actual two-seed V7 whole-map source qualification
        // before sampling paired floor tiles. Residency is still native-only.
        struct Coord{std::uint64_t X,Y;bool operator==(const Coord&)const=default;};
        struct Hash{std::size_t operator()(Coord K)const{return std::size_t(A::Mix(K.X^A::Mix(K.Y)));}};
        std::unordered_map<Coord,A::Site,Hash> Cache;
        const auto Cached=[&](double X,double Y){const Coord K{std::bit_cast<std::uint64_t>(X),std::bit_cast<std::uint64_t>(Y)};
            if(const auto I=Cache.find(K);I!=Cache.end())return I->second;
            const auto S=New(X,Y);Cache.emplace(K,S);return S;};
        std::set<std::uint64_t> WholeIDs;unsigned WholeCherry=0;
        for(int Y=-16;Y<16;++Y){for(int X=-16;X<16;++X){
            const auto Plan=A::PlanTile(PopulationSeed,X,Y,Cached,ClearPlacement,&M,false,true,true,true);
            for(const auto& P:Plan.Items)if(A::Mature(P.Kind)){assert(WholeIDs.insert(P.Id).second&&A::Owns(P,X,Y));WholeCherry+=unsigned(P.Kind==A::Role::Yoshino);}
        }Cache.clear();}
        const bool Seed32=seed==UINT64_C(0x48414e414d493032);
        std::printf("HANAMI_V7_FLOOR_WHOLE_CANOPY seed=%llu mature=%zu cherry=%u native=0\\n",static_cast<unsigned long long>(seed),WholeIDs.size(),WholeCherry);
        assert(WholeIDs.size()==(Seed32?752u:758u)&&WholeCherry==(Seed32?332u:353u));
        Counts OldCounts,NewCounts;std::map<std::uint64_t,A::Placement> Crowns;
        for(const auto& XY:Tiles){
            const auto B=A::PlanTile(PopulationSeed,XY.first,XY.second,Old,ClearPlacement,&M,true,true,false,true);
            const auto N=A::PlanTile(PopulationSeed,XY.first,XY.second,New,ClearPlacement,&M,true,true,false,true);
            const auto Again=A::PlanTile(PopulationSeed,XY.first,XY.second,New,ClearPlacement,&M,true,true,false,true);
            assert(N.Items==Again.Items&&N.Items.size()<=A::TileBudget);
            std::vector<A::Placement> BT,NT;
            for(const auto& V:B.Items){OldCounts.Add(V,M);TotalOld.Add(V,M);if(A::Mature(V.Kind))BT.push_back(V);}
            for(const auto& V:N.Items){const auto S=New(V.X,V.Y);assert(S.Valid&&!S.Wet&&!S.Channel&&S.WaterDepthM<=.001);
                NewCounts.Add(V,M);TotalNew.Add(V,M);if(A::Mature(V.Kind)){NT.push_back(V);if(V.Kind==A::Role::Yoshino)Crowns.emplace(V.Id,V);}}
            assert(BT==NT);
        }
        assert(NewCounts.Grass&&NewCounts.Fern&&NewCounts.Flowers);
        std::printf("HANAMI_REAL_TERRAIN seed=%llu tiles=%zu grove=%u background=%u water=%u old_grass=%u old_fern=%u old_flowers=%u new_grass=%u new_fern=%u new_flowers=%u old_envelope_m2=%.6f new_envelope_m2=%.6f open_grass=%u/%u shade_grass=%u/%u planned_cherry=%zu native=0\n",
            static_cast<unsigned long long>(seed),Tiles.size(),Grove,Background,Wet,OldCounts.Grass,OldCounts.Fern,OldCounts.Flowers,NewCounts.Grass,NewCounts.Fern,NewCounts.Flowers,
            OldCounts.GroundEnvelope,NewCounts.GroundEnvelope,NewCounts.OpenGrass,NewCounts.OpenTotal,NewCounts.ShadeGrass,NewCounts.ShadeTotal,Crowns.size());
        // Fixture-only simulation of admitted Crown records at V5 planned
        // positions. Actual native gate still requires registered mesh and
        // physical terrain support; this does not fabricate a native receipt.
        std::vector<P::Crown> Roots;
        for(const auto& V:Crowns)Roots.push_back({V.first,V.second.X,V.second.Y,true});
        const auto Clear=[](double,double){return true;};
        std::set<std::uint64_t> IDs;unsigned Deposits=0;
        for(const auto& XY:Tiles)for(const auto& X:P::Plan(XY.first,XY.second,Roots,New,Clear)){
            assert(IDs.insert(X.Id).second&&std::floor(X.X/16.)==XY.first&&std::floor(X.Y/16.)==XY.second);
            const auto S=New(X.X,X.Y);assert(S.Valid&&!S.Wet&&!S.Channel&&S.WaterDepthM<=.001);++Deposits;
        }
        assert(Deposits<=Roots.size()*P::InitialSeasonReserve&&Deposits<=Tiles.size()*P::TileVisualCap);
        std::printf("HANAMI_REAL_TERRAIN_PETALS seed=%llu fixture_roots=%zu finite_tokens=%u natural_scale=%.2f native_registered=0 optical=0\n",
            static_cast<unsigned long long>(seed),Roots.size(),Deposits,P::IndividualPetalScale);
    }
    std::printf("HANAMI_V7_FLOOR_PRE_GATE old_grass=%u old_fern=%u old_flowers=%u new_grass=%u new_fern=%u new_flowers=%u open_grass=%u/%u shade_grass=%u/%u wet=%u grove=%u background=%u portable_only=1\n",
        TotalOld.Grass,TotalOld.Fern,TotalOld.Flowers,TotalNew.Grass,TotalNew.Fern,TotalNew.Flowers,TotalNew.OpenGrass,TotalNew.OpenTotal,TotalNew.ShadeGrass,TotalNew.ShadeTotal,TotalWet,TotalGrove,TotalBackground);
    assert(TotalNew.Flowers>TotalOld.Flowers&&TotalNew.Grass&&TotalNew.Fern&&TotalNew.OpenTotal>5&&TotalNew.ShadeTotal>5);
    assert(double(TotalNew.OpenGrass)/TotalNew.OpenTotal>double(TotalNew.ShadeGrass)/TotalNew.ShadeTotal);
    std::printf("HANAMI_V7_FLOOR_REAL_TERRAIN_TWO_SEED_PASS old_flowers=%u new_flowers=%u old_grass=%u new_grass=%u open_grass=%u/%u shade_grass=%u/%u wet=%u grove=%u background=%u portable_only=1\n",
       TotalOld.Flowers,TotalNew.Flowers,TotalOld.Grass,TotalNew.Grass,TotalNew.OpenGrass,TotalNew.OpenTotal,TotalNew.ShadeGrass,TotalNew.ShadeTotal,TotalWet,TotalGrove,TotalBackground);
}
