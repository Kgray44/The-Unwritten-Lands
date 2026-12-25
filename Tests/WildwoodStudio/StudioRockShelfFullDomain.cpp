#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRapids.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <bit>
using namespace WildwoodStudio;
// Exact native geometry hash, copied from the already qualified full-domain
// witness. This is a strict optional physical-revision test, not native render.
struct SHA1 {
    std::array<std::uint32_t,5> H{0x67452301u,0xefcdab89u,0x98badcfeu,0x10325476u,0xc3d2e1f0u};
    std::array<unsigned char,64> Buffer{};std::size_t Used=0;std::uint64_t Bytes=0;
    void block(){
        std::array<std::uint32_t,80> W{};
        for(unsigned i=0;i<16;++i)W[i]=(std::uint32_t(Buffer[4*i])<<24)|(std::uint32_t(Buffer[4*i+1])<<16)|(std::uint32_t(Buffer[4*i+2])<<8)|Buffer[4*i+3];
        for(unsigned i=16;i<80;++i)W[i]=std::rotl(W[i-3]^W[i-8]^W[i-14]^W[i-16],1);
        auto a=H[0],b=H[1],c=H[2],d=H[3],e=H[4];
        for(unsigned i=0;i<80;++i){std::uint32_t f=0,k=0;
            if(i<20){f=(b&c)|((~b)&d);k=0x5a827999u;}
            else if(i<40){f=b^c^d;k=0x6ed9eba1u;}
            else if(i<60){f=(b&c)|(b&d)|(c&d);k=0x8f1bbcdcu;}
            else {f=b^c^d;k=0xca62c1d6u;}
            const auto t=std::rotl(a,5)+f+e+k+W[i];e=d;d=c;c=std::rotl(b,30);b=a;a=t;
        }
        H[0]+=a;H[1]+=b;H[2]+=c;H[3]+=d;H[4]+=e;Used=0;
    }
    void add(const void* raw,std::size_t n){
        const auto* p=static_cast<const unsigned char*>(raw);Bytes+=n;
        while(n){const auto c=std::min(n,Buffer.size()-Used);std::memcpy(Buffer.data()+Used,p,c);Used+=c;p+=c;n-=c;if(Used==64)block();}
    }
    std::uint32_t finish(){
        const auto bits=Bytes*8u;unsigned char one=0x80;add(&one,1);
        const unsigned char zero=0;while(Used!=56)add(&zero,1);
        unsigned char len[8];for(unsigned i=0;i<8;++i)len[i]=static_cast<unsigned char>((bits>>(56-8*i))&255);add(len,8);return H[0];
    }
};

std::uint32_t Digest(const AdaptiveMesh& mesh){
    SHA1 geometry;
    for(const auto& v:mesh.Vertices()){const std::array<double,3> pos{mesh.X(v)*100.,mesh.Y(v)*100.,double(v.HeightM)*100.};geometry.add(pos.data(),sizeof(pos));}
    geometry.add(mesh.Indices().data(),mesh.Indices().size()*sizeof(std::uint32_t));return geometry.finish();
}
int main(){
    SHA1 known;known.add("abc",3);assert(known.finish()==0xa9993e36u);
    TerrainRecipe recipe;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.FineReliefM=.055;
    TerrainField baseline,trial;assert(baseline.Build(recipe));
    auto changedRecipe=recipe;changedRecipe.Version=RockShelfTerrainVersion;assert(trial.Build(changedRecipe));
    // All coarse drainage node physical identity must remain exact.
    assert(baseline.Nodes().size()==trial.Nodes().size());
    for(std::size_t i=0;i<baseline.Nodes().size();++i){
        const auto& a=baseline.Nodes()[i];const auto& b=trial.Nodes()[i];
        assert(a.RawHeightM==b.RawHeightM&&a.Receiver==b.Receiver&&a.FlowAreaM2==b.FlowAreaM2&&a.Channel==b.Channel&&a.Pond==b.Pond);
    }
    AdaptiveMesh oldMesh,newMesh;AdaptivePlan oldPlan,newPlan;
    assert(BuildStudioAdaptive(baseline,oldMesh,oldPlan)&&BuildStudioAdaptive(trial,newMesh,newPlan));
    const auto oldDigest=Digest(oldMesh),newDigest=Digest(newMesh);
    std::printf("SHELF REVISIONS old=%08x new=%08x old_vertices=%zu new_vertices=%zu old_faces=%zu new_faces=%zu old_levels=%zu,%zu,%zu new_levels=%zu,%zu,%zu\n",oldDigest,newDigest,oldMesh.Vertices().size(),newMesh.Vertices().size(),oldMesh.Indices().size()/3,newMesh.Indices().size()/3,oldPlan.Levels[0],oldPlan.Levels[1],oldPlan.Levels[2],newPlan.Levels[0],newPlan.Levels[1],newPlan.Levels[2]);std::fflush(stdout);
    // Preserve exact current V1, and demand a real independently identified physical change.
    assert(oldDigest==0xeb983d61u&&newDigest!=oldDigest&&oldPlan.Valid()&&newPlan.Valid()&&newMesh.Indices().size()/3<=1500000);
    // Identical baseline vertex lattice, adaptive cell levels, face indices,
    // water scalar values and dry contact. Test actual physical mesh deltas,
    // rather than counting analytic elevations no longer altered by design.
    assert(oldPlan.Cell==newPlan.Cell&&oldMesh.Indices()==newMesh.Indices()&&oldMesh.CellFaceOffsets()==newMesh.CellFaceOffsets()&&oldMesh.Vertices().size()==newMesh.Vertices().size());
    unsigned changed=0,wetChanged=0,unsupported=0,unsafeFaces=0;
    double maxRaise=0.,maxDrop=0.,maxWetStageDelta=0.,maxPhysicalDelta=0.;
    for(std::size_t i=0;i<newMesh.Vertices().size();++i){
        const auto& v=newMesh.Vertices()[i];const auto& old=oldMesh.Vertices()[i];
        const double x=newMesh.X(v),y=newMesh.Y(v);const auto a=baseline.SurfaceSample(x,y),b=trial.SurfaceSample(x,y);
        assert(old.X8==v.X8&&old.Y8==v.Y8&&old.WaterM==v.WaterM&&old.Channel==v.Channel&&old.DrainageM==v.DrainageM);
        assert(a.HeightM==b.HeightM&&a.MeshWaterSurfaceM==b.MeshWaterSurfaceM&&a.WaterSurfaceM==b.WaterSurfaceM);
        const double dh=double(v.HeightM)-old.HeightM;
        maxRaise=std::max(maxRaise,dh);maxDrop=std::max(maxDrop,-dh);maxPhysicalDelta=std::max(maxPhysicalDelta,std::abs(dh));
        if(std::abs(dh)>.00001){++changed;unsupported+=unsigned(a.Channel||a.Pond||a.Wet||a.MeshWaterChannel||a.MeshWaterSpill||a.MeshWaterConstrained||a.DrainageDistanceM<10.||a.HeightM-a.WaterSurfaceM<2.5||a.HeightM-a.MeshWaterSurfaceM<2.5);}
        wetChanged+=unsigned((double(old.WaterM)-old.HeightM>.025)!=(double(v.WaterM)-v.HeightM>.025));
        maxWetStageDelta=std::max(maxWetStageDelta,std::abs(double(old.WaterM)-v.WaterM));
        assert(std::abs(double(old.HeightM)-a.HeightM)<.0001);
    }
    for(std::size_t k=0;k<newMesh.Indices().size();k+=3){
        bool moved=false,unsafe=false;
        for(unsigned j=0;j<3;++j){const auto i=newMesh.Indices()[k+j];const auto& a=oldMesh.Vertices()[i];const auto& b=newMesh.Vertices()[i];moved=moved||a.HeightM!=b.HeightM;unsafe=unsafe||a.Channel||double(a.HeightM)-a.WaterM<2.5||a.DrainageM<10.f;}
        unsafeFaces+=unsigned(moved&&unsafe);
    }
    std::printf("SHELF ACTUAL MESH changed=%u max_raise=%.6fm max_drop=%.6fm unauthorized=%u unsafe_changed_faces=%u wet_changed=%u wet_stage_error=%.9fm max_mesh_vertex_delta=%.6fm exact_topology=1\n",changed,maxRaise,maxDrop,unsupported,unsafeFaces,wetChanged,maxWetStageDelta,maxPhysicalDelta);std::fflush(stdout);
    assert(changed>0&&maxRaise>.01&&maxRaise<=.24001&&maxDrop<=.000001&&unsupported==0&&unsafeFaces==0&&wetChanged==0&&maxWetStageDelta==0.);
    const auto oldWater=BuildWaterMesh(oldMesh,true),newWater=BuildWaterMesh(newMesh,true);
    const auto rapids=SeparateRapids(trial,newMesh,newWater);
    unsigned wetCentres=0;double contact=0.,depth=0.;
    for(std::size_t i=0;i<trial.Nodes().size();++i)if(trial.Nodes()[i].Channel){
        const auto q=trial.SurfaceSample(double(i%trial.Width())*recipe.CellM-recipe.HalfExtentM,double(i/trial.Width())*recipe.CellM-recipe.HalfExtentM);wetCentres+=unsigned(q.MeshWaterSurfaceM>q.HeightM+.025);
    }
    for(const auto& v:newWater.Vertices){const auto q=newMesh.Query(v.X,v.Y);assert(q.Valid);contact=std::max(contact,std::abs(q.WaterM-v.Z));depth=std::max(depth,std::abs(q.DepthM-v.Depth));}
    std::printf("SHELF HYDRAULICS old_vertices=%zu new_vertices=%zu old_faces=%u new_faces=%u old_wet=%.6f new_wet=%.6f wet_centres=%u contact=%.9f depth=%.9f unsupported=%u area=%.6f grade=%.6f cross=%.6f\n",oldWater.Vertices.size(),newWater.Vertices.size(),oldWater.Faces,newWater.Faces,oldWater.AreaM2,newWater.AreaM2,wetCentres,contact,depth,rapids.UnsupportedFaceCount,rapids.UnsupportedSteepAreaM2,newWater.MaximumGrade,rapids.MaxRapidCrossGrade);std::fflush(stdout);
    assert(wetCentres==300&&contact<.00002&&depth<.00002&&rapids.UnsupportedFaceCount==0&&rapids.UnsupportedSteepAreaM2<=.1&&newWater.MaximumGrade<=2.&&rapids.MaxRapidCrossGrade<=1.);
    // Distinct geometry must not silently modify wet footprint despite dry-only source.
    assert(newWater.AreaM2==oldWater.AreaM2&&newWater.Vertices.size()==oldWater.Vertices.size()&&newWater.Indices==oldWater.Indices&&newWater.SourceFaces==oldWater.SourceFaces);
    for(std::size_t i=0;i<newWater.Vertices.size();++i){const auto& a=oldWater.Vertices[i];const auto& b=newWater.Vertices[i];assert(a.X==b.X&&a.Y==b.Y&&a.Z==b.Z&&a.Depth==b.Depth);}
    for(const auto xy:{std::pair{32.,24.},std::pair{-36.,-92.},std::pair{-200.,168.}}){
        const auto a=oldMesh.Query(xy.first,xy.second),b=newMesh.Query(xy.first,xy.second);
        std::printf("SHELF DRY ANCHOR %.0f,%.0f old_height=%.6f new_height=%.6f old_nz=%.6f new_nz=%.6f new_depth=%.6f\n",xy.first,xy.second,a.HeightM,b.HeightM,a.NZ,b.NZ,b.DepthM);std::fflush(stdout);
        assert(a.Valid&&b.Valid&&b.DepthM<=.025&&b.NZ>=(xy.first==-200.?0.6:0.85));
    }
}
