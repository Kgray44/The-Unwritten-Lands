#pragma once
#include "WorldPreview.h"
#include "ProvincePreview.h"

namespace WayfinderII
{
// Game thread, after reacquiring the still-retained ticket. Supplying the
// worker receipt itself in lieu of the retained draft would skip validation.
// On failure, return the ticket to Ready as well, so the sheet releases it.
template<class Ground>
void DeliverProvince(FPreviewReady Ready,uint64 Ticket,const ProvincePreview& Image,
    const Verdant::Province::Chart& Chart,const Ground& Land,uint32 Version,
    TOptional<FVector2D> ValidatedArrival)
{
    check(IsInGameThread());
    FWorldPreview Page;
    Page.Ticket=Ticket;
    if (!Ticket || !SameProvince(Image.Receipt,Chart,Land,Version) ||
        !Detail::AttachSurvey(Page,Image,Image.Receipt,ValidatedArrival))
    {
        Ready(MoveTemp(Page),TEXT("The survey changed. Try a new landscape."));
        return;
    }
    Ready(MoveTemp(Page),FString());
}
}
