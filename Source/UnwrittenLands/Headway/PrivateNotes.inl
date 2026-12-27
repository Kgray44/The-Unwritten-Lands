// Included by the Wayfinder album owner after WayfinderPrints and FWayfinderArchive.
// Use precisely the existing bounded reads and private same-directory replacement.
#include "JournalRoute.h"
#include "Engine/LocalPlayer.h"
#include "HAL/CriticalSection.h"

namespace Headway
{
namespace PrivateNotes
{
inline std::string Narrow(const FString& Value)
{
    const FTCHARToUTF8 Bytes(*Value,Value.Len());
    return std::string(Bytes.Get(),Bytes.Length());
}
inline FString Wide(const std::string& Value) { return UTF8_TO_TCHAR(Value.c_str()); }
inline std::string Guid(const FGuid& Id) { return Narrow(Id.ToString(EGuidFormats::Digits).ToLower()); }

inline Reader Local(const FWayfinderSession& User)
{
    const auto* PC=User.PC.Get();
    const auto* Preferences=User.Preferences.Get();
    const auto* Island=User.Island();
    if (!PC || !PC->IsLocalController() || PC->GetNetMode()!=NM_Standalone ||
        !User.HUD.IsValid() || User.HUD->GetOwningPlayerController()!=PC ||
        !PC->GetLocalPlayer() || !Preferences || Preferences->GetLocalPlayer()!=PC->GetLocalPlayer() ||
        !Island || !Island->Ready || Island->AuthoredRevision<=0 || User.FrontDoor || !IsValid(PC->GetCharacter())) return {};
    const auto Root=FPaths::ConvertRelativePathToFull(Preferences->Directory());
    const FTCHARToUTF8 Bytes(*Root);
    const auto Profile=Narrow(LexToString(FBlake3::HashBuffer(Bytes.Get(),Bytes.Length())).ToLower());
    // Standalone uses the local profile as observer. An online principal must
    // come from Fellowship before any shared session may enter this adapter.
    return {{Profile,Guid(Island->WorldId),Profile.substr(0,32),Island->Digest,Word(Island->AuthoredRevision)},true};
}

inline FString Path(const FWayfinderSession& User,const Scope& Owner)
{
    return User.Preferences->Directory()/TEXT("Notes-v1")/
        FString::Printf(TEXT("Curiosities_%s_%08x_%u.book"),*Wide(Owner.World),Owner.Generation,Owner.Authored);
}

inline std::optional<Book> Read(const FString& File,const Reader& Access)
{
    auto& Files=IFileManager::Get();
    if (!Access.Allows(Access.Owner) || Files.IsSymlink(*File)) return {};
    if (!Files.FileExists(*File)) return Book::Open(Access,{});
    TArray<uint8> Bytes;
    constexpr int32 Tail=sizeof(FBlake3Hash);
    if (!WayfinderPrints::Read(File,Bytes,Book::MaxBytes+Tail) || Bytes.Num()<=Tail) return {};
    const int32 Count=Bytes.Num()-Tail;
    const auto Digest=FBlake3::HashBuffer(Bytes.GetData(),Count);
    if (FMemory::Memcmp(Digest.GetBytes(),Bytes.GetData()+Count,Tail)) return {};
    return Book::Open(Access,{reinterpret_cast<const char*>(Bytes.GetData()),size_t(Count)});
}

template<class Edit>
bool Apply(FWayfinderSession& User,Book& Current,Edit&& MakeChange)
{
    const Reader Access=Local(User);
    if (!Access.Allows(Current.Owner())) return false;
    const auto File=Path(User,Access.Owner);
    return Current.Commit(Access,Current.Revision(),MakeChange,[&](Word Before,const std::string& Data){
        FSystemWideCriticalSection Guard(TEXT("UnwrittenHeadway_")+Wide(Access.Owner.World));
        if (!Guard.IsValid()) return false;
        const auto Existing=Read(File,Access);
        if (!Existing || Existing->Revision()!=Before || Existing->Pack()!=Current.Pack()) return false;
        TArray<uint8> Bytes;
        Bytes.Append(reinterpret_cast<const uint8*>(Data.data()),int32(Data.size()));
        const FBlake3Hash Hash=FBlake3::HashBuffer(Bytes.GetData(),Bytes.Num());
        Bytes.Append(Hash.GetBytes(),sizeof(FBlake3Hash));
        return WayfinderPrints::Write(File,Bytes,Before!=0);
    });
}

inline Print Reference(const FFieldPrint& Shot)
{
    return {Guid(Shot.PhotoId),Narrow(LexToString(Shot.ImageHash).ToLower()),Narrow(Shot.Filename)};
}

inline TOptional<FFieldPrint> Resolve(const FString& Folder,const Scope& Owner,const Print& Expected)
{
    if (!Expected.Valid()) return {};
    const FString Leaf=Wide(Expected.Leaf);
    FBlake3Hash Hash;
    LexFromString(Hash,*Wide(Expected.Hash));
    const auto Lens=Folder/(Leaf+TEXT(".")+LexToString(Hash)+TEXT(".lens"));
    TArray<uint8> Details;
    if (!WayfinderPrints::Read(Lens,Details,512)) return {};
    const auto Shot=FFieldPrint::ReadDetails(Leaf,Hash,Details);
    if (!Shot || Guid(Shot->World)!=Owner.World || Reference(*Shot)!=Expected) return {};
    return Shot;
}
}

bool FJournal::Deliver(FWayfinderSession& Session,const std::string& EventId,
    TFunctionRef<std::optional<Observation>(const std::string&,const Scope&)> Lookup)
{
    if (!IsInGameThread()) return false;
    const auto Access=PrivateNotes::Local(Session);
    if (!Access.Allows(Access.Owner)) return false;
    auto Pages=PrivateNotes::Read(PrivateNotes::Path(Session,Access.Owner),Access);
    return Pages && PrivateNotes::Apply(Session,*Pages,[&](Book& Next){return Next.Observe(EventId,Lookup);});
}
}
