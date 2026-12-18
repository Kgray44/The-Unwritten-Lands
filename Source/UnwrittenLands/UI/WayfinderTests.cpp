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
    const FString V5 = Legacy4.Replace(TEXT("/4 "),TEXT("/5 ")) + TEXT(" 85");
    TestTrue(TEXT("Read v5 without rewriting daylight"), FWayfinderOptions::Decode(V5,Decoded));
    TestEqual(TEXT("v5 distance"),Decoded.Distance,85);
    TestEqual(TEXT("v5 daylight"),Decoded.DaylightTenths,-2);
    const FString V6 = V5.Replace(TEXT("/5 "),TEXT("/6 ")) + TEXT(" -22 500 2 25 1 10 65 25 0 38");
    const FString V7 = V6.Replace(TEXT("/6 "),TEXT("/7 ")) + TEXT(" 2 2 1");
    if (FWayfinderOptions::GazeTrial())
    {
        TestEqual(TEXT("v5 inherits gait"),Decoded.Gaze.BobPercent,75);
        TestEqual(TEXT("v5 inherits breathing"),Decoded.Gaze.BreathPercent,50);
        TestEqual(TEXT("v5 inherits landing"),Decoded.Gaze.LandingPercent,75);
        const FString Still = V5.Replace(TEXT("/5 "),TEXT("/7 ")) + TEXT(" 22 400 1 0 0 0 0 0 0 38 1 1 1");
        TestTrue(TEXT("Read intentional stillness"),FWayfinderOptions::Decode(Still,Decoded));
        const FString V8=V7.Replace(TEXT("/7 "),TEXT("/8 "))+TEXT(" 25 25 25 100");
        TestEqual(TEXT("Keep disabled motion"),Decoded.Encode(),
            Still.Replace(TEXT("/7 "),TEXT("/8 "))+TEXT(" 0 0 0 100"));
        TestTrue(TEXT("Read earlier trial"),FWayfinderOptions::Decode(V6,Decoded));
        TestEqual(TEXT("Carry shared follow and keep natural recenter"),Decoded.Encode(),V8);
        TestTrue(TEXT("Read split responses"),FWayfinderOptions::Decode(V7,Decoded));
        TestFalse(TEXT("Reject invalid recenter"),FWayfinderOptions::Decode(V7.LeftChop(1)+TEXT("3"),Decoded));
        TestEqual(TEXT("Preserve camera on failure"),Decoded.Encode(),V8);
        const FString Split=V7.Replace(TEXT("/7 "),TEXT("/8 "))+TEXT(" 75 0 25 50");
        TestTrue(TEXT("Independent movement settings"),FWayfinderOptions::Decode(Split,Decoded));
        TestEqual(TEXT("Round trip each intensity"),Decoded.Encode(),Split);
        TestFalse(TEXT("Reject above maximum"),FWayfinderOptions::Decode(Split.LeftChop(2)+TEXT("101"),Decoded));
        TestFalse(TEXT("Reject negative motion"),FWayfinderOptions::Decode(Split.LeftChop(2)+TEXT("-1"),Decoded));
        TestEqual(TEXT("Failure leaves applied channels intact"),Decoded.Encode(),Split);
    }
    else
    {
        TestFalse(TEXT("Stock ignores v6"),FWayfinderOptions::Decode(V6,Decoded));
        TestFalse(TEXT("Stock ignores v7"),FWayfinderOptions::Decode(V7,Decoded));
        TestEqual(TEXT("Stock writes v5"),Decoded.Encode(),V5);
    }
    const auto Valid = Decoded.Encode();
    const auto Future = Valid.Replace(FWayfinderOptions::GazeTrial() ? TEXT("/8 ") : TEXT("/5 "),TEXT("/999 "));
    for (const FString& Invalid : { Future,
        Valid.Replace(TEXT(" 1 0 85"),TEXT(" 1 0 64")), Valid.Replace(TEXT(" 150 "),TEXT(" 201 ")),
        Valid.Replace(TEXT(" 20 "),TEXT(" 41 ")), Valid.Replace(TEXT(" 80 70 "),TEXT(" -5 70 ")) })
    {
        TestTrue(TEXT("Each mutation changes the record"),Invalid!=Valid);
        TestFalse(TEXT("Reject future profiles and invalid device values"),FWayfinderOptions::Decode(Invalid,Decoded));
        TestEqual(TEXT("Preserve valid mix"),Decoded.Encode(),Valid);
    }
    return true;
}
#endif
