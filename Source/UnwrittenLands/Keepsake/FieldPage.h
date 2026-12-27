#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "JournalLink.h"
#include "../Equipment/FieldCamera.h"
#include "../Equipment/FieldAtlas.h"

namespace Keepsake
{
// Local only. Wayfinder supplies a previously verified selected print, the
// current world's full GUID and the current local journal binding. No leaf,
// receipt, sighting, caption, bearing or source resolution enters PageView.
struct FPageDecode
{
    FrameTicket Ticket;
    FieldAtlas::FFrame Pixels;
};

inline TOptional<FPageDecode> ReadPrint(const FrameTicket& Ticket, const Binding& Local,
                                       const FGuid& World, const FFieldPrint& Selected,
                                       const std::atomic<bool>& Stop)
{
    const auto& E = Ticket.Selected;
    const FGuid& IdValue = Selected.PhotoId;
    const Capture Key{IdValue.A,IdValue.B,IdValue.C,IdValue.D};
    if (IsInGameThread() || Stop.load() || !Key || !World.IsValid() || Selected.World != World ||
        E.Entry.Book != Local || E.For.Book != Local || !E.For.Epoch || !E.For.Session ||
        !E.For.Reader || E.Entry.Page != E.For.Page || E.Entry.Revision != E.For.Layout ||
        E.Entry.Picture != Key) return {};
    auto Frame = FieldAtlas::LoadFrame(Selected,Selected.Filename,Selected.ImageHash,&Stop);
    if (!Frame || Stop.load()) return {};
    return FPageDecode{Ticket,MoveTemp(*Frame)};
}

// Only synchronous consumption on the game thread, after a new grant lookup.
// FrameTicket is local. A transport can carry only the approved opaque pixels.
inline const FieldAtlas::FFrame* VisiblePrint(const FrameTicket& Live, const FPageDecode* Loaded)
{
    if (!IsInGameThread() || !Loaded || !Live.Selected.Entry.Picture || Loaded->Ticket != Live) return nullptr;
    const auto& Frame = Loaded->Pixels;
    if (Frame.Size.X <= 0 || Frame.Size.Y <= 0 || Frame.Size.X > FieldAtlas::MaxEdge ||
        Frame.Size.Y > FieldAtlas::MaxEdge || Frame.BGRA.Num() != int64(Frame.Size.X)*Frame.Size.Y*4) return nullptr;
    return &Frame;
}
}
