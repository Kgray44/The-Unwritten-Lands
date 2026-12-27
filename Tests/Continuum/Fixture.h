#pragma once
#include "Continuum/Generation.h"
#include "Quartermaster/PracticeResume.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>

#define REQUIRE(X) do { if (!(X)) { std::fprintf(stderr,"%s:%d failed %s\n",__FILE__,__LINE__,#X); std::exit(1); } } while(false)

namespace Fixture
{
using namespace Continuum;

// Restricted UE 5.9 tagged-property fixture reader for a dry legacy Windward
// copy only. Runtime always uses Core's deserializer. No UObject construction,
// player directory discovery, seed logging or writing back a real slot.
inline std::string Text(Reader& R)
{
    Word N=R.U32();
    if (!N || N>256) { R.Good=false; return {}; }
    auto V=R.Take(N);
    if (V.empty() || V.back()) { R.Good=false; return {}; }
    return std::string(V.begin(),V.end()-1);
}

using Tags=std::map<std::string,Bytes>;
inline bool Fields(Reader& R,Tags& Table)
{
    while (R.Good && !R.Left.empty())
    {
        const auto Name=Text(R);
        if (Name=="None") return R.Good;
        unsigned Types=1;
        for (unsigned I=0; I<Types; ++I)
        {
            if (Text(R).empty()) return false;
            auto Children=R.U32();
            if (Children>8 || Types+Children>12) return false;
            Types+=Children;
        }
        Word N=R.U32();
        if (R.Get(1)&~Key(8)) return false;
        if (!Table.emplace(Name,R.Take(N)).second) return false;
    }
    return false;
}

struct TaggedMark
{
    struct { Word A,B,C,D; } WorldId{};
    struct
    {
        std::int32_t Seed=31,Version=1,ForestVersion=0,BankEdition=0;
        float Radius=512,Relief=84;
    } Recipe;
    Word TerrainDigest=0;
    std::int32_t Schema=0,AuthoredRevision=0;
    Buffer HomeData;
};

inline Result ReadMark(Bytes File,Mark& Out)
{
    Reader In{File};
    if (File.size()>MaxBytes || In.U32()!=0x53415647) return Result::Damaged;
    if (In.U32()!=3) return Result::Future;
    In.Take(18);
    if (Text(In).empty() || In.U32()!=3) return Result::Damaged;
    const auto Versions=In.U32();
    if (Versions>1024) return Result::Damaged;
    In.Take(20*Versions);
    if (Text(In)!="/Script/UnwrittenLands.Waymark" || In.Get(1)!=0) return Result::Damaged;
    Tags T,Recipe;
    if (!Fields(In,T) || In.U32()!=0 || !In.End()) return Result::Damaged;
    Reader Nested{T["Recipe"]},Id{T["WorldId"]},Region{T["Region"]};
    if (!Fields(Nested,Recipe) || !Nested.End()) return Result::Damaged;
    TaggedMark M;
    M.WorldId={Id.U32(),Id.U32(),Id.U32(),Id.U32()};
    const auto Map=Text(Region);
    if (!Id.End() || !Region.End()) return Result::Damaged;
    bool Valid=true;
    auto Field=[&](Tags& Values,const char* Name,Word Default=0) -> Word
    {
        if (!Values.contains(Name)) return Default;
        Reader R{Values.at(Name)};
        auto Value=R.U32();
        Valid &= R.End();
        return Value;
    };
    M.Schema=std::bit_cast<std::int32_t>(Field(T,"Schema"));
    M.AuthoredRevision=std::bit_cast<std::int32_t>(Field(T,"AuthoredRevision"));
    M.TerrainDigest=Field(T,"TerrainDigest");
    M.Recipe.Seed=std::bit_cast<std::int32_t>(Field(Recipe,"Seed",31));
    M.Recipe.Version=std::bit_cast<std::int32_t>(Field(Recipe,"Version",1));
    M.Recipe.ForestVersion=std::bit_cast<std::int32_t>(Field(Recipe,"ForestVersion"));
    M.Recipe.BankEdition=std::bit_cast<std::int32_t>(Field(Recipe,"BankEdition"));
    M.Recipe.Radius=std::bit_cast<float>(Field(Recipe,"Radius",std::bit_cast<Word>(512.f)));
    M.Recipe.Relief=std::bit_cast<float>(Field(Recipe,"Relief",std::bit_cast<Word>(84.f)));
    if (!Valid) return Result::Damaged;
    if (T.contains("HomeData"))
    {
        Reader H{T["HomeData"]};
        if (H.U32()!=H.Left.size() || !H.Good || H.Left.size()>8192) return Result::Damaged;
        M.HomeData.assign(H.Left.begin(),H.Left.end());
    }
    Out=Project(M,Map);
    return CheckLand(Out.Land,Out.Land);
}

inline void Name(Writer& W,const std::string& S)
{
    W.Put(S.size()+1,4);
    W.Data.insert(W.Data.end(),S.begin(),S.end());
    W.Put(0,1);
}

// Append HomeSave v1 to a derived private image, preserving the opaque reel,
// player and terrain fields. Fixture poses match HomeRules::Attach at turn 0.
inline Buffer BuildMark(Bytes Legacy,const Bay& B,const Intent& A,bool Fixed)
{
    const Guid Builder{73};
    const Piece Base{B.Masonry,Builder,{}, {0,0,500},6};
    const Piece L{B.Left,Builder,B.Masonry,{171,171,500},15};
    const Piece R{B.Right,Builder,B.Masonry,{171,-171,500},15,18,3};
    const Piece Tent{{44},Builder,{}, {1300,0,500},2};
    const Piece Fire{{45},Builder,{}, {1700,0,500},1,0,0,1};
    const Piece Beam{A.PieceId,A.Builder,B.Masonry,{171,0,760},16};
    Mark M;
    REQUIRE(ReadMark(Legacy,M)==Result::Ready && M.Homes.empty());
    Writer H;
    H.Put(0x01014d48,4); H.Id(M.Land.World); H.Put(Fixed ? 6 : 5,1);
    for (const auto& P : {Base,L,R,Tent,Fire,Beam})
    {
        if (!Fixed && P.Id==Beam.Id) continue;
        H.Id(P.Id); H.Id(P.Builder); H.Id(P.Base);
        for (double X : P.At) H.Put(std::bit_cast<Key>(X));
        for (Byte V : {P.Kind,P.Turn,P.Socket,P.Active,P.Finish}) H.Put(V,1);
    }
    H.Put(Checksum(H.Data),4);
    Writer W;
    W.Add(Legacy.first(Legacy.size()-13)); // final None and terminator
    Name(W,"HomeData"); Name(W,"ArrayProperty"); W.Put(1,4);
    Name(W,"ByteProperty"); W.Put(0,4);
    W.Put(H.Data.size()+4,4); W.Put(0,1); W.Put(H.Data.size(),4); W.Add(H.Data);
    W.Add(Legacy.last(13));
    return W.Data;
}

constexpr Bay Site{91,4,500,6,501,11,12,14,15,90,7,8,70,3,{40},{41},{42},0,1};
constexpr Intent Fit{780,4,8,100,1003,8,{43},{74}};

inline Repair Prepared()
{
    using Kind=QM::HistoryKind;
    Repair R;
    R.Site=Site;
    R.Source={91,1000,95,69,1,14,1020,7,Kind::Gathered};
    R.Source.Facts={QM::KnownMass,14000};
    R.Shaped={91,1001,100,70,2,14,0,7,Kind::Crafted,1};
    R.Shaped.Parents[0]={95,1000};
    R.Shaped.Facts={QM::KnownMass|QM::KnownLength,12000,3240};
    R.Shaped.Context=620;
    R.Offcut=R.Shaped; R.Offcut.History=1002; R.Offcut.Item=103;
    R.Offcut.Facts={QM::KnownMass,1800};
    R.LossGrams=200;
    R.Delivered={91,1003,100,70,3,14,0,7,Kind::Transferred,1};
    R.Delivered.Parents[0]={100,1001};
    R.Delivered.Context=779;
    R.Stock={91,90,8,70,3};
    R.Stock.Members[0]={{100,1003}};
    R.Stock.Members[1]={{101,1010}};
    R.Stock.Members[2]={{102,1020}};
    R.Installed={91,501,4};
    return R;
}

inline Buffer ReadFile(const std::filesystem::path& File)
{
    REQUIRE(std::filesystem::file_size(File)<=MaxBytes);
    std::ifstream In(File,std::ios::binary);
    REQUIRE(In);
    return {std::istreambuf_iterator<char>(In),{}};
}
}
