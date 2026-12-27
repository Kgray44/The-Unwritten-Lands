#pragma once

// Narrow type substitutes to run the pinned Journey replay and map methods
// without UObject, rendering, actual image decoding or a world.
#include "Equipment/FieldFormat.h"
#include "Equipment/FieldMechanism.h"
#include "Equipment/FieldMeter.h"
#include <functional>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <string>
#include <optional>
#include <stdexcept>
#include <cctype>
#include <limits>
#include <utility>

using int32=int; using uint32=std::uint32_t; using uint64=std::uint64_t;
using int64=std::int64_t; using uint8=std::uint8_t; using TCHAR=char16_t;
using uint16=std::uint16_t;
template<class T> using TFunctionRef=std::function<T>;
constexpr int INDEX_NONE=-1;
#define TEXT(x) x
#define MoveTemp std::move
// Synchronous disk exercise only. Do not emulate a background game thread.
template<class T> struct TFuture {
    bool IsValid()const{return false;}
    bool IsReady()const{return false;}
    T Consume(){throw std::runtime_error("unexpected async read");}
};
enum class EAsyncExecution { ThreadPool };
template<class F> TFuture<bool> Async(EAsyncExecution,F&&){throw std::runtime_error("unexpected async write");}
template<class T> struct TOptional:std::optional<T> {
    using std::optional<T>::optional;
    bool IsSet()const{return this->has_value();}
    const T& GetValue()const{return this->value();}
    T Get(T Fallback)const{return this->value_or(Fallback);}
};
template<class T> struct TArray:std::vector<T> {
    int Num()const{return int(this->size());}
    int Add(T V){this->push_back(V);return Num()-1;}
    bool IsValidIndex(int I)const{return I>=0 && I<Num();}
    bool IsEmpty()const{return !Num();}
    T& Last(){return this->back();}
    const T& Last()const{return this->back();}
    void Reserve(int N){this->reserve(N);}
    T* GetData(){return this->data();}
    void SetNumUninitialized(unsigned N){this->resize(N);}
};
template<class K,class V> struct TMap {
    struct Pair{K Key;V Value;};
    TArray<Pair> Data;
    auto begin()const{return Data.begin();}
    auto end()const{return Data.end();}
    V* Find(K Key){for(auto& P:Data)if(P.Key==Key)return &P.Value;return nullptr;}
    const V* Find(K Key)const{for(auto& P:Data)if(P.Key==Key)return &P.Value;return nullptr;}
    bool Contains(K Key)const{return Find(Key)!=nullptr;}
    V& FindOrAdd(K Key){if(!Find(Key))Data.Add({Key,{}});return *Find(Key);}
    void Add(K Key,V Value){FindOrAdd(Key)=Value;}
    V& FindChecked(K Key){if(!Find(Key))throw std::runtime_error("bad key");return *Find(Key);}
    const V& operator[](K Key)const{return *Find(Key);}
    V& operator[](K Key){return FindChecked(Key);}
    int Num()const{return Data.Num();}
    bool IsEmpty()const{return !Num();}
    void Reserve(int N){Data.Reserve(N);}
};

namespace FMath {
template<class T> T Abs(T V){return std::abs(V);}
template<class T> T Min(T A,T B){return std::min(A,B);}
template<class T> T Max(T A,T B){return std::max(A,B);}
inline int FloorToInt32(double V){return int(std::floor(V));}
inline double Sqrt(double V){return std::sqrt(V);}
inline bool IsFinite(double V){return std::isfinite(V);}
inline bool IsNearlyEqual(float A,float B,float Tol){return std::abs(A-B)<=Tol;}
inline int RoundToInt(double V){return int(std::round(V));}
}
struct FIntPoint {int X,Y;bool operator==(const FIntPoint&)const=default;};
struct FVector {
    double X=0,Y=0,Z=0;
    static const FVector ZeroVector;
    static const FVector OneVector;
    FVector operator-(FVector B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    FVector operator+(FVector B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    FVector operator*(double F)const{return {X*F,Y*F,Z*F};}
    bool operator==(const FVector&)const=default;
    double Size()const{return std::hypot(X,Y,Z);}
    double GetAbsMax()const{return std::max({std::abs(X),std::abs(Y),std::abs(Z)});}
    bool ContainsNaN()const{return !std::isfinite(Size());}
    bool Equals(FVector V,double Eps=.0001)const{return (*this-V).GetAbsMax()<=Eps;}
    static double DistSquared(FVector A,FVector B){auto V=A-B;return V.X*V.X+V.Y*V.Y+V.Z*V.Z;}
    static double Dist(FVector A,FVector B){return (A-B).Size();}
    static double Dist2D(FVector A,FVector B){return std::hypot(A.X-B.X,A.Y-B.Y);}
    static double DistSquared2D(FVector A,FVector B){auto V=A-B;return V.X*V.X+V.Y*V.Y;}
};
inline const FVector FVector::ZeroVector{};
inline const FVector FVector::OneVector{1,1,1};
struct FVector2D {
    double X=0,Y=0;
    static const FVector2D ZeroVector;
    bool ContainsNaN()const{return !std::isfinite(X) || !std::isfinite(Y);}
};
inline const FVector2D FVector2D::ZeroVector{};
struct FRotator {
    double Yaw=0;
    FVector Vector()const{return {std::cos(Yaw*std::acos(-1.)/180.),std::sin(Yaw*std::acos(-1.)/180.),0};}
    static double ClampAxis(double V){V=std::fmod(V,360.);return V<0 ? V+360. : V;}
    bool ContainsNaN()const{return !std::isfinite(Yaw);}
};
enum class ESearchCase { CaseSensitive };
struct FString:std::string {
    using std::string::string;
    FString(std::string S):std::string(std::move(S)){}
    bool Split(const char* S,FString* A,FString* B)const{
        const auto I=find(S);if(I==npos)return false;
        *A=substr(0,I);*B=substr(I+1);return true;
    }
    bool Equals(const FString& S,ESearchCase)const{return *this==S;}
    bool StartsWith(const char* S,ESearchCase=ESearchCase::CaseSensitive)const{return starts_with(S);}
    bool EndsWith(const char* S,ESearchCase=ESearchCase::CaseSensitive)const{return ends_with(S);}
    static FString ChrN(int N,char C){return FString(N,C);}
    FString& GetCharArray(){return *this;}
    char* GetData(){return data();}
    const char* operator*()const{return c_str();}
    template<class... A> static FString Printf(const char* Format,A... Args){
        char Buffer[512];
        const int N=std::snprintf(Buffer,sizeof Buffer,Format,Args...);
        if(N<0 || N>=int(sizeof Buffer)) throw std::runtime_error("format");
        return Buffer;
    }
    int Len()const{return int(size());}
    bool IsEmpty()const{return empty();}
};
using FStringView=FString;
struct FChar {static bool IsHexDigit(TCHAR C){return C<128 && std::isxdigit(static_cast<unsigned char>(C))!=0;}};
struct FGuid {
    std::string Id;
    bool IsValid()const{return Id.size()==32 && Id.find_first_not_of('0')!=Id.npos;}
    bool operator==(const FGuid&)const=default;
};
struct FBlake3Hash {
    FString Value;
    bool IsZero()const{return Value.find_first_not_of('0')==Value.npos;}
    bool operator==(const FBlake3Hash&)const=default;
};
struct FDateTime {
    int64 Ticks;
    int64 GetTicks()const{return Ticks;}
    static FDateTime MaxValue(){return {3155378975999999999LL};}
};
struct FFieldPrint {
    FGuid PhotoId,World; FVector Position; FDateTime Utc; FRotator Rotation{};
    FieldKit::Optics Lens;
    FieldKit::PrintShape Shape=FieldKit::PrintShape::Full;
    FIntPoint Pixels{1280,720},SourcePixels{};
    float HorizontalFov=float(Lens.Degrees());
    double IntegratedSeconds=0;
    int IntegratedSamples=0;
    TOptional<FieldKit::ExposureDials> ManualLight;
    struct Subject {bool Valid()const{return false;} FString Species()const{return {};}};
    TOptional<Subject> Sighting;
    TOptional<FVector2D> Wind;
    TOptional<float> Rain;
    FString Filename;
    FBlake3Hash ImageHash;
    static FString LightLabel(const FieldKit::ExposureDials&,double);
    static FString DistanceLabel(const FieldKit::Optics&,double);
    FString JournalCaption(const FString&,const FBlake3Hash&)const;
};
namespace FieldAtlas {
struct FPin { FGuid PhotoId; FVector Position; float Bearing; FDateTime Utc; };
TOptional<FPin> Pin(const FFieldPrint&,const FString&,const FBlake3Hash&,
    const FGuid&,TFunctionRef<bool(const FVector&)>);
}

// Footing and camera inputs to the actual Journey sight checks.
struct UGenesisTerrain {};
struct FloorHit {
    const void* Actor=nullptr;
    bool Blocking=true,Terrain=true;
    bool IsValidBlockingHit()const{return Blocking;}
    const void* GetActor()const{return Actor;}
    const FloorHit* GetComponent()const{return this;}
    template<class T> bool IsA()const{return Terrain;}
};
struct ACharacter {
    struct Floor {
        FloorHit HitResult;
        bool Walkable=true;
        bool IsWalkableFloor()const{return Walkable;}
    } CurrentFloor;
    FVector Feet;
    bool Attached=false,Grounded=true;
    const ACharacter* GetCharacterMovement()const{return this;}
    bool GetAttachParentActor()const{return Attached;}
    bool IsMovingOnGround()const{return Grounded;}
    bool IsWalkable(const FloorHit&)const{return CurrentFloor.Walkable;}
    FVector GetActorFeetLocation()const{return Feet;}
};
struct TestCamera {
    FRotator Facing{270};
    bool Present=true;
    int Phase=0;
    const TestCamera* Get()const{return Present ? this : nullptr;}
    const TestCamera* operator->()const{return Get();}
    bool IsValid()const{return Present;}
    int CameraPhase()const{return Phase;}
    FRotator GetCameraRotation()const{return Facing;}
};
inline bool IsValid(const TestCamera* Item){return Item!=nullptr;}
template<class T> const T* Cast(const T* Item){return Item;}
