#pragma once
#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "ProvinceReceipt.h"

namespace WayfinderII
{
// A survey return is independent of a journey save. Keep the original
// positions of both return shortcuts even after walking beyond the photo.
struct FSurveyPoint
{
    FVector Feet=FVector::ZeroVector;
    FRotator Look=FRotator::ZeroRotator;
    bool Valid() const
    {
        return !Feet.ContainsNaN() && !Look.ContainsNaN() &&
            FMath::Abs(Feet.X)<=102400. && FMath::Abs(Feet.Y)<=102400. &&
            FMath::Abs(Feet.Z)<=100000. && Look.Roll==0. && FMath::Abs(Look.Yaw)<=180. &&
            Look.Pitch>=-72. && Look.Pitch<=78.;
    }
    void Code(FArchive& Ar)
    {
        Ar<<Feet.X<<Feet.Y<<Feet.Z<<Look.Pitch<<Look.Yaw;
    }
};

struct FSurveyPlace
{
    ProvinceReceipt World;
    uint64 Forest[2]{},Plants[2]{},Spruce=0,Model=0;
    uint32 Art=0;
    uint8 Site=0;
    FSurveyPoint Here,Home,Bank;
    bool Valid() const
    {
        return World.Valid() && Art && Forest[0] && Site<=2 &&
            (Site==0 || Forest[1]) && (Site==2 ? Spruce && Model : !Spruce && !Model) &&
            Here.Valid() && Home.Valid() && Bank.Valid();
    }
    void Code(FArchive& Ar)
    {
        Ar<<World.Seed<<World.Version<<World.ChartRevision<<World.Layout<<World.Ground;
        Ar<<Forest[0]<<Forest[1]<<Plants[0]<<Plants[1]<<Spruce<<Model<<Art<<Site;
        Here.Code(Ar);
        Home.Code(Ar);
        Bank.Code(Ar);
    }
    // Fixed-width, little-endian Windows. No object references, paths,
    // lengths or allocations from a file. Bump edition on a format change.
    static constexpr uint32 Edition=0x01564c55u;
    static constexpr int32 Size=4+28+48+4+1+120+4;

    static TOptional<FSurveyPlace> Read(const FString& Path)
    {
        TArray<uint8> Bytes;
        if (IFileManager::Get().FileSize(*Path)!=Size ||
            !FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()!=Size) return {};
        FMemoryReader Reader(Bytes,true);
        FSurveyPlace Place;
        uint32 Header=0,Checksum=0;
        Reader<<Header;
        if (Header!=Edition) return {};
        Place.Code(Reader);
        Reader<<Checksum;
        if (Reader.IsError() || Reader.Tell()!=Size || !Place.Valid() ||
            Checksum!=FCrc::MemCrc32(Bytes.GetData(),Size-4)) return {};
        return Place;
    }

    bool Save(const FString& Folder,FString& Saved) const
    {
        if (!Valid() || Folder.IsEmpty()) return false;
        TArray<uint8> Bytes;
        {
            FMemoryWriter Writer(Bytes,true);
            uint32 Header=Edition;
            Writer<<Header;
            auto Copy=*this;
            Copy.Code(Writer);
            uint32 Check=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
            Writer<<Check;
            if (Writer.IsError() || Writer.Tell()!=Size) return false;
        }
        auto& Files=IFileManager::Get();
        const FString Name=FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S"))+
            TEXT("-")+FGuid::NewGuid().ToString(EGuidFormats::Digits)+TEXT(".view");
        const FString Final=Folder/Name,Temp=Final+TEXT(".part");
        if (!Files.MakeDirectory(*Folder,true) || Files.FileExists(*Final) ||
            !FFileHelper::SaveArrayToFile(Bytes,*Temp,&Files,FILEWRITE_NoReplaceExisting)) return false;
        TArray<uint8> Verify;
        if (!FFileHelper::LoadFileToArray(Verify,*Temp) || Verify!=Bytes || !Read(Temp).IsSet() ||
            !Files.Move(*Final,*Temp,false,false,false,true)) return false;
        Saved=Name;
        return true;
    }
};
}
