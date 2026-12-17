"""Print a C++20 comparison of the extracted water, horizon and shoreline loops."""
from .GroundPatch import MODULE, ROOT, between
from .StagePatch import island

PRE = r"""
#include "CoastLandform.h"
#include "ShoreGrid.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <type_traits>
#include <vector>

#ifdef NDEBUG
#error Compile this comparison with assertions enabled
#endif

using int32=int;
using uint32=std::uint32_t;
using uint64=std::uint64_t;
struct FVector
{
    double X,Y,Z;
    FVector operator+(FVector P) const {return {X+P.X,Y+P.Y,Z+P.Z};}
    FVector operator*(double S) const {return {X*S,Y*S,Z*S};}
};
struct FVector2D
{
    double X,Y;
    FVector2D operator+(FVector2D V) const {return {X+V.X,Y+V.Y};}
    FVector2D operator*(double S) const {return {X*S,Y*S};}
};
struct FLinearColor {float R,G,B,A;};
static_assert(sizeof(FVector)==24 && sizeof(FVector2D)==16 && sizeof(FLinearColor)==16);
namespace FMath
{
    double Min(double A,double B){return std::min(A,B);}
    double Clamp(double X,double A,double B){return std::clamp(X,A,B);}
    int RoundToInt(double X){return int(std::floor(X+.5));}
}

template<class T> struct TArray : std::vector<T>
{
    int Num() const {return int(this->size());}
    void Init(const T& X,int N) {this->assign(N,X);}
    void Empty() {std::vector<T>().swap(*this);}
    void Reserve(int N) {this->reserve(N);}
    void Append(std::initializer_list<T> X) {this->insert(this->end(),X);}
    int Add(const T& X) {this->push_back(X); return Num()-1;}
    const T& Last() const {return this->back();}
    template<class... A> void Emplace(const A&... Args) {this->emplace_back(Args...);}
    T* GetData() {return this->data();}
    uint64 GetAllocatedSize() const {return this->capacity()*sizeof(T);}
    const T& operator[](int I) const {return this->at(I);}
    T& operator[](int I) {return this->at(I);}
};
#define MoveTemp(X) std::move(X)

struct Result
{
    TArray<FVector> P,WaterP;
    TArray<FVector2D> UV,SignedUV;
    TArray<FLinearColor> Depth;
    TArray<int32> Triangles;
    uint32 Digest=0;
    int Before=0;
    struct Config {uint32 Seed; int Version;};
"""


def method(name, text, staged):
    prefix = """    void %s(const Coast::Field& Field,int V,double ShoreDetailDepth,bool Stage)
    {
    constexpr int N=256, Width=N+1, Count=Width*Width;
    const Config Recipe{Field.Seed,V};
    const double Step=Field.Radius*2./N;
    SignedUV.Reserve(Count);
    TArray<int> Normals,Tangents,Color;
""" % name
    if staged:
        prefix += "    struct { bool Stage; } Probe{Stage};\n"
        prefix += between(text, "    auto AddOffshore=", "    P.Reserve(Count);")
        prefix += between(text, "    P.Reserve(Count);", "    Color.Reserve(Count);")
    else:
        prefix += "    assert(!Stage);\n"
        prefix += between(text, "    P.Reserve(Count);", "    Color.Reserve(Count);")
    loop = between(text, "    Color.Reserve(Count);", "    for (int32 k=0;k<Count;++k)\n    {")
    snapshot = """    Before=WaterP.Num();
    assert(Depth.Num()==Before && Before==(Stage?0:Count));
"""
    # The creek receives separate UVs and never mutates the coarse positions.
    # Ground buffers, UObjects and collision work are deliberately out of scope.
    if staged:
        snapshot += """    if (Stage)
        {
""" + between(text, "        WaterP.Reserve(Count); Depth.Reserve(Count);",
              "    if (ShoreDetailDepth>0.f)")  # includes the closing brace
    detailed = between(text, "    if (ShoreDetailDepth>0.f)", "    Normals.Init(FVector::UpVector,WaterP.Num());")
    return prefix + loop + snapshot + detailed + "    }\n"


POST = r"""
};
template<class T> void Match(const TArray<T>& A,const TArray<T>& B)
{
    static_assert(std::is_trivially_copyable_v<T>);
    assert(!A.empty() && A.Num()==B.Num());
    assert(std::memcmp(A.data(),B.data(),A.size()*sizeof(T))==0);
}
int main()
{
    int Runs=0;
    long long Vertices=0,Triangles=0;
    for (const Coast::Field Field : {Coast::Field{1166u,512.,84.}, {109u,512.,84.},
        {0u,256.,10.}, {4294967295u,1024.,150.}, {57u,433.375,82.25}})
    for (int Version : {1,2,3})
    for (double Shore : {0.,5.,12.})
    {
        Result A;
        A.Control(Field,Version,Shore,false);
        for (bool Stage : {false,true})
        {
            Result B;
            B.Candidate(Field,Version,Shore,Stage);
            assert(A.Digest==B.Digest);
            Match(A.P,B.P); Match(A.WaterP,B.WaterP); Match(A.Depth,B.Depth);
            Match(A.SignedUV,B.SignedUV); Match(A.UV,B.UV); Match(A.Triangles,B.Triangles);
            if (Stage) assert(A.Before-B.Before==66049);
            if (Field.Seed==1166 && Version==3 && Shore==5.)
            {
                assert(B.WaterP.Num()==81192 && B.Triangles.Num()==161358*3);
                assert(B.Digest==0x65c76b9bu);
            }
            if (Stage) {Vertices+=B.WaterP.Num(); Triangles+=B.Triangles.Num()/3;}
            ++Runs;
        }
    }
    std::printf("PASS stage cases=%d vertices=%lld triangles=%lld delayed_bytes=%zu\n",
        Runs,Vertices,Triangles,66049*(sizeof(FVector)+sizeof(FLinearColor)));
}
"""


def generate(root=ROOT):
    source = (root / MODULE / "Island.cpp").read_text(encoding="utf-8")
    new = island(source)
    return PRE + method("Control", source, False) + method("Candidate", new, True) + POST


if __name__ == "__main__":
    print(generate())
