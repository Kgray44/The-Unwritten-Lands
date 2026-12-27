#pragma once

#include "CoreMinimal.h"
#include "JournalRecord.h"

class SWayfinderMenu;
class FWayfinderSession;
struct FFieldPrint;

namespace Headway
{
struct FJournalState;

// These calls belong in the existing menu. No standalone HUD, input binding,
// save subsystem, world tick or new public discovery route.
struct FJournal
{
    static void OfferIndex(SWayfinderMenu& Menu);
    static void OfferPrint(SWayfinderMenu& Menu,const FFieldPrint& Shot);
    static void Build(SWayfinderMenu& Menu);
    static void Compose(SWayfinderMenu& Menu);
    static bool Preview(SWayfinderMenu& Menu,const FKeyEvent& Event);
    static void Back(SWayfinderMenu& Menu);

    // Game thread, from the owner of committed Echoes history only. Also works
    // with the book closed. No pop-up, menu open or automatic choice of page.
    static bool Deliver(FWayfinderSession& Session,const std::string& EventId,
        TFunctionRef<std::optional<Observation>(const std::string&,const Scope&)> Lookup);

private:
    static void Enter(SWayfinderMenu& Menu,const FFieldPrint* Shot);
    static void Reopen(SWayfinderMenu& Menu,bool Compare=false);
    static void Write(SWayfinderMenu& Menu,bool Planning=false);
    static void Save(SWayfinderMenu& Menu);
    static void Leave(SWayfinderMenu& Menu);
    static void Type(SWayfinderMenu& Menu,bool Erase);
};
}
