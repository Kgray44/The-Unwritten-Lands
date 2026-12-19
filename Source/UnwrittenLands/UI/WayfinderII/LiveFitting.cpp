#include "../WayfinderMenu.h"

#if __has_include("../../Identity/CreatorFitting.h")
#include "Fitting.h"
#include "FittingLayout.inl"
#endif

void SWayfinderMenu::OfferFitting()
{
#if __has_include("../../Identity/CreatorFitting.h")
    using namespace WayfinderII;
    if (!Session->FrontDoor && !FParse::Param(FCommandLine::Get(),TEXT("LegacyWardrobe")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("IdentityReview")) &&
        !FParse::Param(FCommandLine::Get(),TEXT("BookRoute")) && SFitting::Available(Session->PC.Get()))
    {
        Add(TEXT("Wardrobe"),[this]{
            if (LiveFitting || !SFitting::Available(Session->PC.Get())) return;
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
            if (!Creator->Start()) Back();
        },TEXT("Appearance & outfits"));
        Rows.Last().Hint=TEXT("Try a look, turn to inspect the fit and keep an outfit for later.");
        return;
    }
#endif
    WardrobeEntry();
}
