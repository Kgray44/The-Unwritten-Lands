#include "FieldSighting.h"
#include "FieldCamera.h"
#include "FieldSubject.h"
#include "../Wildlife/LivingWilds.h"
#include "../Wildlife/WildEcology.h"
#include "Engine/World.h"

bool FFieldSighting::Valid() const
{
    // Old catalogue ordinals are append-only. Never identify an animal across
    // habitat versions, even if the two 32-bit member keys happen to match.
    return Habitat!=0 && Kind<Wilds::Count;
}

FString FFieldSighting::Species() const
{
    if (!Valid()) return {};
    return FString(UTF8_TO_TCHAR(Wilds::Catalogue[Kind].Name));
}

bool FFieldSighting::Individual() const
{
    return Valid() && Habitat==Wilds::HabitatVersion &&
        Wilds::Catalogue[Kind].Simulation==Wilds::Tier::Individual;
}

bool FFieldPrint::SameIndividual(const FFieldPrint& Other) const
{
    // Both records must come from OnFieldPrint or ReadDetails. This is
    // a catalogue match, never a world lookup, unlock or proof of uniqueness.
    return World.IsValid() && World==Other.World && Sighting.IsSet() && Other.Sighting.IsSet() &&
        Sighting->Individual() && Other.Sighting->Individual() &&
        Sighting->Kind==Other.Sighting->Kind && Sighting->Member==Other.Sighting->Member;
}

void UFieldCamera::RecordSighting()
{
#if WITH_EDITOR
    if (Study) return; // A multi-frame exposure has no single subject instant.
#endif
    if (!TrackedWorld.IsValid() || TrackedWorld!=Draft.World || TrackedSpecies.IsNone() ||
        ManualFocus || FocusHold.IsValid() || Draft.Pixels.X<=0 || Draft.Pixels.Y<=0) return;
    const auto* Wild=GetWorld()->GetSubsystem<UWildlifeWorld>();
    if (!Wild || TrackWindow.Waiting || !TrackWindow.SamePresentation(Wild->PresentationFor(TrackedWorld))) return;
    const FWildSubject* Match=nullptr;
    for (const auto& Seen : Wild->Subjects())
    {
        if (Seen.World!=TrackedWorld || Seen.Id!=TrackedId || Seen.Species!=TrackedSpecies) continue;
        if (Match) return; // Two presented members have the same key.
        Match=&Seen;
    }
    if (!Match) return;
    const FVector Offset=Match->Center-Draft.Position;
    const FVector P=Draft.Rotation.Quaternion().UnrotateVector(Offset);
    const double Aspect=double(Draft.Pixels.X)/Draft.Pixels.Y;
    const auto Point=FieldKit::SubjectRay::Project(P.X,P.Y,P.Z,Match->RadiusCm,Draft.Lens.Mm,Aspect,true);
    if (Point.Depth<=0.) return;
    // Check the final print rectangle as well as the tracking gate.
    const double HalfWidth=P.X*FMath::Tan(FMath::DegreesToRadians(double(Draft.HorizontalFov)*.5));
    if (!(FMath::Abs(P.Y)<HalfWidth && FMath::Abs(P.Z)*Aspect<HalfWidth)) return;

    // The current visible subject must still be the nearest on its own ray.
    // Wilds owns the visibility trace and presentation set.
    FWildSubject Visible{};
    if (!Wild->Observe(Draft.Position,Offset,Visible) || Visible.World!=TrackedWorld ||
        Visible.Id!=TrackedId || Visible.Species!=TrackedSpecies) return;
    const FString Label=TrackedSpecies.ToString();
    for (uint8 I=0; I<Wilds::Count; ++I)
        if (Label.Equals(UTF8_TO_TCHAR(Wilds::Catalogue[I].Name),ESearchCase::IgnoreCase))
        {
            Draft.Sighting=FFieldSighting{Wilds::HabitatVersion,TrackedId,I};
            return;
        }
}
