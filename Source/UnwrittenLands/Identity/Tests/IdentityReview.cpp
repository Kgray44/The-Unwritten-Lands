#if WITH_EDITOR
#include "../IdentityFitting.h"
#include "../../UI/WayfinderMenu.h"
#include "../../Horizon.h"
#include "EngineUtils.h"
#include "../../Character/ExplorerGear.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "GameFramework/Character.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "ProceduralMeshComponent.h"

namespace
{
bool CatalogueChecks()
{
    using namespace Identity;
    FProfile A,B;
    A.Player=FGuid::NewGuid();
    for (int Field=0; Field<Count; ++Field)
    {
        const auto Slot=ESlot(Field);
        for (int J=0; J<Options(Slot).Num(); ++J)
        {
            FLook Check;
            if (!FLook::Unpack(A.Active.Pack(),Check) || A.Active!=Check) return false;
            A.Active.Step(Slot,1);
        }
        if (A.Active!=FLook{}) return false;
        if (Available[Field]<=V1::Mask[Field] &&
            FLook::Unpack(A.Active.Pack()|(uint32(V1::Mask[Field])<<V1::Shift[Field]),B.Active)) return false;
    }
    FLook Set;
    Set.Id[Hat]=1;
    A.Active=FLook::Preset(2);
    A.Active.Dress(Set);
    A.Remember({});
    A.Outfits.Add({TEXT("Forest"),Set});
    const auto Record=A.Encode();
    if (A.NameAvailable(TEXT("forest")) || A.NameAvailable(TEXT("bad|data")) ||
        A.NameAvailable(TEXT("  ")) || !FProfile::Decode(Record,B) || B.Encode()!=Record ||
        FProfile::Decode(Record.Replace(TEXT("/1|"),TEXT("/2|")),B) ||
        FProfile::Decode(Record.LeftChop(1),B) || B.Encode()!=Record) return false;
    for (int I=0; I<100; ++I)
    {
        const auto Before=A.Active;
        A.Active.Shuffle();
        if (A.Active==Before) return false;
        if (!FLook::Unpack(A.Active.Pack(),B.Active) || B.Active!=A.Active || B.Active.Id[Hat]!=1) return false;
    }
    const auto Path=FPaths::ProjectSavedDir()/TEXT("Checks")/FGuid::NewGuid().ToString();
    FString Source,Old;
    if (!A.Store(Path,Source)) return false;
    Old=Source;
    A.Active.Step(Hair,1);
    if (!A.Store(Path,Source) || B.Store(Path,Old) || !FProfile::Load(Path,B,Old) ||
        !B.Encode().Equals(A.Encode(),ESearchCase::CaseSensitive)) return false;
    const FString Unknown=Source.Replace(TEXT("/1|"),TEXT("/8|"));
    FString Evidence;
    if (!FFileHelper::SaveStringToFile(Unknown,*Path) || FProfile::Load(Path,B,Old) || A.Store(Path,Source) ||
        !FFileHelper::LoadFileToString(Evidence,*Path) || Evidence!=Unknown) return false;
    UE_LOG(LogTemp,Display,TEXT("IW01 PASS catalogue, wire IDs, profiles, stale write, randomisation, unknown preservation"));
    return true;
}
}

void UIdentityWorld::StartIdentityReview()
{
    const auto* Line=FCommandLine::Get();
    FString Root;
    if (GetWorld()->WorldType!=EWorldType::Game ||
        !FParse::Param(Line,TEXT("IdentityReview")) || !FParse::Param(Line,TEXT("unattended")) ||
        !FParse::Param(Line,TEXT("WaymarkTest")) || !FParse::Param(Line,TEXT("SaveToUserDir")) ||
        !FParse::Value(Line,TEXT("UserDir="),Root) ||
        !FPaths::GetCleanFilename(Root).StartsWith(TEXT("IdentityTest-")) ||
        !FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()),FPaths::ConvertRelativePathToFull(Root))) return;
    Deadline=FPlatformTime::Seconds()+150.;
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this,&UIdentityWorld::Review));
    UE_LOG(LogTemp,Display,TEXT("IW01 review started"));
}

bool UIdentityWorld::Review(float)
{
    const auto Signal=FPlatformMisc::GetEnvironmentVariable(TEXT("UNWRITTEN_REVIEW_YIELD"));
    auto Fail=[this](const TCHAR* What){
        UE_LOG(LogTemp,Error,TEXT("IW01 FAIL phase=%d %s"),Phase,What);
        FPlatformMisc::RequestExit(false);
        return false;
    };
    if (!Signal.IsEmpty() && IFileManager::Get().FileExists(*Signal)) return Fail(TEXT("yield"));
    if (FPlatformTime::Seconds()>Deadline) return Fail(TEXT("timeout"));
    if (FScreenshotRequest::IsScreenshotRequested()) return true;
    if (Phase==28 && Film<48 && FParse::Param(FCommandLine::Get(),TEXT("IdentityFilm")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("IdentityRestart")))
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/
            FString::Printf(TEXT("Stride-%03d.png"),Film++),false,false);
        return true;
    }
    const int Delay=Phase==25 || Phase==27 || Phase==80 || Phase==82 ? 32 : Phase==35 ? 168 : 13;
    if (++FrameIndex<Delay) return true;
    auto* PC=Cast<AHorizonController>(GetWorld()->GetFirstPlayerController());
    auto* Fit=UIdentityFitting::ForMenu(PC);
    if (!Phase && GetWorld()->GetTimeSeconds()<3.) return true;
    const bool Classic=FParse::Param(FCommandLine::Get(),TEXT("ClassicWalker"));
    if (!Phase && !Classic && !Fit && GetWorld()->GetTimeSeconds()<10.) return true;
    if (!Classic && (!Fit || !Fit->Writable())) return Fail(TEXT("no valid fitting"));
    if (!PC || !PC->GetCharacter()) return Fail(TEXT("missing player"));
    FrameIndex=0;
    auto* Pawn=PC->GetCharacter();
    auto* Clothes=Pawn->FindComponentByClass<UExplorerWardrobe>();
    auto* State=Pawn->FindComponentByClass<UExplorerAttire>();
    auto* Carrier=Pawn->FindComponentByClass<UExplorerGear>();
    auto* HUD=Cast<AWayfinderHUD>(PC->GetHUD());
    if (!HUD || (!Classic && (!Clothes || !State || !Carrier))) return Fail(TEXT("missing outfit or HUD"));
    auto& App=FSlateApplication::Get();
    auto Menu=[&]() -> TSharedPtr<SWayfinderMenu>{
        auto Focused=App.GetKeyboardFocusedWidget();
        if (!Focused || Focused->GetType()!=FName(TEXT("SWayfinderMenu"))) return {};
        return StaticCastSharedPtr<SWayfinderMenu>(Focused);
    };
    auto Key=[&](FKey K){
        const FKeyEvent Event(K,FModifierKeysState(),0,false,0,0);
        App.ProcessKeyDownEvent(Event);
        App.ProcessKeyUpEvent(Event);
    };
    auto Go=[&](const FString& Label,FKey Action=EKeys::Enter){
        auto Book=Menu();
        if (!Book) return false;
        for (int I=0; I<13; ++I)
        {
            if (!Book->Rows.IsValidIndex(Book->Focus)) break;
            if (Book->Rows[Book->Focus].Label==Label && Book->HasReviewFocus(Book->Focus))
            {
                const double Time=FPlatformTime::Seconds();
                Key(Action);
                UE_LOG(LogTemp,Display,TEXT("IW01 key=%s dispatch_ms=%.4f"),*Label,(FPlatformTime::Seconds()-Time)*1000.);
                return true;
            }
            Key(EKeys::Down);
        }
        UE_LOG(LogTemp,Display,TEXT("IW01 missing row %s"),*Label);
        return false;
    };
    auto Name=[&](const FString& Label){
        // The rename field enters with the old name selected. Slate Delete
        // is a key-down action, while Backspace needs a character event.
        Key(EKeys::Delete);
        for (TCHAR C:Label) App.ProcessKeyCharEvent(FCharacterEvent(C,FModifierKeysState(),0,false));
        Key(EKeys::Enter);
        Key(EKeys::Enter);
    };
    auto Input=[&](FKey K,bool Press){
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Press ? IE_Pressed : IE_Released,Press ? 1.f : 0.f));
    };
    auto Shot=[](FString Label,bool UI=true){
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Label+TEXT(".png")),UI,false);
    };
    if (Classic)
    {
        if (Fit || Pawn->FindComponentByClass<UIdentityFitting>() || Clothes || State) return Fail(TEXT("fallback"));
        switch (Phase++)
        {
            case 0: Shot(TEXT("Stock")); break;
            case 1: Input(EKeys::F10,true); break;
            case 2:
            {
                Input(EKeys::F10,false);
                auto Home=Menu();
                if (!Home || !Home->Rows.ContainsByPredicate([](const auto& R){return R.Label==TEXT("Settings");}) ||
                    Home->Rows.ContainsByPredicate([](const auto& R){return R.Label==TEXT("Wardrobe");}))
                    return Fail(TEXT("fallback menu"));
                Shot(TEXT("Stock-menu"));
                break;
            }
            case 3: Key(EKeys::Escape); break;
            case 4:
                if (HUD->IsFieldMenuOpen() || PC->IsPaused()) return Fail(TEXT("fallback focus"));
                Start=Pawn->GetActorLocation();
                Input(EKeys::W,true);
                break;
            case 5: Shot(TEXT("Stock-walk")); break;
            default:
            {
                Input(EKeys::W,false);
                const double Travel=FVector::Dist2D(Pawn->GetActorLocation(),Start);
                if (Travel<80.) return Fail(TEXT("fallback walk"));
                UE_LOG(LogTemp,Display,TEXT("IW01 PASS fallback walker, no wardrobe, travel=%.1f"),Travel);
                FPlatformMisc::RequestExit(false);
                return false;
            }
        }
        return true;
    }
    const bool Restart=FParse::Param(FCommandLine::Get(),TEXT("IdentityRestart"));
    const auto& Profile=Fit->Profile();
    const auto& Items=Profile.Outfits;
    UE_LOG(LogTemp,Display,TEXT("IW01 step=%d menu=%d pause=%d keyboard=%d worn=%d cape=%d steps=%d hats=%d processMiB=%.1f"),
        Phase,HUD->IsFieldMenuOpen(),PC->IsPaused(),Menu().IsValid(),
        State->Worn,Clothes->Cloak->IsVisible(),Clothes->ClothSteps,Clothes->Portrait->GetNumChildrenComponents(),FPlatformMemory::GetStats().UsedPhysical/1048576.);
    if (Phase==0 || Phase==7 || Phase==15 || Phase==23 || Phase==25 || Phase==29 || Phase==35)
    {
        for (auto* Part : { Clothes->Tunic.Get(),Clothes->Boots.Get() })
        {
            const auto* Data=Part->GetSkeletalMeshRenderData();
            const int32 Level=Part->GetPredictedLODLevel();
            if (Data && Data->LODRenderData.IsValidIndex(Level))
            {
                const auto& LOD=Data->LODRenderData[Level];
                UE_LOG(LogTemp,Display,TEXT("IW01 mesh=%s visible=%d level=%d lods=%d sections=%d vertices=%u"),
                    *GetNameSafe(Part->GetSkeletalMeshAsset()),Part->IsVisible(),Level,Data->LODRenderData.Num(),
                    LOD.RenderSections.Num(),uint32(LOD.GetNumVertices()));
            }
        }
        UE_LOG(LogTemp,Display,TEXT("IW01 hair_uploads=%lld cape_sections=%d"),Clothes->GetHairUploadCount(),Clothes->Cloak->GetNumSections());
    }
    if (Phase==15 || Phase==23 || Phase==25)
    {
        if (auto* Hat=Cast<UProceduralMeshComponent>(Clothes->Portrait->GetChildComponent(0)))
        {
            if (const auto* Section=Hat->GetProcMeshSection(0))
            {
                UE_LOG(LogTemp,Display,TEXT("IW01 hat sections=%d vertices=%d triangles=%d CPU_buffers=%llu"),
                    Hat->GetNumSections(),Section->ProcVertexBuffer.Num(),Section->ProcIndexBuffer.Num()/3,
                    uint64(Section->ProcVertexBuffer.GetAllocatedSize()+Section->ProcIndexBuffer.GetAllocatedSize()));
            }
        }
    }
    if (Phase==3 || Phase==5 || Phase==7 || Phase==9 || Phase==15 || Phase==17 || Phase==51 ||
        Phase==42 || Phase==44 || Phase==46)
    {
        const auto View=Fit->ReviewView.Pin();
        const int Frame=(Phase==5 || Phase==7 || (Phase>=42 && Phase<=46)) ? 2 :
            (Phase==17 || Phase==51 ? 1 : 0);
        const int Bearing=Phase==17 ? 2 : Phase==51 ? 12 : Phase==44 ? 6 : Phase==46 ? 18 : 0;
        if (!View || View->Blocked || View->LastFrame+2<GFrameCounter ||
            View->SeenFrame!=Frame || View->SeenBearing!=Bearing) return Fail(TEXT("inspection view"));
        UE_LOG(LogTemp,Display,TEXT("IW01 inspection frame=%d yaw=%d"),Frame,Bearing*15);
        if (Phase==42 || Phase==44 || Phase==46)
        {
            // Sample the active projection, including Unreal's aspect constraint.
            // The requested camera FOV alone did not catch the lost brim on 16:10.
            int32 Width=0, Height=0;
            PC->GetViewportSize(Width,Height);
            auto* Hat=Fit->Headwear.Get();
            const auto* Rim=IsValid(Hat) ? Hat->GetProcMeshSection(0) : nullptr;
            if (!Rim || !Rim->ProcVertexBuffer.Num() || Width<=0 || Height<=0)
                return Fail(TEXT("missing brim or viewport"));
            double Margin=double(Width);
            const FTransform Transform=Hat->GetComponentTransform();
            for (const auto& Vertex:Rim->ProcVertexBuffer)
            {
                FVector2D Pixel;
                if (!PC->ProjectWorldLocationToScreen(Transform.TransformPosition(Vertex.Position),Pixel) ||
                    Pixel.ContainsNaN()) return Fail(TEXT("brim projection"));
                Margin=FMath::Min(Margin,FMath::Min(FMath::Min(Pixel.X,Width-Pixel.X),
                    FMath::Min(Pixel.Y,Height-Pixel.Y)));
            }
            UE_LOG(LogTemp,Display,TEXT("IW01 brim yaw=%d viewport=%dx%d vertices=%d clearance_px=%.2f"),
                Bearing*15,Width,Height,Rim->ProcVertexBuffer.Num(),Margin);
            if (Margin<1.) return Fail(TEXT("brim clipped at the edge of the fitting view"));
        }
    }
    switch (Phase)
    {
        case 0:
            if (!CatalogueChecks()) return Fail(TEXT("catalogue"));
            if (Restart)
            {
                if (!IsValid(Carrier->Pack) || !Clothes->HasPackContact()) return Fail(TEXT("pack reload"));
                if (Items.Num()!=2 || Items[0].Name!=TEXT("Harbour") || Items[1].Name!=TEXT("Heath") ||
                    Profile.Active.Id[Identity::Skin]!=2 || State->Worn!=6 || !Clothes->Portrait->GetNumChildrenComponents() ||
                    !State->Fitting().bCustom || Clothes->Appearance.HairColor!=Identity::Options(Identity::Hair)[1].Tint)
                    return Fail(TEXT("reload"));
                Shot(TEXT("Restart"));
                Phase=24;
                return true;
            }
            if (Items.Num()!=0 || State->Worn!=7 || State->Fitting().bCustom) return Fail(TEXT("not fresh"));
            {
                // Call the actual authority gate with a well-formed look for a
                // previous world, then with an invalid item in the right world.
                TActorIterator<AIsland> Island(GetWorld());
                if (!Island || !Island->WorldId.IsValid() || !Pawn->HasAuthority()) return Fail(TEXT("world"));
                auto Stale=Island->WorldId;
                Stale.B^=1;
                const uint32 Request=Identity::FLook::Preset(2).Pack();
                if (Fit->Accept(Stale,Request) || Fit->Accept(Island->WorldId,Request|(7u<<24)) ||
                    Fit->LastAccepted || State->Fitting().bCustom || State->Worn!=7 ||
                    IFileManager::Get().FileExists(*Fit->Path)) return Fail(TEXT("unexpected fitting"));
                UE_LOG(LogTemp,Display,TEXT("IW01 PASS rejected stale world and invalid hat with original fitting intact"));
            }
            if (FParse::Param(FCommandLine::Get(),TEXT("IdentityRecovery")))
            {
                // Isolated editor regression. Hold back preparation to reproduce
                // an initial detail notification arriving before the local fit.
                TActorIterator<AIsland> Island(GetWorld());
                if (!Island || Fit->Trim!=Identity::V1::Unselected) return Fail(TEXT("initial trim"));
                Identity::FLook Equipped;
                Equipped.Id[Identity::TrailPack]=1;
                const auto Native=Equipped.Appearance(FExplorerAppearance{});
                const auto Other=Identity::FLook::Preset(2).Appearance(FExplorerAppearance{});
                if (!Fit->Accept(Island->WorldId,Equipped.Pack()) || !IsValid(Carrier->Pack) ||
                    !State->ChooseAppearance(PC,Other) || State->Fitting().Look.SkinTone!=Other.SkinTone ||
                    !Fit->Accept(Island->WorldId,Equipped.Pack()) || State->Fitting().Look.SkinTone!=Native.SkinTone ||
                    Clothes->Appearance.SkinTone!=Native.SkinTone) return Fail(TEXT("stale same-mask face"));
                auto* Mounted=Carrier->Pack.Get();
                Fit->bPrepared=false;
                if (!Fit->Accept(Island->WorldId,Identity::FLook{}.Pack()) || Fit->Trim!=0 ||
                    Carrier->Pack.Get()!=Mounted) return Fail(TEXT("premature zero trim"));
                Fit->Prepare();
                if (!Fit->Ready() || IsValid(Carrier->Pack) || Clothes->HasPackContact())
                    return Fail(TEXT("late zero trim"));
                Fit->bPrepared=false;
                if (!Fit->Accept(Island->WorldId,Equipped.Pack()) || IsValid(Carrier->Pack))
                    return Fail(TEXT("premature nonzero trim"));
                Fit->Prepare();
                if (!Fit->Ready() || !IsValid(Carrier->Pack) || !Clothes->HasPackContact() ||
                    IFileManager::Get().FileExists(*Fit->Path)) return Fail(TEXT("late nonzero trim"));
                UE_LOG(LogTemp,Display,TEXT("IW01 PASS authority face restored and deferred zero and nonzero trim replayed"));
                if (!Fit->Accept(Island->WorldId,Identity::FLook{}.Pack())) return Fail(TEXT("restore for orbit"));
                Phase=60;
                return true;
            }
            Shot(TEXT("Trail-before"));
            break;
        case 1: Input(EKeys::F10,true); break;
        case 2: Input(EKeys::F10,false); if (!Go(TEXT("Wardrobe"))) return Fail(TEXT("entry")); break;
        case 3: Shot(TEXT("Book")); break;
        case 4: if (!Go(TEXT("Appearance"))) return Fail(TEXT("appearance")); break;
        case 5: Shot(TEXT("Face-before")); break;
        case 6:
            if (!Go(TEXT("Eyebrows")) || !Go(TEXT("Eyebrows"),EKeys::Left) ||
                !Go(TEXT("Preset"),EKeys::Right)) return Fail(TEXT("preset"));
            break;
        case 7:
            if (State->Fitting().bCustom || Clothes->Appearance.SkinTone!=Identity::Options(Identity::Skin)[2].Tint)
                return Fail(TEXT("private preview"));
            if (auto* PortraitDye=Cast<UMaterialInstanceDynamic>(Clothes->Portrait->GetMaterial(0)))
            {
                if (!FMath::IsNearlyEqual(PortraitDye->K2_GetScalarParameterValue(TEXT("BrowHalfWidthCm")),.402f))
                    return Fail(TEXT("brow"));
            }
            else return Fail(TEXT("portrait material"));
            Shot(TEXT("Face-after"));
            break;
        case 8: Key(EKeys::Escape); if (!Go(TEXT("Clothing"))) return Fail(TEXT("clothing")); break;
        case 9: Shot(TEXT("Full-before")); break;
        case 10: if (!Go(TEXT("Save as outfit"))) return Fail(TEXT("save first")); break;
        case 11: Name(TEXT("Shore")); break;
        case 12: if (!Go(TEXT("Rename selected"))) return Fail(TEXT("rename")); break;
        case 13: Name(TEXT("Harbour")); break;
        case 14:
            Key(EKeys::Escape);
            if (!Go(TEXT("Clothing")) || !Go(TEXT("Outer layer")) || !Go(TEXT("Footwear"),EKeys::Left) ||
                !Go(TEXT("Cloak")) || !Go(TEXT("Cloak")) || !Go(TEXT("Hat")) || !Go(TEXT("Backpack"))) return Fail(TEXT("dress"));
            break;
        case 15:
            if (Clothes->Tunic->IsVisible() || !Clothes->Boots->IsVisible() || !Clothes->Cloak->IsVisible() ||
                !Clothes->Portrait->GetNumChildrenComponents() || State->Worn!=7) return Fail(TEXT("layers"));
            {
                auto* Mounted=Carrier->Pack.Get();
                const float Wet=Carrier->FabricWetness;
                if (!IsValid(Mounted) || !Clothes->HasPackContact() || !Carrier->SetTrailPack(true) ||
                    Carrier->Pack.Get()!=Mounted || Carrier->FabricWetness!=Wet) return Fail(TEXT("mount"));
            }
            Shot(TEXT("Full-after"));
            break;
        case 16: if (!Go(TEXT("Inspect")) || !Go(TEXT("Rotate")) || !Go(TEXT("Rotate"))) return Fail(TEXT("inspect")); break;
        case 17: Shot(TEXT("Hat")); Phase=50; return true;
        case 50:
            for (int I=0; I<10; ++I) if (!Go(TEXT("Rotate"))) return Fail(TEXT("inspect pack"));
            break;
        case 51: Shot(TEXT("Pack")); break;
        case 52:
            for (int I=0; I<12; ++I) if (!Go(TEXT("Rotate"))) return Fail(TEXT("return from pack"));
            Phase=18;
            return true;
        case 18: if (!Go(TEXT("Save as outfit"))) return Fail(TEXT("save second")); break;
        case 19: Name(TEXT("Heath")); break;
        case 20: Shot(TEXT("Outfits")); break;
        case 21:
            if (!Go(TEXT("Outfit"),EKeys::Left) || !Go(TEXT("Try on")) || !Clothes->Tunic->IsVisible() ||
                Clothes->Portrait->GetNumChildrenComponents()) return Fail(TEXT("switch back"));
            if (IsValid(Carrier->Pack) || Clothes->HasPackContact() ||
                !Carrier->SetTrailPack(false) || !Carrier->SetTrailPack(false)) return Fail(TEXT("unmount"));
            {
                if (!Fit->HasPackChoice() || IsValid(Carrier->Pack)) return Fail(TEXT("pack prerequisites"));
                const FName OriginalAttachment=Carrier->Attachment;
                Carrier->Attachment=NAME_None;
                const bool InvalidMounted=Carrier->SetTrailPack(true);
                Carrier->Attachment=OriginalAttachment;
                if (InvalidMounted || IsValid(Carrier->Pack) || Clothes->HasPackContact())
                    return Fail(TEXT("bad attachment"));
            }
            break;
        case 22:
            if (!Go(TEXT("Outfit"),EKeys::Right) || !Go(TEXT("Try on")) || Clothes->Tunic->IsVisible()) return Fail(TEXT("switch forward"));
            Key(EKeys::Escape);
            if (!Go(TEXT("Apply & return"))) return Fail(TEXT("apply"));
            break;
        case 23:
            UE_LOG(LogTemp,Display,TEXT("IW01 apply sets=%d renamed=%d second=%d fitted=%d"),Items.Num(),
                Items.IsValidIndex(0) && Items[0].Name==TEXT("Harbour"),
                Items.IsValidIndex(1) && Items[1].Name==TEXT("Heath"),State->Fitting().bCustom);
            if (HUD->IsFieldMenuOpen() || PC->IsPaused() || Items.Num()!=2 || Items[0].Name!=TEXT("Harbour") ||
                Items[1].Name!=TEXT("Heath") || State->Worn!=6 || !State->Fitting().bCustom)
                return Fail(TEXT("saved state"));
            if (!IsValid(Carrier->Pack) || !Clothes->HasPackContact()) return Fail(TEXT("pack worn"));
            Shot(TEXT("Trail-after"));
            break;
        case 24: Input(EKeys::V,true); Input(EKeys::V,false); break;
        case 25:
            if (!PC->FirstPersonWalk() || !Clothes->Portrait->bOwnerNoSee ||
                !IsValid(Carrier->Pack) || !Carrier->Pack->bOwnerNoSee || !Carrier->Pack->bCastHiddenShadow ||
                !Cast<UPrimitiveComponent>(Clothes->Portrait->GetChildComponent(0)) ||
                !Cast<UPrimitiveComponent>(Clothes->Portrait->GetChildComponent(0))->bOwnerNoSee) return Fail(TEXT("near"));
            Shot(Restart ? TEXT("First-restart") : TEXT("First"));
            break;
        case 26:
            First=Profile.Player;
            Start=Pawn->GetActorLocation();
            Input(EKeys::V,true);
            Input(EKeys::V,false);
            Input(EKeys::W,true);
            Input(EKeys::LeftShift,true);
            break;
        case 27: Shot(Restart ? TEXT("Return-walk") : TEXT("Walk")); break;
        case 28: Input(EKeys::LeftShift,false); Input(EKeys::W,false); break;
        case 29:
            if (First!=Profile.Player || FVector::Dist2D(Pawn->GetActorLocation(),Start)<80. ||
                !IsValid(Carrier->Pack) || Carrier->Pack->bOwnerNoSee ||
                PC->FirstPersonWalk() || Clothes->Portrait->bOwnerNoSee || State->Worn!=6) return Fail(TEXT("walk"));
            Input(EKeys::F10,true);
            break;
        case 30:
            Input(EKeys::F10,false);
            if (!Go(TEXT("Wardrobe")) || !Go(TEXT("Previous look")) ||
                !Clothes->Tunic->IsVisible()) return Fail(TEXT("previous"));
            if (!Go(TEXT("Undo change")) || Clothes->Tunic->IsVisible() ||
                !Go(TEXT("Appearance")) || !Go(TEXT("Randomise")) || !Go(TEXT("Reset appearance")) ||
                Clothes->Appearance.SkinTone!=Identity::Options(Identity::Skin)[0].Tint) return Fail(TEXT("undo/reset"));
            Key(EKeys::Escape);
            Key(EKeys::Escape);
            if (!Menu() || !Menu()->HasReviewFocus(Menu()->Focus) || Menu()->Rows[Menu()->Focus].Label!=TEXT("Wardrobe"))
                return Fail(TEXT("return focus"));
            Key(EKeys::Escape);
            break;
        case 31:
            if (Restart)
            {
                if (Clothes->Appearance.SkinTone!=Identity::Options(Identity::Skin)[2].Tint)
                    return Fail(TEXT("cancelled look"));
                Input(EKeys::R,true);
                break;
            }
            Phase=36;
            return true;
        case 32: Input(EKeys::R,false); break;
        case 33: Input(EKeys::R,true); break;
        case 34: Input(EKeys::R,false); break;
        case 35:
        {
            const auto* Gear=Pawn->FindComponentByClass<UExplorerGear>();
            auto* Canvas=IsValid(Carrier->Pack) ? Cast<UMaterialInstanceDynamic>(Carrier->Pack->GetMaterial(0)) : nullptr;
            const float PackWet=Canvas ? Canvas->K2_GetScalarParameterValue(TEXT("FabricWetness")) : -1.f;
            UE_LOG(LogTemp,Display,TEXT("IW01 packWet=%.5f"),PackWet);
            if (!Gear || !Gear->bHasSample || Clothes->HairWetness<=0 || Clothes->ShoulderWetness<=0 ||
                Gear->FabricWetness<=0 || Gear->BootWetness<=0 || !FMath::IsNearlyEqual(PackWet,Gear->FabricWetness))
                return Fail(TEXT("rain did not reach garment"));
            UE_LOG(LogTemp,Display,TEXT("IW01 rain hair=%.4f shoulder=%.4f hem=%.4f fabric=%.4f boots=%.4f"),
                Clothes->HairWetness,Clothes->ShoulderWetness,Clothes->HemWetness,Gear->FabricWetness,Gear->BootWetness);
            Shot(TEXT("Showers"));
            Phase=39;
            break;
        }
        case 60: Input(EKeys::F10,true); break;
        case 61:
            Input(EKeys::F10,false);
            if (!Go(TEXT("Wardrobe")) || !Go(TEXT("Appearance"))) return Fail(TEXT("orbit portrait"));
            break;
        case 62:
        case 64:
        case 68:
        {
            const auto View=Fit->ReviewView.Pin();
            if (!View || View->Blocked || View->LastFrame+2<GFrameCounter || View->SeenFrame!=2 ||
                View->SeenBearing || Clothes->Appearance.SkinTone!=Identity::Options(Identity::Skin)[Phase==62 ? 0 : 2].Tint ||
                IsValid(Fit->Headwear)!=(Phase==68)) return Fail(TEXT("portrait frame"));
            UE_LOG(LogTemp,Display,TEXT("IW01 portrait step=%d sun=%.3f bias_delta=%.3f highlights=%.3f shadows=%.3f"),
                Phase,View->SunWeight,View->BiasOffset,View->Highlights,View->Shadows);
            Shot(Phase==62 ? TEXT("Wren") : Phase==64 ? TEXT("Ash") : TEXT("Ferry"));
            break;
        }
        case 63: if (!Go(TEXT("Preset"))) return Fail(TEXT("orbit preset")); break;
        case 65:
            if (!Go(TEXT("Done")) || !Go(TEXT("Clothing")) || !Go(TEXT("Outer layer")) ||
                !Go(TEXT("Footwear"),EKeys::Left) || !Go(TEXT("Cloak")) || !Go(TEXT("Cloak")) ||
                !Go(TEXT("Hat")) || !Go(TEXT("Backpack"))) return Fail(TEXT("orbit look"));
            break;
        case 66:
            Shot(TEXT("Layers"));
            // Change view only after the full-length capture has finished.
            break;
        case 67:
            if (!Go(TEXT("Inspect")) || !Go(TEXT("Inspect"))) return Fail(TEXT("inspect face"));
            break;
        case 69:
            if (!Go(TEXT("Inspect"),EKeys::Left) || !Go(TEXT("Inspect"),EKeys::Left))
                return Fail(TEXT("inspect body"));
            break;
        case 70:
        case 72:
        case 74:
            if (Phase!=70 && !Go(TEXT("Inspect"),Phase==72 ? EKeys::Right : EKeys::Left))
                return Fail(TEXT("shoulder view"));
            for (int I=0; I<(Phase==70 ? 9 : 3); ++I)
                if (!Go(TEXT("Rotate"))) return Fail(TEXT("orbit input"));
            break;
        case 71:
        case 73:
        case 75:
        {
            const auto View=Fit->ReviewView.Pin();
            if (!View || View->Blocked || View->LastFrame+2<GFrameCounter || View->SeenFrame!=(Phase==73 ? 1 : 0) ||
                View->SeenBearing!=(Phase==71 ? 9 : Phase==73 ? 12 : 15) || !IsValid(Carrier->Pack) ||
                !Clothes->HasPackContact() || !IsValid(Fit->Headwear) || Clothes->Tunic->IsVisible() ||
                !Clothes->Boots->IsVisible() || !Clothes->Cloak->IsVisible() || View->BiasOffset!=0.f ||
                Clothes->Appearance.SkinTone!=Identity::Options(Identity::Skin)[2].Tint) return Fail(TEXT("orbit frame"));
            Shot(Phase==71 ? TEXT("Pack-135") : Phase==73 ? TEXT("Pack-180") : TEXT("Pack-225"));
            break;
        }
        case 76: Key(EKeys::Escape); Key(EKeys::Escape); Key(EKeys::Escape); break;
        case 77:
            if (IsValid(Carrier->Pack) || IsValid(Fit->Headwear) || Clothes->HasPackContact() ||
                !Clothes->Tunic->IsVisible() || Clothes->Appearance.SkinTone!=Identity::Options(Identity::Skin)[0].Tint ||
                HUD->IsFieldMenuOpen() ||
                PC->IsPaused() || IFileManager::Get().FileExists(*Fit->Path)) return Fail(TEXT("orbit unwind"));
            UE_LOG(LogTemp,Display,TEXT("IW01 PASS recovery and both pack views, cancellation preserved"));
            Input(EKeys::F10,true);
            break;
        case 78:
            Input(EKeys::F10,false);
            if (!Go(TEXT("Wardrobe")) || !Go(TEXT("Appearance")) || !Go(TEXT("Preset")) ||
                !Go(TEXT("Done")) || !Go(TEXT("Clothing")) || !Go(TEXT("Outer layer")) ||
                !Go(TEXT("Footwear"),EKeys::Left) || !Go(TEXT("Cloak")) || !Go(TEXT("Cloak")) ||
                !Go(TEXT("Hat")) || !Go(TEXT("Backpack")) || !Go(TEXT("Done")) || !Go(TEXT("Apply & return")))
                return Fail(TEXT("reapply for V"));
            break;
        case 79:
            if (PC->FirstPersonWalk() || HUD->IsFieldMenuOpen() || PC->IsPaused() || State->Worn!=6 ||
                !IsValid(Carrier->Pack) || !IsValid(Fit->Headwear) || !Clothes->HasPackContact() ||
                Fit->Headwear->bOwnerNoSee || Carrier->Pack->bOwnerNoSee ||
                !IFileManager::Get().FileExists(*Fit->Path)) return Fail(TEXT("applied for V"));
            Input(EKeys::V,true);
            Input(EKeys::V,false);
            break;
        case 80:
            if (!PC->FirstPersonWalk() || !Clothes->Portrait->bOwnerNoSee ||
                !IsValid(Fit->Headwear) || !Fit->Headwear->bOwnerNoSee || !IsValid(Carrier->Pack) ||
                !Carrier->Pack->bOwnerNoSee) return Fail(TEXT("near after recovery"));
            Shot(TEXT("Near"));
            break;
        case 81:
            Input(EKeys::V,true);
            Input(EKeys::V,false);
            break;
        case 82:
            if (PC->FirstPersonWalk() || Clothes->Portrait->bOwnerNoSee || !IsValid(Carrier->Pack) ||
                Carrier->Pack->bOwnerNoSee || !IsValid(Fit->Headwear) || Fit->Headwear->bOwnerNoSee ||
                !Clothes->HasPackContact()) return Fail(TEXT("return after recovery"));
            Shot(TEXT("Return"));
            break;
        case 83:
            UE_LOG(LogTemp,Display,TEXT("IW01 PASS recovery V round trip with trail pack and hat"));
            First=Profile.Player;
            Input(EKeys::F10,true);
            break;
        case 84:
            Input(EKeys::F10,false);
            if (!Go(TEXT("Wardrobe")) || !Go(TEXT("My outfits")) || !Go(TEXT("Save current outfit")))
                return Fail(TEXT("name worn gear"));
            break;
        case 85: Name(TEXT("Heath")); break;
        case 86:
            if (!Go(TEXT("Done")) || !Go(TEXT("Clothing")) || !Go(TEXT("Restore trail clothes")) ||
                !Go(TEXT("Save as outfit"))) return Fail(TEXT("save second set"));
            break;
        case 87: Name(TEXT("Harbour")); break;
        case 88:
            if (!Go(TEXT("Wear & return"))) return Fail(TEXT("wear harbour"));
            break;
        case 89:
        case 93:
        {
            const bool Packed=Phase==93;
            Identity::FProfile Disk;
            FString Raw;
            if (HUD->IsFieldMenuOpen() || PC->IsPaused() || Items.Num()!=2 ||
                Items[0].Name!=TEXT("Heath") || Items[1].Name!=TEXT("Harbour") ||
                !Identity::FProfile::Load(Fit->Path,Disk,Raw) || Disk.Player!=First || Raw!=Profile.Encode() ||
                !Disk.Previous.IsSet()) return Fail(TEXT("switch readback"));
            auto Expected=Identity::FLook::Preset(1);
            auto Prior=Expected;
            Expected.Dress(Items[Packed ? 0 : 1].Clothes);
            Prior.Dress(Items[Packed ? 1 : 0].Clothes);
            if (Disk.Active!=Expected || Disk.Previous.GetValue()!=Prior || State->Worn!=(Packed ? 6 : 7) ||
                IsValid(Carrier->Pack)!=Packed || Clothes->HasPackContact()!=Packed || IsValid(Fit->Headwear)!=Packed ||
                Clothes->Tunic->IsVisible()==Packed || Clothes->Appearance.SkinTone!=Identity::Options(Identity::Skin)[2].Tint)
                return Fail(TEXT("switch layers and face"));
            UE_LOG(LogTemp,Display,TEXT("IW01 switched pack=%d saved=%d worn=%d"),Packed,Items.Num(),State->Worn);
            if (Packed)
            {
                UE_LOG(LogTemp,Display,TEXT("IW01 PASS saved outfit switch twice, same player and face, previous look on disk"));
                FPlatformMisc::RequestExit(false);
                return false;
            }
            Input(EKeys::F10,true);
            break;
        }
        case 90:
            Input(EKeys::F10,false);
            if (!Go(TEXT("Wardrobe")) || !Go(TEXT("My outfits")) || !Go(TEXT("Outfit")) ||
                IsValid(Carrier->Pack) || !Clothes->Tunic->IsVisible()) return Fail(TEXT("browse without wearing"));
            break;
        case 91: Shot(TEXT("Choose-Heath")); break;
        case 92:
            if (!Go(TEXT("Wear & return"))) return Fail(TEXT("wear heath"));
            break;
        case 40: Input(EKeys::F10,true); break;
        case 41:
            Input(EKeys::F10,false);
            if (!Go(TEXT("Wardrobe")) || !Go(TEXT("Appearance"))) return Fail(TEXT("wet portrait"));
            break;
        case 42: Shot(TEXT("Rain-front")); break;
        case 43:
            for (int I=0; I<6; ++I) if (!Go(TEXT("Rotate"))) return Fail(TEXT("wet right"));
            break;
        case 44: Shot(TEXT("Rain-right")); break;
        case 45:
            for (int I=0; I<12; ++I) if (!Go(TEXT("Rotate"))) return Fail(TEXT("wet left"));
            break;
        case 46: Shot(TEXT("Rain-left")); break;
        case 47:
            Key(EKeys::Escape);
            if (!Go(TEXT("My outfits")) || !Go(TEXT("Outfit")) || !Go(TEXT("Try on")) ||
                !Clothes->Tunic->IsVisible() || Clothes->Portrait->GetNumChildrenComponents())
                return Fail(TEXT("later outfit"));
            break;
        case 48: Shot(TEXT("Rain-harbour")); break;
        case 49:
            Key(EKeys::Escape);
            Key(EKeys::Escape);
            Key(EKeys::Escape);
            // Both routes must reach the same closed-book assertions.
            // Phase 50 belongs to the fresh fitting's rear inspection.
            Phase=36;
            return true;
        case 36:
            if (HUD->IsFieldMenuOpen() || PC->IsPaused() || Clothes->Tunic->IsVisible() || State->Worn!=6 ||
                !IsValid(Carrier->Pack) || !Clothes->HasPackContact() ||
                !Clothes->Portrait->GetNumChildrenComponents()) return Fail(TEXT("discard"));
            UE_LOG(LogTemp,Display,TEXT("IW01 PASS restart=%d travel=%.1f steps=%d"),Restart,
                FVector::Dist2D(Pawn->GetActorLocation(),Start),Clothes->ClothSteps);
            FPlatformMisc::RequestExit(false);
            return false;
        default:
            return Fail(TEXT("unexpected review step"));
    }
    ++Phase;
    return true;
}
#endif
