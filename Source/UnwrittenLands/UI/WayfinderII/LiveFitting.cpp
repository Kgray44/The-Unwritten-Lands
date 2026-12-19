#include "../WayfinderMenu.h"

// Optional seams may still exist in specialists' isolated worktrees.
// The integrated target must not silently lose these player controls.
#if !__has_include("../../Homestead/HomeIntent.h") || !__has_include("../../Engineering/FieldDevices.h") || \
    !__has_include("../../Engineering/WindwardWorkshop.h") || !__has_include("../../Engineering/Spatial.h") || \
    !__has_include("../../Equipment/FieldAccess.h") || !__has_include("../../Equipment/ReelHost.h") || \
    !__has_include("../../Tether/RefitTable.h") || !__has_include("../../Wildlife/LivingWilds.h")
#error Incomplete Wayfinder gameplay dependencies
#endif
#include "Fitting.h"
#include "FittingLayout.inl"

void SWayfinderMenu::OfferFitting()
{
    // The creator is a required part of the ordinary game. A missing adapter
    // must fail compilation instead of silently shipping the row editor.
    using namespace WayfinderII;
    if (Session->FrontDoor) return;
    const auto* Args=FCommandLine::Get();
    if (FParse::Param(Args,TEXT("LegacyWardrobe")) || FParse::Param(Args,TEXT("IdentityReview")) ||
        FParse::Param(Args,TEXT("BookRoute")))
    {
        UE_LOG(LogTemp,Display,TEXT("Wayfinder diagnostic WardrobeEntry"));
        WardrobeEntry();
        return;
    }
    {
        Add(TEXT("Wardrobe"),[this]{
            if (LiveFitting) return;
            auto* PC=Session->PC.Get();
            if (!PC || !Session->HUD.IsValid()) return;
            if (!SFitting::Available(PC))
            {
                using EReason=Identity::ECreatorResult;
                FString Why=TEXT("Wardrobe unavailable. Finish your current action and try again.");
                if (!UFreeGazeCamera::Find(PC)) Why=TEXT("Wardrobe needs the standard explorer camera. Use the normal game launcher.");
                else switch (Identity::FCreatorFitting::Availability(PC))
                {
                case EReason::ThirdPersonRequired: Why=TEXT("Switch to third person with ")+PC->KeyLabel(EKeys::V)+TEXT(" and reopen Wardrobe."); break;
                case EReason::Unreadable: Why=TEXT("Your wardrobe file could not be read. It has been left untouched."); break;
                case EReason::CameraInUse: Why=TEXT("Stow the camera and reopen Wardrobe."); break;
                case EReason::Pending: Why=TEXT("Waiting for your previous look to be confirmed."); break;
                default: break;
                }
                UE_LOG(LogTemp,Display,TEXT("Wayfinder fitting unavailable %s"),*Why);
                auto HUD=Session->HUD;
                HUD->CloseFieldMenu();
                if (HUD.IsValid()) HUD->Notify(Why);
                return;
            }
            const double BeginSeconds=FPlatformTime::Seconds();
            ++Generation;
            auto Back=TFunction<void()>([Weak=SharedThis(this).ToWeakPtr()]{
                if (const auto Parent=Weak.Pin())
                {
                    Parent->LiveFitting=false;
                    Parent->ChildSlot.Padding(0);
                    Parent->Show(EFieldPage::Home,Parent->HomeRow);
                    Parent->FocusMenu();
                }
            });
            const auto Creator=SNew(SFitting,Session.ToSharedRef(),Back);
            ChildSlot.HAlign(HAlign_Fill).VAlign(VAlign_Fill).Padding(0)[ Creator ];
            LiveFitting=true;
            if (!Creator->Start())
            {
                Back();
                Session->HUD->Notify(TEXT("Could not begin fitting. Try again on open ground."));
            }
            else UE_LOG(LogTemp,Display,TEXT("Wayfinder opened SFitting setupMs=%.3f"),(FPlatformTime::Seconds()-BeginSeconds)*1000.);
        },TEXT("Appearance & outfits"));
        Rows.Last().Hint=TEXT("Try a look, turn to inspect the fit and keep an outfit for later.");
    }
}
