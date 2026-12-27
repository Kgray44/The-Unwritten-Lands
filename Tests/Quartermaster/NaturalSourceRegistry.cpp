#include "../../Source/UnwrittenLands/Quartermaster/NaturalSourceRegistry.h"
#include <cassert>
using namespace Quartermaster;
int main(){
    NaturalSourceContext C;
    C.Guid={1,2,3,4};C.DomainWorld=70;C.Recipe={-31,std::bit_cast<std::uint32_t>(512.f),std::bit_cast<std::uint32_t>(84.f),8,2,1};
    C.AuthoredRevision=2;C.TerrainDigest=0xd184ac01;C.GeneratorRevision=3;C.Producer=9;C.GeneratorDigest=0x4ab3cd12;
    auto A=NaturalSourceKey{C,{100,200,0}};auto B=NaturalSourceKey{C,{100,200,2}};auto Z=NaturalSourceKey{C,{101,201,4}};
    std::array Keys{Z,A,B};std::array Reversed{B,Z,A};
    NaturalSourceGrant G{900,1000,6};const std::array<std::uint64_t,3> Occupied{4,20,999};
    NaturalSourceRegistry R,Order;
    using E=NaturalSourceRegistryResult;
    using L=NaturalSourceLookupStatus;
    assert(BuildNaturalSourceRegistry(C,G,Keys,Occupied,false,R)==E::Denied&&R==NaturalSourceRegistry{});
    assert(BuildNaturalSourceRegistry(C,G,Keys,Occupied,true,R)==E::Applied);
    assert(BuildNaturalSourceRegistry(C,G,Reversed,Occupied,true,Order)==E::Applied&&Order==R);
    const auto Frozen=R;
    assert(BuildNaturalSourceRegistry(C,G,Reversed,Occupied,true,R)==E::Replay&&R==Frozen);
    const auto A1=ResolveNaturalSource(R,A,true),B1=ResolveNaturalSource(R,B,true),Z1=ResolveNaturalSource(R,Z,true);
    assert(A1.Status==L::Ready&&A1.SourceId==1000&&A1.ItemId==1001);
    assert(B1.Status==L::Ready&&B1.SourceId==1002&&B1.ItemId==1003);
    assert(Z1.Status==L::Ready&&Z1.SourceId==1004&&Z1.ItemId==1005);
    assert(ReverseNaturalSource(R,C,1003,NaturalSourceIdRole::Item,true).Key==B);
    assert(ReverseNaturalSource(R,C,1002,NaturalSourceIdRole::Source,true).Key==B);
    assert(ReverseNaturalSource(R,C,1003,NaturalSourceIdRole::Source,true).Status==L::Missing);
    assert(ResolveNaturalSource(R,A,false).Status==L::Denied);
    auto Wrong=A;Wrong.Context.Guid[3]=5;assert(ResolveNaturalSource(R,Wrong,true).Status==L::Invalid);
    Wrong=A;Wrong.Context.Recipe.RadiusBits=std::bit_cast<std::uint32_t>(513.f);assert(ResolveNaturalSource(R,Wrong,true).Status==L::Invalid);
    Wrong=A;Wrong.Context.GeneratorRevision++;assert(ResolveNaturalSource(R,Wrong,true).Status==L::Invalid);
    Wrong=A;Wrong.Identity.Ordinal=1;assert(ResolveNaturalSource(R,Wrong,true).Status==L::Missing);
    Wrong=A;Wrong.Identity.Parent++;assert(ResolveNaturalSource(R,Wrong,true).Status==L::Missing);
    auto Changed=Keys;Changed[2].Identity.Ordinal=3;
    assert(BuildNaturalSourceRegistry(C,G,Changed,Occupied,true,R)==E::Conflict&&R==Frozen);
    auto Duplicate=Keys;Duplicate[2]=A;NaturalSourceRegistry Empty;
    assert(BuildNaturalSourceRegistry(C,G,Duplicate,Occupied,true,Empty)==E::Invalid&&Empty==NaturalSourceRegistry{});
    auto OtherParent=Keys;OtherParent[0].Identity.Event=200;
    assert(BuildNaturalSourceRegistry(C,G,OtherParent,Occupied,true,Empty)==E::Invalid);
    const std::array<std::uint64_t,2> Collision{999,1003};
    assert(BuildNaturalSourceRegistry(C,G,Keys,Collision,true,Empty)==E::Conflict);
    assert(BuildNaturalSourceRegistry(C,G,Keys,Collision,true,R)==E::Conflict&&R==Frozen);
    const std::array<std::uint64_t,2> DuplicateOccupied{9,9};
    assert(BuildNaturalSourceRegistry(C,G,Keys,DuplicateOccupied,true,Empty)==E::Invalid);
    assert(BuildNaturalSourceRegistry(C,{900,UINT64_MAX-2,6},Keys,Occupied,true,Empty)==E::Invalid);
    auto BadContext=C;BadContext.Guid={};assert(BuildNaturalSourceRegistry(BadContext,G,Keys,Occupied,true,Empty)==E::Invalid);
    const auto Image=EncodeNaturalSourceRegistry(R);NaturalSourceRegistry Loaded;
    assert(DecodeNaturalSourceRegistry(Image,C,G,Reversed,Occupied,true,Loaded)&&Loaded==R);
    assert(BuildNaturalSourceRegistry(C,G,Reversed,Occupied,true,Loaded)==E::Replay);
    auto Altered=Image;Altered.back()=1;
    assert(!DecodeNaturalSourceRegistry(Altered,C,G,Keys,Occupied,true,Loaded)&&Loaded==R);
    assert(!DecodeNaturalSourceRegistry(std::span<const std::uint8_t>(Image).first(Image.size()-1),C,G,Keys,Occupied,true,Loaded)&&Loaded==R);
    Wrong=A;Wrong.Context.Guid[0]=6;
    assert(!DecodeNaturalSourceRegistry(Image,Wrong.Context,G,Keys,Occupied,true,Loaded)&&Loaded==R);
    assert(!DecodeNaturalSourceRegistry(Image,C,{901,1000,6},Keys,Occupied,true,Loaded)&&Loaded==R);
    assert(!DecodeNaturalSourceRegistry(Image,C,G,Changed,Occupied,true,Loaded)&&Loaded==R);
    assert(!DecodeNaturalSourceRegistry(Image,C,G,Keys,Collision,true,Loaded)&&Loaded==R);
    assert(!DecodeNaturalSourceRegistry(Image,C,G,Keys,Occupied,false,Loaded)&&Loaded==R);
    auto OverlapKey=Keys;OverlapKey[0].Identity.Event=1003;
    assert(BuildNaturalSourceRegistry(C,G,OverlapKey,Occupied,true,Empty)==E::Invalid);
    auto Different=R;Different.Entries[1].Identity.Ordinal=3;
    assert(ValidNaturalSourceRegistry(Different)); // structurally canonical, but wrong owner roster
    const auto OtherImage=EncodeNaturalSourceRegistry(Different);
    assert(!DecodeNaturalSourceRegistry(OtherImage,C,G,Keys,Occupied,true,Loaded)&&Loaded==R);
    auto Corrupt=R;Corrupt.Entries[1].SourceId=Corrupt.Entries[0].SourceId;
    assert(!ValidNaturalSourceRegistry(Corrupt)&&ResolveNaturalSource(Corrupt,A,true).Status==L::Invalid);
    assert(EncodeNaturalSourceRegistry(Corrupt)==NaturalSourceRegistryRecord{});
    // Actual streaming order only looks up fabricated fixture keys, never allocates.
    for(const auto & K:Reversed)assert(ResolveNaturalSource(Loaded,K,true).Status==L::Ready);
}
