#pragma once
#include "Verdant/Relics/ScarSection.h"
#include <cassert>

// Synthetic section around Terra's actual fitted one-parent replacement.
// Positions are in UE centimetres. Exterior faces retain the grid seams.
static void CheckScarSection(const Verdant::Relics::NurseLog::Scene& scene)
{
    namespace Cut=Verdant::Relics::NurseLog::Scar;
    const auto& mesh=scene.SoilMesh;
    constexpr unsigned k=Cut::Mesh::Parent,n=257*257;
    const auto id=[](int i)->unsigned{return i==0?k:i==1?k+1:i==2?k+257:n+unsigned(i)-3;};
    const auto position=[&](unsigned i)->Cut::XYZ{
        if (i<n) return {400.*(int(i%257)-128),400.*(int(i/257)-128),i==k?5839.:5840.};
        const auto& p=mesh.Vertices.at(i==n+25?3:i-n+3).P;
        return {100.*p.X,100.*p.Y,100.*p.Z};
    };
    const auto floor=[&](Cut::XYZ p)->std::optional<double>{
        const auto h=mesh.At(mesh.Stamp,p[0]/100.,p[1]/100.);
        if (!h) return {};
        return 100.*h->Height;
    };
    std::vector<unsigned> faces{k,k+1,k+1-257,k+1,k+257,k+258,k+257,k,k+256};
    for (const auto& face:mesh.Faces)
        faces.insert(faces.end(),{id(face[1]),id(face[0]),id(face[2])});
    Cut::Record result;
    const auto test=[&](const auto& tris,const auto& query){
        return Cut::Match(mesh,mesh.Stamp,n+26,tris,position,query,result);
    };
    assert(test(faces,floor) && result.Faces==51 && result.Seams==3 && result.Queries==79);
    auto bad=faces;
    bad.insert(bad.end(),{k,k+257,k+1}); // old covering face
    assert(!test(bad,floor));
    bad=faces;
    bad.erase(bad.begin(),bad.begin()+3);
    assert(!test(bad,floor));
    bad=faces;
    std::swap(bad[9],bad[10]);
    assert(!test(bad,floor));
    bad=faces;
    bad.erase(bad.end()-3,bad.end());
    assert(!test(bad,floor));
    bad=faces;
    std::copy_n(faces.begin()+9,3,bad.end()-3);
    assert(!test(bad,floor));
    bad=faces;
    *std::find(bad.begin(),bad.end(),n)=n+25; // duplicate coincident node
    assert(!test(bad,floor));
    bad=faces;
    bad[9]=n+26;
    assert(!test(bad,floor));
    const auto old=[](Cut::XYZ p){return 5839.+.0025*(p[0]+20800.+p[1]-12800.);};
    assert(!test(faces,old));
    const auto unknown=[](Cut::XYZ)->std::optional<double>{return {};};
    assert(!test(faces,unknown));
    auto stale=mesh.Stamp;
    ++stale.Surface;
    assert(!Cut::Match(mesh,stale,n+26,faces,position,floor,result));
}
