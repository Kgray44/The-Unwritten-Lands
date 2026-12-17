#include "WayfinderPreferences.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FWayfinderPreferencesTest, "UnwrittenLands.Wayfinder.LocalPreferences",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FWayfinderPreferencesTest::RunTest(const FString&)
{
    FWayfinderOptions Original;
    FWayfinderOptions Decoded;
    Original.Mode = EWayfinderMode::Expedition;
    Original.HighContrast = true;
    Original.ReducedMotion = true;
    Original.Scale = 130;
    Original.FieldOfView = 75;
    Original.Master = 80;
    Original.Blur = 30;
    Original.Wind = 40;
    Original.Distance = 80;
    Original.Stick = 125;
    Original.InvertMouse = true;
    Original.DaylightTenths = -9;
    TestTrue(TEXT("Round trip"), FWayfinderOptions::Decode(Original.Encode(),Decoded));
    TestEqual(TEXT("All fields"), Decoded.Encode(), Original.Encode());
    for (const auto* Corrupt : {TEXT(""), TEXT("Wayfinder/3 1 115 0 0 0"), TEXT("Wayfinder/3 1 115 0 0 0 -1 0 -1 -13"), TEXT("Wayfinder/1 3 115 0 0 0"),
        TEXT("Wayfinder/1 2 0 1 0 0"), TEXT("Wayfinder/1 1 115 0 2 0"), TEXT("Wayfinder/1 1 100 0 0 0extra"),
        TEXT("Wayfinder/2 2 100 0 0 0 101 90 -1"), TEXT("Wayfinder/2 2 100 0 0 0 80 400 -1")})
    {
        TestFalse(TEXT("Invalid or future version rejected"), FWayfinderOptions::Decode(Corrupt,Decoded));
        TestEqual(TEXT("No partial mutation"),Decoded.Encode(),Original.Encode());
    }
    TestTrue(TEXT("Compatible earlier profile"), FWayfinderOptions::Decode(TEXT("Wayfinder/1 1 115 0 1 0"),Decoded));
    TestEqual(TEXT("Earlier profile leaves audio alone"), Decoded.Master,-1);
    TestEqual(TEXT("Earlier profile leaves camera alone"), Decoded.FieldOfView,0);
    TestTrue(TEXT("Core daylight profile"), FWayfinderOptions::Decode(TEXT("Wayfinder/3 1 115 0 1 0 80 75 10 -7"), Decoded));
    TestEqual(TEXT("Preserve daylight"), Decoded.DaylightTenths, -7);
    TestEqual(TEXT("Existing mix"), Decoded.Wind, 100);
    TestTrue(TEXT("v2 profile"), FWayfinderOptions::Decode(TEXT("Wayfinder/2 2 100 0 0 0 70 85 10"),Decoded));
    TestEqual(TEXT("v2 keeps FOV"), Decoded.FieldOfView,85);
    TestEqual(TEXT("v2 inherits daylight"), Decoded.DaylightTenths,FWayfinderOptions::DefaultDaylight);
    const FString Legacy4 = TEXT("Wayfinder/4 2 115 0 0 0 95 80 -1 -2 80 70 60 50 110 150 20 1 0");
    TestTrue(TEXT("v4 profile"), FWayfinderOptions::Decode(Legacy4,Decoded));
    TestEqual(TEXT("v4 keeps audio"), Decoded.Surf,70);
    TestEqual(TEXT("v4 keeps input"), Decoded.DeadZone,20);
    TestEqual(TEXT("v4 inherits full distance"), Decoded.Distance,100);
    const auto Valid = Decoded.Encode();
    for (const FString& Invalid : { Valid.Replace(TEXT("/5 "),TEXT("/6 ")),
        Valid.Replace(TEXT(" 100"),TEXT(" 64")), Valid.Replace(TEXT(" 150 "),TEXT(" 201 ")),
        Valid.Replace(TEXT(" 20 "),TEXT(" 41 ")), Valid.Replace(TEXT(" 80 70 "),TEXT(" -5 70 ")) })
    {
        TestFalse(TEXT("Reject future profiles and invalid device values"),FWayfinderOptions::Decode(Invalid,Decoded));
        TestEqual(TEXT("Preserve valid mix"),Decoded.Encode(),Valid);
    }
    return true;
}
#endif
