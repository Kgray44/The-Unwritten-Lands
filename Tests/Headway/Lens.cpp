// Test-only engine substitutes. Fixed ASCII names, lower-case hashes,
// repeated-byte GUIDs, ordinary stills without a wildlife tail or weather.
#include "MediaFixture.h"
#include "Archive.h"
#include "Equipment/FieldHistogram.h"

inline const FRotator FRotator::ZeroRotator{};
inline const FIntPoint FIntPoint::ZeroValue{};
template<class T> using TArray64=TArray<T>;
struct FFieldSighting
{
    uint32 Habitat{}, Member{};
    uint8 Kind{};
    bool Valid() const { return false; }
    FString Species() const { return {}; }
};
struct FMemoryWriter : FArchive
{
    FMemoryWriter(TArray<uint8>& Dest,bool) { Output=&Dest; }
};
struct FMemoryReader : FArchive
{
    FMemoryReader(const TArray<uint8>& Data,bool) : FArchive(Data) {}
};
struct FTCHARToUTF8
{
    std::string Value;
    explicit FTCHARToUTF8(const char* Text) : Value(Text) {}
    const char* Get() const {return Value.c_str();}
    size_t Length() const {return Value.size();}
};
struct FBlake3
{
    static FBlake3Hash HashBuffer(const void* Start,size_t Count)
    {
        return {Hex(std::string(static_cast<const char*>(Start),Count))};
    }
};
static_assert(sizeof(FBlake3Hash)==BLAKE3_OUT_LEN);
static void LexFromString(FBlake3Hash& Hash,const char* Text){Hash.Value=FString(Text);}
namespace Headway::PrivateNotes
{
static std::string Guid(const FGuid& Id){return Id.Id;}
static std::string Narrow(const FString& Name){return Name;}
static FString Wide(const std::string& Name){return Name;}
}
#include "LensMethods.inl"

namespace P=Headway::PrivateNotes;
static void Write(const std::string& Path,const std::string& Data)
{
    std::ofstream File(Path,std::ios::binary);
    File<<Data;
    File.close();
    assert(!Data.empty() && File.good());
}
static void SaveLens(const FFieldPrint& Photo,const std::string& File)
{
    auto Data=Photo.PackDetails();
    auto Parsed=FFieldPrint::ReadDetails(Photo.Filename,Photo.ImageHash,Data);
    assert(Parsed && Parsed->PackDetails()==Data && Parsed->PhotoId==Photo.PhotoId && Parsed->World==Photo.World);
    Write(File,std::string(Data.begin(),Data.end()));
}
int main(int Argc,char** Argv)
{
    assert(Argc==2);
    const std::string Phase=Argv[1];
    const H::Reader Who{{std::string(64,'a'),std::string(32,'b'),std::string(32,'c'),123,1},true};
    const auto First=std::string(32,'1'), Second=std::string(32,'2');
    const std::string Leaf="ScreenShot00001.png", Latest="ScreenShot00002.png";
    const auto Hash=Hex(Bytes(Leaf));
    assert(!Bytes(Leaf).empty() && Bytes(Leaf)==Bytes(Latest));
    const std::string Question="Where does the water go?", Note="There is a shallow bend.";
    std::string Data=Bytes("ford.book");
    if (Phase=="ford")
    {
        assert(Data.empty() && !std::filesystem::exists("ford.book"));
        FFieldPrint Shot{};
        Shot.PhotoId={First};
        Shot.World={Who.Owner.World};
        Shot.Filename=Leaf;
        Shot.ImageHash={Hash};
        Shot.Utc=FDateTime(635000000000000000LL);
        Shot.Pixels={1280,720};
        Shot.HorizontalFov=float(Shot.Lens.Degrees());
        SaveLens(Shot,Leaf+"."+Hash+".lens");
        auto Replacement=Shot;
        Replacement.PhotoId={Second};
        SaveLens(Replacement,"other-id.bin");
        Replacement.Filename=Latest;
        SaveLens(Replacement,Latest+"."+Hash+".lens");
        Shot.World={std::string(32,'d')};
        SaveLens(Shot,"other-world.bin");
    }
    else
    {
        assert(Data.size()>BLAKE3_OUT_LEN);
        const auto Body=Data.substr(0,Data.size()-BLAKE3_OUT_LEN);
        assert(Digest(Body)==Data.substr(Body.size()));
        Data=Body;
    }
    auto Book=H::Book::Open(Who,Data);
    assert(Book);
    const H::Print Identity{First,Hash,Leaf};
    const auto* Page=Book->Find(First);
    if (Phase!="ford") assert(Page && Page->Original==Identity && Page->Lines.front()==Question);
    const auto Original=P::Resolve(".",Who.Owner,Page ? Page->Original : Identity);
    const auto Other=P::Resolve(".",Who.Owner,{Second,Hash,Latest});
    assert(Other && Other->PhotoId.Id==Second);
    const bool Expected=Phase=="ford" || Phase=="restart" || Phase=="restored";
    assert(Original.IsSet()==Expected);
    // Both substitutions are valid for their own identities. This catches a
    // test that would pass solely because a fabricated receipt failed to decode.
    if (Phase=="new-id") assert(P::Resolve(".",Who.Owner,{Second,Hash,Leaf}));
    if (Phase=="other-world")
    {
        auto Foreign=Who.Owner;
        Foreign.World=std::string(32,'d');
        assert(P::Resolve(".",Foreign,Identity));
    }
    if (Phase=="ford" || Phase=="restart")
    {
        const H::VerifiedPrint Selected{Who.Owner,P::Reference(*Original)};
        assert(Book->Commit(Who,Phase=="ford" ? 0u : 1u,[&](H::Book& Edit){
            if (Phase=="ford") return Edit.Ask(Selected,Question);
            return Edit.Matches(Who,First,Selected) && Edit.Add(First,Note);
        },[](H::Word,const std::string& Body){
            Write("ford.book",Body+Digest(Body));
            return true;
        }));
    }
    assert(!Book->Matches(Who,First,{Who.Owner,P::Reference(*Other)}) && !Book->Find(Second));
    Page=Book->Find(First);
    assert(Page && Page->Lines.front()==Question && Page->Original==Identity);
    if (Phase!="ford") assert(Page->Lines.size()==2 && Page->Lines.back()==Note);
    std::cout<<Phase<<" PASS lens="<<Original.IsSet()<<" second=1 lines="<<Page->Lines.size()<<'\n';
}
