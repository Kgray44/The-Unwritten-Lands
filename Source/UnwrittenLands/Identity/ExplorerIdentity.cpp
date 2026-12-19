#include "ExplorerIdentity.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#if PLATFORM_WINDOWS
// Keep Win32's legacy 'near' macro out of following unity sources.
#pragma push_macro("near")
#include "Windows/WindowsHWrapper.h"
#pragma pop_macro("near")
#endif

namespace Identity
{
TConstArrayView<FOption> Options(ESlot Slot)
{
    const auto FromBytes=[](uint8 R,uint8 G,uint8 B){return FLinearColor::FromSRGBColor(FColor(R,G,B));};
    static const FOption Tones[]={
        {TEXT("Umber"),FromBytes(153,111,84)}, {TEXT("Walnut"),FromBytes(110,72,52)},
        {TEXT("Ebony"),FromBytes(78,49,39)}, {TEXT("Amber"),FromBytes(182,124,86)},
        {TEXT("Olive"),FromBytes(189,146,112)}, {TEXT("Rose"),FromBytes(216,164,143)},
        {TEXT("Ivory"),FromBytes(231,192,165)}, {TEXT("Sienna"),FromBytes(132,89,68)}};
    static const FOption Irises[]={
        {TEXT("Hazel"),{.062f,.048f,.023f}}, {TEXT("Slate blue"),FromBytes(87,122,145)},
        {TEXT("Moss"),FromBytes(94,122,80)}, {TEXT("Cocoa"),FromBytes(60,36,22)},
        {TEXT("Honey"),FromBytes(142,98,44)}, {TEXT("Mist"),FromBytes(128,146,146)},
        {TEXT("Sea glass"),FromBytes(68,97,91)}, {TEXT("Espresso"),FromBytes(43,27,19)}};
    static const FOption Locks[]={
        {TEXT("Chestnut"),{.033f,.016f,.009f}}, {TEXT("Black"),FromBytes(22,18,17)},
        {TEXT("Copper"),FromBytes(144,65,31)}, {TEXT("Wheat"),FromBytes(188,147,94)},
        {TEXT("Ash brown"),FromBytes(95,71,53)}, {TEXT("Silver"),FromBytes(172,171,161)},
        {TEXT("Auburn"),FromBytes(130,66,35)}, {TEXT("Smoke"),FromBytes(89,86,83)}};
    static const FOption Ends[]={
        {TEXT("Natural"),FLinearColor::White,.45f}, {TEXT("Trimmed"),FLinearColor::White,-1.f},
        {TEXT("Long"),FLinearColor::White,2.f},
        {TEXT("Swept tuck"),FLinearColor::White,0.f}};
    static const FOption Shapes[]={
        {TEXT("Classic")}, {TEXT("Narrow"),FLinearColor::White,.935f},
        {TEXT("Broad"),FLinearColor::White,1.075f},
        {TEXT("Kite")},{TEXT("Cairn")}};
    static const FOption Arches[]={
        {TEXT("Natural"),FLinearColor::White,.305f,.94f}, {TEXT("Fine"),FLinearColor::White,.204f,.59f},
        {TEXT("Full"),FLinearColor::White,.402f,1.f},
        {TEXT("Soft"),FLinearColor::White,.34f,.46f}};
    static const FOption Coats[]={{TEXT("Ridge tunic"),{.276f,.078f,.036f}},{TEXT("Base jacket"),{.067f,.126f,.152f}}};
    static const FOption Boots[]={
        {TEXT("Hill boots"),{.103f,.038f,.016f}},{TEXT("Base shoes"),{.144f,.054f,.023f}},{TEXT("Black leather"),FromBytes(45,41,39)}};
    static const FOption Cloaks[]={
        {TEXT("Juniper wool"),{.038f,.092f,.087f}},{TEXT("Off")},{TEXT("Madder wool"),FromBytes(143,50,32)},
        {TEXT("Indigo wool"),FromBytes(40,65,108)},{TEXT("Ochre wool"),FromBytes(172,106,43)},
        {TEXT("Heather wool"),FromBytes(105,64,92)},{TEXT("Oat wool"),FromBytes(190,167,126)}};
    static const FOption Hats[]={{TEXT("Off")},{TEXT("Ferry felt"),FromBytes(88,62,45)},{TEXT("Sounder"),FromBytes(40,62,67)},
        {TEXT("Rain felt"),FromBytes(46,66,41)},{TEXT("Reed"),FromBytes(156,99,43)}};
    static const FOption Packs[]={{TEXT("Off")},{TEXT("Trail pack")}};
    static_assert(UE_ARRAY_COUNT(Packs)==Available[TrailPack] && UE_ARRAY_COUNT(Tones)==Available[Skin] && UE_ARRAY_COUNT(Irises)==Available[Eyes] &&
        UE_ARRAY_COUNT(Locks)==Available[Hair] && UE_ARRAY_COUNT(Ends)==Available[Cut] &&
        UE_ARRAY_COUNT(Shapes)==Available[Face] && UE_ARRAY_COUNT(Coats)==Available[Coat] &&
        UE_ARRAY_COUNT(Boots)==Available[Footwear] && UE_ARRAY_COUNT(Cloaks)==Available[Mantle] &&
        UE_ARRAY_COUNT(Hats)==Available[Hat] && UE_ARRAY_COUNT(Arches)==Available[Brows]);
    switch (Slot)
    {
        case Skin: return Tones;
        case Eyes: return Irises;
        case Hair: return Locks;
        case Cut: return Ends;
        case Face: return Shapes;
        case Coat: return Coats;
        case Footwear: return Boots;
        case Mantle: return Cloaks;
        case Hat: return Hats;
        case Brows: return Arches;
        case TrailPack: return Packs;
        default: return {};
    }
}

// Bounded V1 catalogue IDs. High bits are a format tag.
uint32 FLook::Pack() const
{
    return V1::Pack(Id);
}

bool FLook::Unpack(uint32 Code, FLook& Out)
{
    return V1::Unpack(Code,Out.Id);
}

FExplorerAppearance FLook::Appearance(const FExplorerAppearance& Base) const
{
    FExplorerAppearance Result=Base;
    Result.SkinTone=Options(Skin)[Id[Skin]].Tint;
    Result.IrisColor=Options(Eyes)[Id[Eyes]].Tint;
    Result.HairColor=Options(Hair)[Id[Hair]].Tint;
    Result.TipLengthCm=Options(Cut)[Id[Cut]].Fit;
    return Result;
}

uint8 FLook::Layers() const
{
    return V1::Coverage(Id);
}

void FLook::Step(ESlot Slot, int Direction)
{
    const int N=Options(Slot).Num();
    Id[Slot]=(Id[Slot]+Direction+N)%N;
}

void FLook::Shuffle()
{
    // A fitting never advances a shared gameplay or procedural random stream.
    FRandomStream Stream(int32(FGuid::NewGuid().A));
    const auto Before=*this;
    for (int I=Skin; I<=Face; ++I) Id[I]=Stream.RandHelper(Options(ESlot(I)).Num());
    Id[Brows]=Stream.RandHelper(Options(Brows).Num());
    if (Before==*this) Step(Eyes,1);
}

void FLook::Dress(const FLook& Other)
{
    for (auto Slot:{Coat,Footwear,Mantle,Hat,TrailPack}) Id[Slot]=Other.Id[Slot];
}

FLook FLook::Preset(int Index)
{
    static const FLook Looks[]={ {}, {{2,3,1,1,2}}, {{5,2,2,2,1}}, {{4,1,5,1,0}}, {{1,4,4,2,2}}, {{6,5,3,0,1}},
        {{7,6,6,2,0}}, {{3,7,7,1,1}}, {{1,1,0,0,2}} };
    static constexpr uint8 Arches[]={0,2,1,1,2,0,2,3,3};
    static_assert(UE_ARRAY_COUNT(Arches)==UE_ARRAY_COUNT(Looks));
    const int Selected=FMath::Clamp(Index,0,int(UE_ARRAY_COUNT(Looks))-1);
    FLook Result=Looks[Selected];
    Result.Id[Brows]=Arches[Selected];
    return Result;
}

bool FProfile::NameAvailable(const FString& Name, int Except) const
{
    if (Name.IsEmpty() || Name.Len()>20 || Name!=Name.TrimStartAndEnd()) return false;
    for (TCHAR C:Name)
        if (!FChar::IsAlnum(C) && C!=' ' && C!='-' && C!='\'' && C!='_') return false;
    for (int I=0; I<Outfits.Num(); ++I)
        if (I!=Except && Outfits[I].Name.Equals(Name,ESearchCase::IgnoreCase)) return false;
    return true;
}

void FProfile::Remember(const FLook& Old)
{
    if (Active!=Old) Previous=Old;
}

FString FProfile::Encode() const
{
    FString Body=TEXT("Windward/1|")+Player.ToString(EGuidFormats::Digits)+TEXT("|")+LexToString(Active.Pack())+
        TEXT("|")+LexToString(Previous ? Previous->Pack() : 0u);
    for (const FOutfit& Item:Outfits)
        Body+=TEXT("|")+LexToString(Item.Clothes.Pack())+TEXT("|")+Item.Name;
    return Body+TEXT("|")+LexToString(FCrc::StrCrc32(*Body));
}

bool FProfile::Decode(const FString& Text, FProfile& Out)
{
    TArray<FString> Parts;
    if (Text.Len()>1024) return false;
    Text.ParseIntoArray(Parts,TEXT("|"),false);
    FProfile Next;
    if (Parts.Num()<5 || Parts.Num()>5+Capacity*2 || Parts.Num()%2==0 ||
        !Parts[0].Equals(TEXT("Windward/1"),ESearchCase::CaseSensitive) ||
        !FGuid::ParseExact(Parts[1],EGuidFormats::Digits,Next.Player) || !Next.Player.IsValid()) return false;
    auto Read=[](const FString& Value, FLook& Look)
    {
        uint32 Raw=0;
        return LexTryParseString(Raw,*Value) && FLook::Unpack(Raw,Look);
    };
    if (!Read(Parts[2],Next.Active)) return false;
    if (Parts[3]!=TEXT("0") && !Read(Parts[3],Next.Previous.Emplace())) return false;
    for (int I=4; I<Parts.Num()-1; I+=2)
    {
        FLook Item,Clothes;
        if (!Read(Parts[I],Item) || !Next.NameAvailable(Parts[I+1])) return false;
        Clothes.Dress(Item);
        if (Clothes!=Item) return false;
        Next.Outfits.Add({Parts[I+1],Clothes});
    }
    if (!Text.Equals(Next.Encode(),ESearchCase::CaseSensitive)) return false;
    Out=MoveTemp(Next);
    return true;
}

bool FProfile::Load(const FString& Path, FProfile& Out, FString& Original)
{
    auto& FS=IFileManager::Get();
    if (!FS.FileExists(*Path))
    {
        Out={};
        Out.Player=FGuid::NewGuid();
        Original.Reset();
        return true;
    }
    const int64 Bytes=FS.FileSize(*Path);
    return Bytes>0 && Bytes<=4096 && FFileHelper::LoadFileToString(Original,*Path) && Decode(Original,Out);
}

bool FProfile::Store(const FString& Path, FString& Original) const
{
    FProfile Check;
    FString Readback;
    auto& FS=IFileManager::Get();
    const FString Next=Encode();
    if (!Decode(Next,Check) || !Load(Path,Check,Readback) ||
        !Readback.Equals(Original,ESearchCase::CaseSensitive) ||
        !FS.MakeDirectory(*FPaths::GetPath(Path),true)) return false;
    const FString Temp=Path+TEXT(".")+FGuid::NewGuid().ToString()+TEXT(".tmp");
    if (!FFileHelper::SaveStringToFile(Next,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,
            &FS,FILEWRITE_NoReplaceExisting)) return false;
    // Generic Move with replacement deletes the destination before attempting
    // the rename. Keep the last good file on a failed Windows replacement.
    auto Publish=[&]{
#if PLATFORM_WINDOWS
        const FString Source=FS.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
        const FString Target=FS.ConvertToAbsolutePathForExternalAppForWrite(*Path);
        return ::MoveFileExW(*Source,*Target,MOVEFILE_WRITE_THROUGH |
            (Original.IsEmpty() ? 0 : MOVEFILE_REPLACE_EXISTING))!=0;
#else
        if (Original.IsEmpty()) return FS.Move(*Path,*Temp,false,false,false,true);
        const FString Backup=Path+TEXT(".previous");
        if (FS.Copy(*Backup,*Path,true,false)!=COPY_OK) return false;
        if (FS.Move(*Path,*Temp,true,false,false,true)) return true;
        if (!FS.FileExists(*Path)) FS.Move(*Path,*Backup,false,false,false,true);
        return false;
#endif
    };
    if (!Load(Temp,Check,Readback) || !Readback.Equals(Next,ESearchCase::CaseSensitive) || !Publish())
    {
        FS.Delete(*Temp);
        return false;
    }
    Original=Next;
    return true;
}
}
