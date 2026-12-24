#include "../../Source/UnwrittenLands/WildwoodStudio/StudioAdaptiveField.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioWaterMesh.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/StudioRapids.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <bit>
using namespace WildwoodStudio;
// Native FSHA1 receives the contiguous FVector(double xyz) array in cm,
// then the contiguous int32 index array. This portable hash consumes the
// same byte stream, verifies the standard abc vector, and reports the digest.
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
struct Count {unsigned Faces=0;double Area=0.,MaxGrade=0.;void add(double grade,double area){++Faces;Area+=area;MaxGrade=std::max(MaxGrade,grade);}};
struct Detail {double Grade,Area;std::size_t Face;std::string Class;double X,Y;};
int main(int argc,char** argv){
    SHA1 known;known.add("abc",3);assert(known.finish()==0xa9993e36u);
    TerrainRecipe recipe;recipe.HalfExtentM=256.;recipe.CellM=4.;recipe.ReliefM=84.;recipe.FineReliefM=.055;
    const bool reproduce=argc==2&&std::string(argv[1])=="--reproduce-af4c";
    TerrainField field;assert(field.Build(recipe,true,!reproduce));
    AdaptiveMesh mesh;AdaptivePlan plan;assert(BuildStudioAdaptive(field,mesh,plan));
    SHA1 geometry;
    for(const auto& v:mesh.Vertices()){const std::array<double,3> pos{mesh.X(v)*100.,mesh.Y(v)*100.,double(v.HeightM)*100.};geometry.add(pos.data(),sizeof(pos));}
    geometry.add(mesh.Indices().data(),mesh.Indices().size()*sizeof(std::uint32_t));
    const auto digest=geometry.finish();
    const auto water=BuildWaterMesh(mesh,true);
    std::printf("FULL ACTUAL FIELD terrain=%zu faces=%zu levels=%zu,%zu,%zu digest=%08x water_vertices=%zu water_faces=%u wet_area=%.6f steep_area=%.6f max_grade=%.6f\n",
        mesh.Vertices().size(),mesh.Indices().size()/3,plan.Levels[0],plan.Levels[1],plan.Levels[2],digest,water.Vertices.size(),water.Faces,water.AreaM2,water.SteepAreaM2,water.MaximumGrade);std::fflush(stdout);
    assert(water.SourceFaces.size()==water.Faces&&water.Indices.size()==std::size_t(water.Faces)*3);
    assert(plan.Valid()&&mesh.Indices().size()/3==1500000);
    const bool exactPrior=mesh.Vertices().size()==751025&&digest==0x35118946u&&water.Vertices.size()==51548&&water.Faces==87131&&std::abs(water.AreaM2-28447.420)<.01&&std::abs(water.SteepAreaM2-267.912)<.01;
    std::printf("AF4C exact native reproduction=%d\n",int(exactPrior));
    if(!reproduce){
        TerrainField prior;assert(prior.Build(recipe,true,false));
        unsigned changed=0,oldDryNewWet=0,newWetAuthorized=0,oldWetNewDry=0;
        double maxTerrainDrop=0.,maxTerrainRaise=0.;
        // Audit every actual adaptive vertex against the exact prior hydraulic
        // field at the same position. The underlying adaptive triangulation
        // can change with the new land, so compare actual heights, not indices.
        for(const auto& v:mesh.Vertices()){
            const double x=mesh.X(v),y=mesh.Y(v);const auto old=prior.SurfaceSample(x,y);
            const double change=double(v.HeightM)-old.HeightM;
            if(std::abs(change)>.0001){++changed;
                maxTerrainDrop=std::max(maxTerrainDrop,-change);maxTerrainRaise=std::max(maxTerrainRaise,change);}
            const bool oldWet=old.MeshWaterSurfaceM-old.HeightM>.025,newWet=double(v.WaterM)-double(v.HeightM)>.025;
            if(oldWet&&!newWet)++oldWetNewDry;
            if(!oldWet&&newWet){++oldDryNewWet;const auto q=field.SurfaceSample(x,y);
                // Actual inland wet geometry must come from a declared routed
                // channel or genuine hydraulic depression, not broad flooding.
                const bool authorized=(q.Channel||q.Pond||q.MeshWaterChannel)&&q.MeshWaterSurfaceM>q.HeightM+.024;
                newWetAuthorized+=unsigned(authorized);}
        }
        std::printf("FULL TERRAIN CHANGE vertices=%u max_drop=%.3fm max_raise=%.3fm old_dry_new_wet=%u authorized=%u old_wet_new_dry=%u\n",changed,maxTerrainDrop,maxTerrainRaise,oldDryNewWet,newWetAuthorized,oldWetNewDry);std::fflush(stdout);
        assert(maxTerrainDrop<.001&&maxTerrainRaise<=.751&&oldDryNewWet==newWetAuthorized);
    }
    std::map<std::string,Count> categories;std::map<std::pair<int,int>,Count> regions;std::vector<Detail> severe;
    double maxContactError=0.,maxDepthError=0.;unsigned wetCentres=0;
    for(const auto& p:water.Vertices){const auto q=mesh.Query(p.X,p.Y);assert(q.Valid);
        maxContactError=std::max(maxContactError,std::abs(q.WaterM-p.Z));maxDepthError=std::max(maxDepthError,std::abs(q.DepthM-p.Depth));}
    for(std::size_t n=0;n<water.Indices.size();n+=3){
        const auto& a=water.Vertices[water.Indices[n]];const auto& b=water.Vertices[water.Indices[n+1]];const auto& c=water.Vertices[water.Indices[n+2]];
        const double ux=c.X-a.X,uy=c.Y-a.Y,uz=c.Z-a.Z,vx=b.X-a.X,vy=b.Y-a.Y,vz=b.Z-a.Z;
        const double nz=ux*vy-uy*vx,grade=std::hypot(uy*vz-uz*vy,uz*vx-ux*vz)/nz,area=.5*nz;
        const double x=(a.X+b.X+c.X)/3.,y=(a.Y+b.Y+c.Y)/3.,z=(a.Z+b.Z+c.Z)/3.;
        const auto q=mesh.Query(x,y);assert(q.Valid&&q.WaterM>=q.HeightM-1.e-5);
        maxContactError=std::max(maxContactError,std::abs(q.WaterM-z));
        if(grade<=1.)continue;
        const auto& f=field.SurfaceSample(x,y);const double sourceGrade=std::hypot(f.MeshWaterStageDX,f.MeshWaterStageDY);
        const double cross=sourceGrade>1.e-9?std::abs((uy*vz-uz*vy)*f.MeshWaterStageDY-(uz*vx-ux*vz)*f.MeshWaterStageDX)/(nz*sourceGrade):grade;
        const auto parent=water.SourceFaces[n/3];std::array<TerrainSample,3> source{};std::array<double,3> stage{},depth{};
        bool drySupport=false,unsupported=false,channel=false,pond=false,distinctStage=false;
        for(unsigned j=0;j<3;++j){const auto& v=mesh.Vertices()[mesh.Indices()[parent*3+j]];source[j]=field.SurfaceSample(mesh.X(v),mesh.Y(v));stage[j]=v.WaterM;depth[j]=double(v.WaterM)-double(v.HeightM);
            if(depth[j]<=0.){drySupport|=source[j].MeshWaterConstrained;unsupported|=source[j].MeshWaterSourceNode==NoReceiver&&stage[j]<.05;}
            else{channel|=source[j].MeshWaterChannel;pond|=source[j].Pond;}}
        for(unsigned j=1;j<3;++j)if(source[j].MeshWaterSourceBasin!=source[0].MeshWaterSourceBasin)distinctStage=true;
        std::string kind=(std::min({a.Depth,b.Depth,c.Depth})>.025?"FULL":"CLIPPED");
        kind+=unsupported?"_SEA_DRY_SUPPORT":drySupport?"_CONSTRAINED_BANK":pond&&channel?"_POND_STREAM":pond?"_POND":channel?"_STREAM":"_SEA_OR_OTHER";
        if(distinctStage)kind+="_BASIN_SWITCH";if(cross>1.)kind+="_CROSS";if(sourceGrade>1.)kind+="_TRUE_LONGITUDINAL";
        categories[kind].add(grade,area);regions[{int(std::floor(x/16.)),int(std::floor(y/16.))}].add(grade,area);severe.push_back({grade,area,n/3,kind,x,y});
    }
    for(std::size_t i=0;i<field.Nodes().size();++i)if(field.Nodes()[i].Channel){const auto q=field.SurfaceSample(double(i%field.Width())*recipe.CellM-recipe.HalfExtentM,double(i/field.Width())*recipe.CellM-recipe.HalfExtentM);wetCentres+=unsigned(q.MeshWaterSurfaceM>q.HeightM+.025);}
    for(const auto& [name,c]:categories)std::printf("CLASS %s faces=%u area=%.6f max_grade=%.6f\n",name.c_str(),c.Faces,c.Area,c.MaxGrade);
    std::vector<std::pair<std::pair<int,int>,Count>> ordered(regions.begin(),regions.end());
    std::sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b){return a.second.Area>b.second.Area;});
    for(std::size_t i=0;i<std::min<std::size_t>(20,ordered.size());++i){const auto& [k,c]=ordered[i];std::printf("REGION signed_tile=%d,%d faces=%u area=%.6f max_grade=%.6f\n",k.first,k.second,c.Faces,c.Area,c.MaxGrade);}
    const auto dump=[&](const Detail& d){
        std::printf("FACE grade=%.6f area=%.9f center=%.5f,%.5f class=%s parent=%zu\n",d.Grade,d.Area,d.X,d.Y,d.Class.c_str(),water.SourceFaces[d.Face]);
        const auto parent=water.SourceFaces[d.Face];
        for(unsigned j=0;j<3;++j){const auto& v=mesh.Vertices()[mesh.Indices()[parent*3+j]];const auto s=field.SurfaceSample(mesh.X(v),mesh.Y(v));
            std::printf("  parent_vertex %.5f,%.5f actual_ground=%.5f stage=%.5f depth=%.5f analytic_stage=%.5f source_node=%zu basin=%zu channel=%d pond=%d constrained=%d tangent=%.4f,%.4f\n",mesh.X(v),mesh.Y(v),double(v.HeightM),double(v.WaterM),double(v.WaterM)-double(v.HeightM),s.MeshWaterSurfaceM,s.MeshWaterSourceNode,s.MeshWaterSourceBasin,int(s.MeshWaterChannel),int(s.Pond),int(s.MeshWaterConstrained),s.MeshWaterStageDX,s.MeshWaterStageDY);}
    };
    std::sort(severe.begin(),severe.end(),[](const Detail& a,const Detail& b){return a.Grade>b.Grade;});
    for(std::size_t j=0;j<std::min<std::size_t>(12,severe.size());++j)dump(severe[j]);
    std::sort(severe.begin(),severe.end(),[](const Detail& a,const Detail& b){return a.Area>b.Area;});
    for(std::size_t j=0;j<std::min<std::size_t>(12,severe.size());++j)dump(severe[j]);
    std::printf("FULL CONTACT exact max water error=%.9fm depth error=%.9fm; actual wet route centres=%u; steep regions=%zu\n",maxContactError,maxDepthError,wetCentres,regions.size());std::fflush(stdout);
    assert(maxContactError<.00002&&maxDepthError<.00002&&wetCentres==300);
    if(reproduce)assert(exactPrior);
    for(const auto point:{std::pair{32.,24.},std::pair{-36.,-92.}}){
        const auto q=mesh.Query(point.first,point.second);
        std::printf("ACTUAL PRIOR DRY ANCHOR %.0f,%.0f depth=%.6f normal_z=%.6f\n",point.first,point.second,q.DepthM,q.NZ);
        std::fflush(stdout);assert(q.Valid&&q.DepthM<=.025&&q.NZ>=.85);
    }
    std::fflush(stdout);
    const auto sections=SeparateRapids(field,mesh,water);
    std::printf("FULL RAPID CLASS ordinary_faces=%zu genuine_rapid_faces=%u area=%.6f thin_edge_faces=%u thin_area=%.6f design_max_width=%.3fm actual_max_width=%.3fm edge_overshoot=%.6fm max_cross=%.6f max_grade=%.6f unsupported_faces=%u unsupported_steep_area=%.6f\n",sections.OrdinaryIndices.size()/3,sections.RapidFaceCount,sections.RapidAreaM2,sections.RapidEdgeFaceCount,sections.RapidEdgeAreaM2,sections.MaxRapidWidthM,sections.MaxRapidActualWidthM,sections.MaxRapidEdgeOvershootM,sections.MaxRapidCrossGrade,sections.MaxRapidGrade,sections.UnsupportedFaceCount,sections.UnsupportedSteepAreaM2);std::fflush(stdout);
    assert(sections.Faces.size()==water.Faces&&sections.OrdinaryIndices.size()+sections.RapidIndices.size()+sections.RapidEdgeIndices.size()+sections.UnsupportedIndices.size()==water.Indices.size());
    std::map<unsigned,Count> rejectedByReason;unsigned examples=0;
    for(std::size_t i=0;i<sections.Faces.size();++i){const auto& f=sections.Faces[i];if(f.Type!=RapidGeometry::Kind::Unsupported)continue;
        const auto& a=water.Vertices[water.Indices[3*i]];const auto& b=water.Vertices[water.Indices[3*i+1]];const auto& c=water.Vertices[water.Indices[3*i+2]];
        const double area=.5*((c.X-a.X)*(b.Y-a.Y)-(c.Y-a.Y)*(b.X-a.X));
        rejectedByReason[f.FailureMask].add(std::hypot(f.Longitudinal,f.Cross),area);
        if(examples++<30){const double x=(a.X+b.X+c.X)/3.,y=(a.Y+b.Y+c.Y)/3.;const auto q=field.SurfaceSample(x,y);
            std::printf("UNQUALIFIED mask=%u face=%zu xy=%.4f,%.4f area=%.6f depth=%.5f source_grade=%.5f long=%.5f cross=%.5f source_dist=%.5f width=%.5f source=%zu\n",f.FailureMask,i,x,y,area,f.Depth,f.SourceGrade,f.Longitudinal,f.Cross,q.MeshWaterSourceDistanceM,q.MeshWaterSourceWidthM,q.MeshWaterSourceNode);
            const auto parent=water.SourceFaces[i];for(unsigned k=0;k<3;++k){const auto& v=mesh.Vertices()[mesh.Indices()[parent*3+k]];const auto z=field.SurfaceSample(mesh.X(v),mesh.Y(v));
                std::printf("  actual source corner %.3f,%.3f depth=%.5f stage=%.5f source=%zu dist=%.5f width=%.5f tangent=%.5f,%.5f channel=%d pond=%d\n",mesh.X(v),mesh.Y(v),double(v.WaterM)-double(v.HeightM),double(v.WaterM),z.MeshWaterSourceNode,z.MeshWaterSourceDistanceM,z.MeshWaterSourceWidthM,z.MeshWaterStageDX,z.MeshWaterStageDY,int(z.MeshWaterChannel),int(z.Pond));}}
    }
    for(const auto& [reason,c]:rejectedByReason)std::printf("UNQUALIFIED_REASON mask=%u faces=%u area=%.6f\n",reason,c.Faces,c.Area);
    std::fflush(stdout);
    // The whole independent Studio footprint. Any steep face not proven to
    // be a physically wet, narrow, descending channel remains a failure.
    assert(!reproduce&&sections.RapidFaceCount>0&&sections.UnsupportedSteepAreaM2<=.1&&water.MaximumGrade<=2.&&sections.MaxRapidWidthM<=9.8&&sections.MaxRapidActualWidthM<=9.8&&sections.MaxRapidCrossGrade<=1.);
}
