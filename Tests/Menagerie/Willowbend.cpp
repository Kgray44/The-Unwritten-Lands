// Optional cross-branch test only. Uses the Continuum owner's tagged Waymark
// fixture and generation codec. No live save, actor or shared writer edits.
#include "MillFixture.h"
#include "Continuum/Fixture.h"
#include <string_view>

namespace
{
using namespace Fixture;

// Represent the proposed optional byte array in a *synthetic* tagged Waymark.
// Keep the existing HomeData and all other tags untouched.
Buffer WithResidents(Bytes Tag,const Menagerie::Record& Record)
{
    Writer W;
    W.Add(Tag.first(Tag.size()-13));
    Name(W,"MenagerieData"); Name(W,"ArrayProperty"); W.Put(1,4);
    Name(W,"ByteProperty"); W.Put(0,4);
    W.Put(Record.size()+4,4); W.Put(0,1); W.Put(Record.size(),4);
    W.Add(Record); W.Add(Tag.last(13));
    return W.Data;
}

bool ResidentsFrom(Bytes Image,const Identity& Land,Menagerie::Residents& Out)
{
    // Only the zero custom-version synthetic() test header is admitted.
    Reader R{Image};
    R.Take(26);
    if (Text(R)!="fixture" || R.U32()!=3 || R.U32()!=0 ||
        Text(R)!="/Script/UnwrittenLands.Waymark" || R.Get(1)!=0) return false;
    Tags T;
    if (!Fields(R,T) || R.U32()!=0 || !R.End()) return false;
    Reader B{T["MenagerieData"]};
    if (B.U32()!=B.Left.size() || !B.Good) return false;
    return Menagerie::Decode(B.Left,{Land.World,Land.Terrain,Site.Site,MillFixture::Mill.Site},Out);
}

struct Host
{
    Result ReadMark(Bytes Data,Mark& Out) const
    {
        if (auto Status=Fixture::ReadMark(Data,Out); Status!=Result::Ready) return Status;
        Menagerie::Residents Copy;
        return ResidentsFrom(Data,Out.Land,Copy) ? Result::Ready : Result::Damaged;
    }
    Result ValidateCamp(Bytes Data,const Repair&,std::span<const Piece>) const
    {
        return Data.empty() ? Result::Ready : Result::MissingContent;
    }
};

void Combined(const Buffer& Legacy,bool Write,const char* File)
{
    Mark Original;
    REQUIRE(Fixture::ReadMark(Legacy,Original)==Result::Ready && Original.Homes.empty());
    auto& Land=Original.Land;
    MillFixture::Yard Y;
    if (Write)
    {
        MillFixture::Evening(Y);
        Menagerie::Record Record{};
        REQUIRE(Menagerie::Encode(Y.Memory,Record));
        Mark Before,After;
        REQUIRE(Fixture::ReadMark(BuildMark(Legacy,Site,Fit,false),Before)==Result::Ready);
        Generation G{2,WithResidents(BuildMark(Legacy,Site,Fit,true),Record),{},{}};
        REQUIRE(Host{}.ReadMark(G.Waymark,After)==Result::Ready);
        REQUIRE(StageRepair(Prepared(),Site,Fit,Before,After,{true,true,true,true},true,1004,4,G.Mill)==Result::Ready);
        Buffer Image;
        REQUIRE(Seal(G,Land,Site,Host{},Image)==Result::Ready);
        // Even a well-formed outer save must reject duplicate member IDs.
        std::copy_n(Record.begin()+36,4,Record.begin()+36+407);
        G.Waymark=WithResidents(BuildMark(Legacy,Site,Fit,true),Record);
        Buffer Rejected;
        REQUIRE(Seal(G,Land,Site,Host{},Rejected)==Result::Damaged && Rejected.empty());
        std::ofstream Saved(File,std::ios::binary);
        REQUIRE(Saved.write(reinterpret_cast<const char*>(Image.data()),Image.size()).flush());
        std::printf("PASS Continuum sealed %zu bytes, duplicate member rejected\n",Image.size());
        return;
    }
    Buffer Image=ReadFile(File);
    Generation G;
    REQUIRE(Open(Image,2,Land,Site,Host{},G)==Result::Ready);
    const Reply ResultForGuest=Rejoin(G.Mill,Site,Fit,true);
    REQUIRE(ResultForGuest.Status==Result::Replay && ResultForGuest.PieceId==Fit.PieceId &&
            ResultForGuest.Remaining==2 && ResultForGuest.Item==100);
    REQUIRE(ResidentsFrom(G.Waymark,Land,Y.Memory));
    const auto Good=G;
    Image[Image.size()-30]^=1;
    REQUIRE(Open(Image,2,Land,Site,Host{},G)==Result::Damaged && G==Good);
    MillFixture::Morning(Y);
    std::puts("PASS Continuum cold return, site 500, beam 43, stock 2, two residents, damaged image held");
}
}

int main(int Argc,char** Argv)
{
    REQUIRE(Argc==4);
    const auto Mode=std::string_view(Argv[1]);
    REQUIRE(Mode=="evening" || Mode=="morning");
    Combined(Fixture::ReadFile(Argv[3]),Mode=="evening",Argv[2]);
}
