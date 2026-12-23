#include "FieldCamera.h"
#include "../Horizon.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

// Private, optional payload for a single existing Wayfinder print. There
// are no paths, variable-length fields, note contents or generator seeds.
// A restored position describes the lens only. It is never a travel target.
namespace FieldDetails
{
constexpr uint32 Magic=0x46434D31;
constexpr int32 MaxBytes=512;

// Optional, fixed-width tail inside the existing checksum. No extension
// means the original bytes. Older readers reject an unfamiliar tail.
constexpr uint32 SightingTag=0x31534346; // FCS1
constexpr int32 SightingBytes=13;

static bool TransferSighting(FArchive& Ar,FFieldPrint& P)
{
    if (!P.World.IsValid() || P.IntegratedSamples || P.IntegratedSeconds!=0.) return false;
    uint32 Tag=SightingTag;
    FFieldSighting Value=P.Sighting.Get(FFieldSighting{});
    Ar << Tag << Value.Habitat << Value.Member << Value.Kind;
    if (Ar.IsError() || Tag!=SightingTag || !Value.Valid()) return false;
    P.Sighting=Value;
    return true;
}

static bool Valid(const FFieldPrint& P)
{
    if (P.JournalCaption(P.Filename,P.ImageHash).IsEmpty() ||
        P.Utc.GetTicks()>FDateTime::MaxValue().GetTicks() ||
        P.Position.GetAbsMax()>1.e10 || P.Rotation.ContainsNaN() ||
        uint8(P.DetailAtShutter)>uint8(EFieldReadiness::Ready)) return false;
    const bool Weather=P.ServerSeconds.IsSet();
    if (Weather!=P.Wind.IsSet() || Weather!=P.Rain.IsSet()) return false;
    if (Weather && (!FMath::IsFinite(*P.ServerSeconds) || *P.ServerSeconds<0. ||
        !FMath::IsFinite(*P.Rain) || *P.Rain<0.f || *P.Rain>1.f || P.Wind->ContainsNaN())) return false;
    if (P.IntegratedSamples==0) return P.IntegratedSeconds==0.;
    return P.IntegratedSamples>=2 && P.IntegratedSamples<=241 &&
        P.IntegratedSeconds>0. && P.IntegratedSeconds<=30.;
}

static bool Transfer(FArchive& Ar,FFieldPrint& P)
{
    // Ordinary shots retain the original layout byte for byte.
    uint32 Tag=Magic,Version=P.ManualLight.IsSet() ? FFieldPrint::ManualVersion : FFieldPrint::Version;
    if (P.Shape!=FieldKit::PrintShape::Full) Version=FFieldPrint::FormatVersion;
    Ar << Tag << Version;
    if (Ar.IsError() || Tag!=Magic ||
        (Version!=FFieldPrint::Version && Version!=FFieldPrint::ManualVersion && Version!=FFieldPrint::FormatVersion)) return false;
    // Numeric album names are ASCII. Do not deserialize untrusted strings.
    const FTCHARToUTF8 Leaf(*P.Filename);
    const auto Expected=FBlake3::HashBuffer(Leaf.Get(),Leaf.Length());
    auto Name=Expected;
    int64 Ticks=P.Utc.GetTicks();
    uint8 Ready=uint8(P.DetailAtShutter);
    Ar << Name << P.ImageHash << P.PhotoId << Ticks << P.World << Ready;
    if (Ar.IsError() || Name!=Expected || Ticks<=0 || Ticks>FDateTime::MaxValue().GetTicks()) return false;
    P.Utc=FDateTime(Ticks);
    P.DetailAtShutter=EFieldReadiness(Ready);
    Ar << P.Position.X << P.Position.Y << P.Position.Z;
    Ar << P.Rotation.Pitch << P.Rotation.Yaw << P.Rotation.Roll;
    auto& Lens=P.Lens;
    double Width=FieldKit::Optics::SensorMm;
    Ar << Width << Lens.Mm << Lens.FStop << Lens.FocusCm << Lens.Bias << Lens.Kelvin;
    Ar << P.HorizontalFov << P.Pixels.X << P.Pixels.Y << P.IntegratedSeconds << P.IntegratedSamples;
    uint8 Weather=P.ServerSeconds.IsSet() ? 1 : 0;
    Ar << Weather;
    if (Ar.IsError() || Weather>1 || Width!=FieldKit::Optics::SensorMm) return false;
    if (Weather)
    {
        double Time=P.ServerSeconds.Get(0.);
        float Rain=P.Rain.Get(0.f);
        FVector2D Wind=P.Wind.Get(FVector2D::ZeroVector);
        Ar << Time << Rain << Wind.X << Wind.Y;
        P.ServerSeconds=Time;
        P.Rain=Rain;
        P.Wind=Wind;
    }
    uint8 WithDials=P.ManualLight.IsSet() ? 1 : 0;
    if (Version==FFieldPrint::FormatVersion)
    {
        uint8 Shape=uint8(P.Shape);
        Ar << Shape << P.SourcePixels.X << P.SourcePixels.Y << WithDials;
        if (Ar.IsError() || Shape==0 || Shape>uint8(FieldKit::PrintShape::Wide) || WithDials>1) return false;
        P.Shape=FieldKit::PrintShape(Shape);
    }
    if (Version==FFieldPrint::ManualVersion || (Version==FFieldPrint::FormatVersion && WithDials))
    {
        uint16 Rate=0,Gain=0;
        if (Ar.IsSaving())
        {
            Rate=uint16(P.ManualLight->Hz);
            Gain=uint16(P.ManualLight->ISO);
        }
        Ar << Rate << Gain;
        if (Ar.IsError()) return false;
        P.ManualLight=FieldKit::ExposureDials{int(Rate),int(Gain)};
    }
    return !Ar.IsError();
}
}

TArray<uint8> FFieldPrint::PackDetails() const
{
    if (!FieldDetails::Valid(*this)) return {};
    auto Copy=*this;
    TArray<uint8> Bytes;
    FMemoryWriter Writer(Bytes,true);
    if (!FieldDetails::Transfer(Writer,Copy)) return {};
    if (Copy.Sighting.IsSet() && !FieldDetails::TransferSighting(Writer,Copy)) return {};
    auto Check=FBlake3::HashBuffer(Bytes.GetData(),Bytes.Num());
    Writer << Check;
    if (Writer.IsError() || Bytes.Num()>FieldDetails::MaxBytes) return {};
    return Bytes;
}

TOptional<FFieldPrint> FFieldPrint::ReadDetails(const FString& Selected,const FBlake3Hash& SelectedHash,
                                               const TArray<uint8>& Bytes)
{
    if (Bytes.Num()<128 || Bytes.Num()>FieldDetails::MaxBytes || Selected.Len()>26 ||
        SelectedHash.IsZero()) return {};
    const int32 End=Bytes.Num()-sizeof(FBlake3Hash);
    const auto Expected=FBlake3::HashBuffer(Bytes.GetData(),End);
    FMemoryReader Reader(Bytes,true);
    FFieldPrint P;
    P.Filename=Selected;
    if (!FieldDetails::Transfer(Reader,P) || P.ImageHash!=SelectedHash) return {};
    if (Reader.Tell()!=End && (End-Reader.Tell()!=FieldDetails::SightingBytes ||
        !FieldDetails::TransferSighting(Reader,P) || Reader.Tell()!=End)) return {};
    FBlake3Hash Check;
    Reader << Check;
    if (Reader.IsError() || !Reader.AtEnd() || Check!=Expected || !FieldDetails::Valid(P)) return {};
    return P;
}

TOptional<FFieldPrint> UFieldCamera::MatchPrint(const FString& Selected,const FBlake3Hash& Hash) const
{
    const auto* PC=Driver.Get();
    if (!PC || !PC->IsLocalController() || PC->GetPawn()!=GetOwner() || Hash.IsZero()) return {};
    for (int32 I=RecentPrints.Num()-1;I>=0;--I)
    {
        const auto& Print=RecentPrints[I];
        if (Print.Filename==Selected && Print.ImageHash==Hash) return Print;
    }
    return {};
}
