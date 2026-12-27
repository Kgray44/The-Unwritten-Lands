#pragma once

// Narrow type substitutes to run the pinned Journey replay and map methods
// without UObject, rendering, disk IO, actual image decoding or a world.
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
using int64=std::int64_t; using uint8=std::uint8_t; using TCHAR=char;
constexpr int INDEX_NONE=-1;
#define TEXT(x) x
#define MoveTemp std::move
template<class T> struct TFuture {};
template<class T> struct TOptional:std::optional<T> {
    using std::optional<T>::optional;
    bool IsSet()const{return this->has_value();}
    const T& GetValue()const{return this->value();}
};
template<class T> struct TArray:std::vector<T> {
    int Num()const{return int(this->size());}
    int Add(T V){this->push_back(V);return Num()-1;}
    bool IsValidIndex(int I)const{return I>=0 && I<Num();}
    bool IsEmpty()const{return !Num();}
    T& Last(){return this->back();}
    const T& Last()const{return this->back();}
    void Reserve(int N){this->reserve(N);}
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
    static double Dist2D(FVector A,FVector B){return std::hypot(A.X-B.X,A.Y-B.Y);}
};
inline const FVector FVector::ZeroVector{};
inline const FVector FVector::OneVector{1,1,1};
using FVector2D=FVector;
struct FRotator {FVector Vector()const{return {1,0,0};}};
enum class ESearchCase { CaseSensitive };
struct FString:std::string {
    using std::string::string;
    FString(std::string S):std::string(std::move(S)){}
    bool Split(const char* S,FString* A,FString* B)const{
        const auto I=find(S);if(I==npos)return false;
        *A=substr(0,I);*B=substr(I+1);return true;
    }
    bool Equals(const FString& S,ESearchCase)const{return *this==S;}
    bool StartsWith(const char* S,ESearchCase)const{return starts_with(S);}
    bool EndsWith(const char* S,ESearchCase)const{return ends_with(S);}
    int Len()const{return int(size());}
    bool IsEmpty()const{return empty();}
};
using FStringView=FString;
struct FChar {static bool IsHexDigit(char C){return std::isxdigit(static_cast<unsigned char>(C))!=0;}};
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
    FGuid PhotoId,World; FVector Position; FDateTime Utc; FRotator Rotation{}; float HorizontalFov=60;
    FString JournalCaption(const FString&,const FBlake3Hash&)const{return "fixture";}
};
namespace FieldAtlas {
struct FPin { FVector Position; float Bearing; };
template<class Predicate> TOptional<FPin> Pin(const FFieldPrint& P,const FString&,const FBlake3Hash&,
    FGuid,Predicate Known){if(Known(P.Position))return FPin{P.Position,0};return {};}
}
