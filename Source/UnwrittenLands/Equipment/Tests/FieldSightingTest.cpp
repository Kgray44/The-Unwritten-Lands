#if WITH_DEV_AUTOMATION_TESTS
#include "../FieldCamera.h"
#include "../FieldAtlas.h"
#include "../FieldAccess.h"
#include "../../Wildlife/WildEcology.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FFieldSightingTest,"Unwritten.Equipment.FieldSighting",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FFieldSightingTest::RunTest(const FString&)
{
    FFieldAccess Access;
    Access.Local=Access.Installed=true;
    TestFalse(TEXT("Neutral hands allow interaction or gesture"),Access.BlocksNewInteraction());
    Access.Phase=FieldKit::Phase::Viewing;
    Access.Finder=Access.FocusLocked=true;
    TestTrue(TEXT("Recomposing blocks both"),Access.BlocksNewInteraction());
    Access.FocusLocked=false;
    Access.Reviewing=true;
    TestTrue(TEXT("Loading review blocks both"),Access.BlocksNewInteraction());
    Access.PreviewReady=true;
    TestTrue(TEXT("Visible review blocks both"),Access.BlocksNewInteraction());

    FFieldPrint Print;
    Print.PhotoId=FGuid(1,2,3,4);
    Print.World=FGuid(5,6,7,8);
    Print.Filename=TEXT("ScreenShot00001.png");
    Print.Pixels=FIntPoint(1600,1000);
    Print.HorizontalFov=float(Print.Lens.Degrees());
    Print.Utc=FDateTime(2026,12,19);
    Print.ImageHash=FBlake3::HashBuffer("fixture",7);
    const FVector Origin(5823000000.25,-6800000123.5,0.);
    Print.Position=Origin+FVector(-102400.,6399.99,594.125);
    const auto Original=Print.PackDetails();
    const auto Plain=FFieldPrint::ReadDetails(Print.Filename,Print.ImageHash,Original);
    if (!Plain || Plain->Sighting.IsSet() || Plain->PackDetails()!=Original) return false;

    Print.Sighting=FFieldSighting{Wilds::HabitatVersion,0,Wilds::Deer};
    const auto Bytes=Print.PackDetails();
    if (Bytes.Num()!=Original.Num()+13 || Bytes.Num()>512) return false;
    const auto Loaded=FFieldPrint::ReadDetails(Print.Filename,Print.ImageHash,Bytes);
    if (!Loaded || Loaded->PackDetails()!=Bytes || !Print.SameIndividual(*Loaded)) return false;
    auto Another=*Loaded;
    Another.PhotoId=FGuid(9,10,11,12);
    TestTrue(TEXT("Zero member is legitimate"),Print.SameIndividual(Another));
    Another.Sighting->Member=1;
    TestFalse(TEXT("Herd sibling"),Print.SameIndividual(Another));
    Another.Sighting->Member=0;
    Another.Sighting->Kind=Wilds::Rabbit;
    TestFalse(TEXT("Member key reused across species"),Print.SameIndividual(Another));
    Another.Sighting=Print.Sighting;
    Another.World=Another.PhotoId;
    TestFalse(TEXT("Other world"),Print.SameIndividual(Another));
    Another.World=Print.World;
    ++Another.Sighting->Habitat;
    TestFalse(TEXT("Changed habitat recipe"),Print.SameIndividual(Another));
    Another.Sighting->Kind=Wilds::Count;
    TestTrue(TEXT("Unknown species"),Another.PackDetails().IsEmpty());

    int32 Calls=0;
    auto Known=[&](const FVector& Metres)
    {
        ++Calls;
        return Metres.Equals(FVector(-1024.,63.9999,5.94125),1.e-7);
    };
    auto Pin=[&](FGuid World,const FBlake3Hash& Hash)
    {
        return FieldAtlas::SurveyedPin(*Loaded,Print.Filename,Hash,World,Origin,Known);
    };
    TestFalse(TEXT("Wrong world"),Pin(Another.PhotoId,Print.ImageHash).IsSet());
    TestFalse(TEXT("Stale leaf"),Pin(Print.World,FBlake3Hash{}).IsSet());
    TestEqual(TEXT("No survey on failure"),Calls,0);
    const auto Place=Pin(Print.World,Print.ImageHash);
    TestTrue(TEXT("Double precision world pin"),Place.IsSet() && Place->Position==Print.Position && Calls==1);
    return true;
}
#endif
