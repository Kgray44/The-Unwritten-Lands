"""Print the optional O11 Development Game readout for Wayfinder review.

The only proposed shared change is WayfinderPerformance.cpp. No asset,
engine, setting or checkout writes. Use the headers in this revision.
"""
import difflib
from hashlib import sha1
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[3]
SRC = "Source/UnwrittenLands/"
UI = SRC+"UI/"
PAGE = UI+"WayfinderPerformance.cpp"
PINS = {
    PAGE: "86a58e25fd87f9558f218c4a37b197b1596022fd",
    UI+"WayfinderHUD.cpp": "333c36ce76e0add35355a1973ee0f4b12a8f2364",
    UI+"WayfinderMenu.h": "c58ffdcbf0dc65aeba437a53b667fb31b3a22e14",
    UI+"WayfinderMenu.cpp": "a4e9b77545e7db5268e9e1694da6e93b8d0ebf09",
    UI+"WayfinderReview.cpp": "11b643d7b868484aeda2493814f317c60bb393c9",
    SRC+"Horizon.h": "4a60acf77aae19290319fc0a4e6e9aae871701c0",
    SRC+"Performance/Perception/MeadowBounds.h": "4726617850866471a44ed57c10af8cdda00169aa",
    SRC+"Equipment/FieldPrint.cpp": "0acf74c569952098360000091bd2277c7e0a5b85",
    SRC+"Equipment/FieldView.cpp": "9c634c2f025aac90089e6a33ab2ae27f450b1c29",
    SRC+"Camera/FreeGazeCamera.cpp": "b2bf59e9a62808e02f0cff07905a1f9c371f2759",
}
# The 088 menu adds nested camera navigation and a separate verification
# path for the shutter. Keep each complete UI and suppression set together.
DISCOVERY = {
    **PINS,
    UI+"WayfinderMenu.h": "08c1feba493283a9516c35023ec18c335257dc5a",
    UI+"WayfinderMenu.cpp": "8d05ec7129bc8e591b46a37c9fc67f3f82bdcd0a",
    UI+"WayfinderReview.cpp": "d0c6ec649aeddf5578445b018961d0ce6f823055",
    SRC+"Equipment/FieldPrint.cpp": "929f9e97b93778507ce6d1416f5663a20daeb5ba",
    SRC+"Equipment/FieldView.cpp": "d6cca45bc1b0952cb80d48a5d66094484ba7a273",
    SRC+"Camera/FreeGazeCamera.cpp": "d891f71ec1ffb7d8733e9a0515e2db79c6c87acb",
    SRC+"DiscoveryMode.h": "fda54d535c2a791781655ae5b8ce26c0d2c7c8b6",
}


# 090 holds original transform arrays across retirements. It retains the
# same Wayfinder and camera inputs. This set is only for the HUD proposal.
SOLO = DISCOVERY | {
    SRC+"Horizon.h": "8c898e4f1ba0b46d90bf4740b7eaaa9cb801f509",
    SRC+"Island.cpp": "fc2e79f14cbe90ddab78860a3c391dc46c8d35b2",
    SRC+"Meadow.cpp": "e41638e78150e7e79032801e9d8a60a8faa03035",
    SRC+"CoastRoots.h": "fd9ee1d5e8201922a40a4b5fc85b1125eeb3f40a",
    SRC+"Performance/Perception/MeadowResidency.h": "c9b569782e1b5308efcc0dc4323053b385d422ad",
    SRC+"Performance/Perception/TurnWorkUE.h": "a22f061072780259af390815b00c018912804175",
    SRC+"Camera/FreeGazeCamera.h": "cdd1fb9c4ec9e31dfe4b8af37e2b2bf97c2204fe",
    SRC+"Camera/GazeMotion.h": "919e918e7ab29349e09abba5476ac4d2c9dc3c8c",
}
# Touchdown and orbit tracking change the actual and predicted views.
# Accept the three reviewed camera inputs only as a complete set.
TRACKING = SOLO | {
    SRC+"Camera/FreeGazeCamera.cpp": "6340ef685218119dce332af820d24cc687654085",
    SRC+"Camera/FreeGazeCamera.h": "65b388128bba73c18e7e3dc9223673e47c24d7a2",
    SRC+"Camera/GazeMotion.h": "afd5409ba7b8408d04398ae714a9923c0864833f",
}
# 091 lengthens the retirement window on top of the tracked camera.
# No earlier camera was reviewed with this cache configuration.
CACHE = SRC+"Performance/Perception/MeadowResidency.h"
SPRINT = TRACKING | {CACHE: "ebd4d81c4f2ef1817849e859db7a9a0cba8568b7"}
# 092 changed the proof emitter, counters and placement function together.
COLD = SPRINT | {
    SRC+"Meadow.cpp": "1aaaa8a61b91a8577496c74735656b1a295c2611",
    SRC+"Performance/Perception/TurnWork.h": "36250699edcd6bb7a86d2207a81b481c5abde964",
    SRC+"Performance/Perception/TurnWorkUE.h": "b7b71a5ecb9bef19d1d495d54969ae25db8dddfa",
}
# The 092 solo sampler relies on the same signed triangle as Creek.cpp.
BED = COLD | {
    SRC+"Meadow.cpp": "54f2f0971f11340b951a86d611d28245e5d23d5b",
    SRC+"CoastRill.h": "4e02c11e028b08d04d986d51e4d902bf3642ff63",
    SRC+"Performance/Perception/TurnWork.h": "f5296d35d1c49fbf6d11dd3a48b9a4002b682d30",
    SRC+"Performance/Perception/TurnWorkUE.h": "67505b745b5648093d222a05c478e65823debef3",
}


def generate(source):
    if "WFLens" in source or "World perception" in source:
        raise ValueError("Review existing perception panel")

    def after(anchor, chunk):
        nonlocal source
        anchor += "\n"
        if source.count(anchor) != 1:
            raise ValueError("Review changed Wayfinder entry point")
        source = source.replace(anchor, anchor+"#if UE_BUILD_DEVELOPMENT\n"+chunk+"\n#endif\n")

    after('#include "../ObservatoryAccess.h"', '''#include "../Performance/Perception/GameReadout.h"
namespace WFLens = Unwritten::Perception;''')
    after("    bool Started = false;", '''    WFLens::EReadout LensMode = WFLens::EReadout::Off;
    WFLens::FPerceptionReadout Meter;''')
    after("                Source->Stop();", '''                const auto Counts=Meter.Stop();
                if (LensMode!=WFLens::EReadout::Off)
                    UE_LOG(LogTemp,Display,TEXT("GENESIS_PERCEPTION_HUD mode=%d samples=%llu drawn=%llu components=%llu possible=%llu outside=%llu unknown=%llu plants=%llu scan_us=%.3f peak_us=%.3f text_us=%.3f"),
                        int32(LensMode),uint64(Counts.Samples),uint64(Counts.Drawn),uint64(Counts.Components),
                        uint64(Counts.Potential),uint64(Counts.Outside),uint64(Counts.Unknown),uint64(Counts.Plants),
                        Counts.ScanUs,Counts.WorstUs,Counts.TextUs);''')
    after("                Capture.Recording = Capture.Started = true;", '''                Capture.Meter.Start(Capture.LensMode);''')
    # Leave all positional meter rows and the index-six report anchor in place.
    after('        },Session->Preferences->ShowFPS ? TEXT("On") : TEXT("Off"));', '''        const FString ModeLabel = State.LensMode==WFLens::EReadout::Off ? TEXT("Off") :
            State.LensMode==WFLens::EReadout::Collect ? TEXT("Collect only") :
            State.Chart ? TEXT("On graph") : TEXT("Collect (graph off)");
        if (Active) Add(TEXT("World perception"),nullptr,ModeLabel);
        else Choice(TEXT("World perception"),[this](int32 D){
            auto& Mode = Session->Performance->LensMode;
            Mode = WFLens::EReadout(Cycle<int32>({0,1,2},int32(Mode),D));
            Show(Page,Focus);
        },ModeLabel);''')
    after("                const bool Graph = Capture.Chart;", "                const auto SavedMode = Capture.LensMode;")
    after("                Session->Performance->Chart = Graph;", "                Session->Performance->LensMode = SavedMode;")

    # No read when disabled, stopped or on the photograph path. Use the exact
    # pre-existing graph gates for display only, never for hidden collection.
    after("        DrawText(RateLabel,Style.HighContrast ? FLinearColor::White : Paper,Left+8*Size,27*Size,Font,Size);\n    }",
          '''    WFLens::FPerceptionReading Reading{};
    if (Session->Performance && Session->Performance->Recording &&
        Session->Performance->LensMode!=WFLens::EReadout::Off && Session->HUD.Get()==this &&
        Session->PC.IsValid() && Session->PC.Get()==GetOwningPlayerController())
    {
        const auto* Source=WFStats::Session();
        if (Source && Source->Read().Active())
            Reading=WFLens::ReadCanvas(Session->Performance->Meter,Session->PC.Get(),Canvas,
                CleanView || CaptureFrame==GFrameCounter || GuideOpen || IsFieldMenuOpen());
    }''')
    after("    DrawLine(X+14*Scale,Y+57*Scale,X+270*Scale,Y+57*Scale,Brass,Scale);", '''    if (Reading.OnGraph && Canvas->SceneView &&
        Reading.Current(GFrameCounter,Canvas->SceneView->GetViewKey(),
            CleanView || CaptureFrame==GFrameCounter || FScreenshotRequest::IsScreenshotRequested()))
    {
        const double BeginText=FPlatformTime::Seconds();
        const auto& Data=Reading.Sample;
        const FString First=FString::Printf(TEXT("Grass bounds     %.0f us"),*Data.TraversalUs);
        const FString Second=FString::Printf(TEXT("%u possible   %u outside   %u unknown"),
            uint32(Data.Potential),uint32(Data.Outside),uint32(Data.Unknown));
        auto* Face=GEngine->GetMediumFont();
        if (!Face) return;
        float W1=0.f, H1=0.f, W2=0.f, H2=0.f;
        GetTextSize(First,W1,H1,Face,1.f);
        GetTextSize(Second,W2,H2,Face,1.f);
        const float Zoom=Scale*FMath::Min(1.f,256.f/FMath::Max(1.f,FMath::Max(W1,W2)));
        const float Top=Y+92.f*Scale, Height=(H1+H2)*Zoom+16.f*Scale;
        if (Zoom>=.7f && Top+Height<Canvas->ClipY)
        {
            const FLinearColor Ink=Style.HighContrast ? FLinearColor::White : Paper;
            DrawRect(Style.HighContrast ? FLinearColor::Black : SlateSea,X,Top,284*Scale,Height);
            DrawText(First,Ink,X+14*Scale,Top+4*Scale,Face,Zoom);
            DrawText(Second,Ink,X+14*Scale,Top+8*Scale+H1*Zoom,Face,Zoom);
            State.Meter.Drawn(GFrameCounter,Data.Reference->ViewKey,(FPlatformTime::Seconds()-BeginText)*1.e6);
        }
    }''')
    return source


def verified(root=ROOT):
    expected = DISCOVERY if (root/(SRC+"DiscoveryMode.h")).exists() else PINS
    if expected is DISCOVERY:
        # Core 089 changed the water query signature, not the view ABI.
        # Require the matching creek, foam and rock sources with either header.
        from .MeadowReplay import FLOW_HORIZON, WATER_INPUTS, verify_sources, verify_water
        from Tools.Performance.Meadow.Chance.Trial import bounded
        header = bounded(root/(SRC+"Horizon.h"))[1]
        if header == SOLO[SRC+"Horizon.h"]:
            verify_water((bounded(root/(SRC+name))[1] for name in WATER_INPUTS), corrected=True)
            camera = SRC+"Camera/FreeGazeCamera.cpp"
            meadow = SRC+"Meadow.cpp"
            version = bounded(root/meadow)[1]
            if version == BED[meadow]:
                expected = BED
            elif version == COLD[meadow]:
                expected = COLD
            elif bounded(root/CACHE)[1] == SPRINT[CACHE]:
                expected = SPRINT
            else:
                expected = TRACKING if bounded(root/camera)[1] == TRACKING[camera] else SOLO
        else:
            if verify_sources(root) != "windward7":
                raise ValueError("Unexpected island input for camera review")
            if header == FLOW_HORIZON:
                expected = DISCOVERY | {SRC+"Horizon.h": FLOW_HORIZON}
    for name, pin in expected.items():
        with (root/name).open("rb") as stream:
            data = stream.read(131073).replace(b"\r\n", b"\n")
        if len(data) > 131072 or sha1(b"blob %d\0" % len(data)+data).hexdigest() != pin:
            raise ValueError("Review changed readout inputs")
        if name == PAGE:
            source = data.decode("utf8")
    return expected, source


def patch(root=ROOT):
    _, source = verified(root)
    return "".join(difflib.unified_diff(source.splitlines(True), generate(source).splitlines(True),
                                        "a/"+PAGE, "b/"+PAGE))


if __name__ == "__main__":
    sys.stdout.buffer.write(patch().encode("utf8"))
