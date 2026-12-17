#pragma once
// Test stand-ins only. Array checks and maps make this a correctness and
// operation-count harness, not a benchmark of Unreal containers or rendering.
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#define CHANNEL_DECLARATIONS
#include "ChannelWork.inl"
#undef CHANNEL_DECLARATIONS

using int32=std::int32_t;
enum class EAllowShrinking { No };

template<class T>
struct TArray : std::vector<T>
{
    int Num() const { return int(this->size()); }
    T* GetData() { return this->data(); }
    T& operator[](int I) { return this->at(I); }
    const T& operator[](int I) const { return this->at(I); }
    int Add(const T& Item) { this->push_back(Item); return Num()-1; }
    void Append(std::initializer_list<T> Items) { this->insert(this->end(),Items); }
    void Reserve(int Count) { this->reserve(Count); }
    void SetNum(int Count,EAllowShrinking) { assert(Count<=Num()); this->resize(Count); }
    void SetNumUninitialized(int Count)
    {
        if constexpr (std::is_same_v<T,int32>) this->assign(Count,-7777777);
        else this->resize(Count);
    }
    void Init(const T& Item,int Count) { this->assign(Count,Item); }
    template<class... Args> int Emplace(Args&&... A)
    {
        this->emplace_back(std::forward<Args>(A)...);
        return Num()-1;
    }
};

struct FIntPoint
{
    int X,Y;
    FIntPoint operator+(FIntPoint B) const {return {X+B.X,Y+B.Y};}
    FIntPoint operator*(int S) const {return {X*S,Y*S};}
    bool operator==(const FIntPoint&) const = default;
};

struct Hash
{
    std::size_t operator()(const FIntPoint& P) const
    {
        return std::uint32_t(P.X)*0x9e3779b9u ^ std::uint32_t(P.Y)*0x27d4eb2du;
    }
    std::size_t operator()(int I) const {return std::uint32_t(I);}
};

template<class K,class V>
struct TMap
{
    std::unordered_map<K,V,Hash> Values;
    int Finds=0,Checked=0;
    const V* Find(K Key)
    {
        ++Finds;
        auto It=Values.find(Key);
        return It==Values.end() ? nullptr : &It->second;
    }
    V& FindOrAdd(K Key,V Value) { return Values.try_emplace(Key,Value).first->second; }
    V FindChecked(K Key) { ++Checked; return Values.at(Key); }
    bool Contains(K Key) const { return Values.contains(Key); }
    void Add(K Key,V Value) { assert(Values.emplace(Key,Value).second); }
};

struct FVector
{
    double X,Y,Z;
    static const FVector ZeroVector,ForwardVector,RightVector,UpVector;
    FVector operator+(FVector B) const {return {X+B.X,Y+B.Y,Z+B.Z};}
    FVector operator-(FVector B) const {return {X-B.X,Y-B.Y,Z-B.Z};}
    FVector operator/(double S) const {return {X/S,Y/S,Z/S};}
    FVector operator^(FVector B) const {return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    FVector& operator+=(FVector B) {return *this=*this+B;}
    bool ContainsNaN() const {return !std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Z);}
    bool Normalize()
    {
        const double Size=X*X+Y*Y+Z*Z;
        if (Size<1.e-8) return false;
        *this=*this/std::sqrt(Size);
        return true;
    }
    FVector GetSafeNormal() const {auto V=*this; return V.Normalize() ? V : ZeroVector;}
};
inline const FVector FVector::ZeroVector{}, FVector::ForwardVector{1.,0.,0.},
    FVector::RightVector{0.,1.,0.}, FVector::UpVector{0.,0.,1.};

struct FVector2D
{
    double X,Y;
    FVector2D(double A=0.,double B=0.) : X(A),Y(B) {}
    explicit FVector2D(const FVector& P) : X(P.X),Y(P.Y) {}
    static const FVector2D ZeroVector;
    FVector2D operator+(FVector2D B) const {return {X+B.X,Y+B.Y};}
    FVector2D operator*(double S) const {return {X*S,Y*S};}
    FVector2D operator/(double S) const {return {X/S,Y/S};}
    bool ContainsNaN() const {return !std::isfinite(X) || !std::isfinite(Y);}
};
inline const FVector2D FVector2D::ZeroVector{};
struct FLinearColor
{
    float R,G,B,A;
    FLinearColor operator+(FLinearColor V) const {return {R+V.R,G+V.G,B+V.B,A+V.A};}
    FLinearColor operator*(float S) const {return {R*S,G*S,B*S,A*S};}
};
struct FVector4f {float X,Y,Z,W;};
struct FProcMeshTangent { FVector X; bool Flip; };
struct Bounds
{
    double MinX=1.e30,MinY=1.e30,MaxX=-1.e30,MaxY=-1.e30;
    void operator+=(FVector2D P)
    {
        MinX=std::min(MinX,P.X); MinY=std::min(MinY,P.Y);
        MaxX=std::max(MaxX,P.X); MaxY=std::max(MaxY,P.Y);
    }
    Bounds ExpandBy(double R) const {return {MinX-R,MinY-R,MaxX+R,MaxY+R};}
    bool IsInside(FVector2D P) const {return P.X>MinX && P.X<MaxX && P.Y>MinY && P.Y<MaxY;}
};
struct FMath
{
    static double Max(double A,double B) {return std::max(A,B);}
    static double Min(double A,double B) {return std::min(A,B);}
    static int FloorToInt(double V) {return int(std::floor(V));}
    static bool IsFinite(float V) {return std::isfinite(V);}
};
enum Mode { NM_Standalone, NM_Client };
struct Context
{
    bool Nodes=true,Flow=true,Game=true,Custom=false;
    Mode Net=NM_Standalone;
    bool IsGameWorld() const { return Game; }
    std::string_view GetPathName() const
    {
        return Custom ? "Custom" : "/Game/UnwrittenLands/Environment/M_CreekWake.M_CreekWake";
    }
};
inline Context Options;
struct FCommandLine {static const Context& Get() {return Options;}};
struct FParse
{
    static bool Param(const Context& C,std::string_view Name)
    {
        assert(Name=="ChannelNodes" || Name=="ChannelFlow");
        return Name=="ChannelNodes" ? C.Nodes : C.Flow;
    }
};

struct Product
{
    TArray<FVector> Bed,Normals,ChannelPath,Positions,FlowNormals;
    TArray<int32> BedIndices,Faces;
    TArray<FVector2D> UV,Banks,UV0;
    TArray<FLinearColor> Colours,Tint;
    TArray<FProcMeshTangent> Tangents,FlowTangents;
    TMap<FIntPoint,FVector4f> CreekNodes;
    TMap<FIntPoint,float> MouthDepth;
    Bounds CreekBounds;
    bool Grass=true;
    double GrassCover=1.;
    TArray<double> BankSegments;
    int Finds=0,Inserts=0,StitchLookups=0,ReverseCount=0;
    const Context* CreekMaterial=&Options;
    const Context* GetWorld() const {return &Options;}
    Mode GetNetMode() const {return Options.Net;}
    void IndexBank(FVector2D A,FVector2D B,double R) { BankSegments.Append({A.X,A.Y,B.X,B.Y,R}); }

#define TEXT(x) x
#define MoveTemp(x) std::move(x)
#define UE_LOG(...) ((void)0)
#define UE_BUILD_DEVELOPMENT 1
#include "ChannelWork.inl"
#undef UE_BUILD_DEVELOPMENT
#undef UE_LOG
#undef MoveTemp
#undef TEXT
};
