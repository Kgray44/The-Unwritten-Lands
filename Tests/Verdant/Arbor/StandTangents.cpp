// Independent check of terminal cap splits with the installed UE 5.9
// tangent library. Only our own recipe buffers go over stdin.
#include <mikktspace.h>
#include <vector>
#include <array>
#include <map>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <io.h>
#include <fcntl.h>
using C=const SMikkTSpaceContext*;
struct Vertex {float p[3],n[3],uv[2];};
std::vector<Vertex> points;
std::vector<int> ids;
using Frame=std::array<float,4>;
std::map<int,std::vector<Frame>> distinct;
int main(){
    _setmode(_fileno(stdin),_O_BINARY);
    int nv=0,ni=0;
    if (fread(&nv,4,1,stdin)!=1||fread(&ni,4,1,stdin)!=1||nv<3||ni<3||nv>50000||ni>200000)return 1;
    points.resize(nv);ids.resize(ni);
    if (fread(points.data(),sizeof(Vertex),nv,stdin)!=size_t(nv)||fread(ids.data(),4,ni,stdin)!=size_t(ni)) return 2;
    if (ni%3!=0 || std::any_of(ids.begin(),ids.end(),[nv](int i){return i<0 || i>=nv;})) return 4;
    SMikkTSpaceInterface api{};
    api.m_getNumFaces=[](C){return int(ids.size()/3);};
    api.m_getNumVerticesOfFace=[](C,int){return 3;};
    api.m_getPosition=[](C,float* out,int f,int i){std::copy_n(points[ids[3*f+i]].p,3,out);};
    api.m_getNormal=[](C,float* out,int f,int i){std::copy_n(points[ids[3*f+i]].n,3,out);};
    api.m_getTexCoord=[](C,float* out,int f,int i){std::copy_n(points[ids[3*f+i]].uv,2,out);};
    api.m_setTSpaceBasic=[](C,const float* t,float sign,int f,int i){
        auto& all=distinct[ids[3*f+i]];
        for(auto& a:all) if (a[3]==sign && std::abs(a[0]-t[0])<.00002 && std::abs(a[1]-t[1])<.00002 && std::abs(a[2]-t[2])<.00002)return;
        all.push_back({t[0],t[1],t[2],sign});
    };
    SMikkTSpaceContext ctx{&api,nullptr,1};
    if(!genTangSpaceDefault(&ctx)) return 3;
    int count=0;
    for (const auto& [id,frames]:distinct)
    {
        count+=int(frames.size());
        if (frames.size()>1) printf("%d %zu\n",id,frames.size());
    }
    printf("count %d\n",count);
}
