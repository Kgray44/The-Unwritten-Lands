#pragma once
#include "Composer.h"
#include "Slide.h"

namespace Ingenuity::Forge
{
// Animate the actual blade, not a duplicate switch. Contact follows the
// jaws near the closed stop. Only Composer may change circuit topology.
struct Knife
{
    Slide Blade;
    std::uint32_t Id=0,Revision=0;
    bool Goal=false,Pending=false;

    void Press(Composer& C)
    {
        if (C.Holding || C.Lead.A || C.Draft.Count || !C.Focus() || C.Built.Parts[C.Active].Type!=Kind::Switch)
        { C.Note="Select a fitted switch";return; }
        const auto& P=C.Built.Parts[C.Active];
        if (!WireDetail::Accessible(P)) { C.Note="Seat switch against the plate"; return; }
        if (Id!=P.Id || Revision!=C.Revision)
        {
            Id=P.Id; Revision=C.Revision;
            Blade={double(P.Closed),0.};
            Goal=P.Closed;
        }
        Goal=!Goal;
        Pending=true;
        C.Note=Goal ? "Closing switch" : "Opening switch";
    }

    bool Tick(Composer& C,double Seconds)
    {
        // A late frame can span contact closure. Commit each old load
        // first. Only the next 120 Hz step may consume the new topology.
        if (!C.Power.Turning && !C.Power.Electric)
        {
            if (!C.Power.CellId || !C.Network.Valid || C.Power.Trip) { Advance(C,Seconds); return true; }
            // An idle switch can wake an independent load partway through a frame.
            C.Power.Electric=true;
        }
        return C.Power.Advance(C.Built,C.Network,Seconds,[&](double Dt)
        {
            const bool Same=Pending && Revision==C.Revision;
            C.SenseLimit();
            if (Same) Revision=C.Revision;
            Advance(C,Dt);
            // Carry the frame remainder even while the jaws are still open.
            if (Pending && C.Power.CellId && !C.Power.Trip) C.Power.Electric=true;
        });
    }

    bool Advance(Composer& C,double Seconds)
    {
        if (!Pending) return false;
        if (C.Focus()!=Id || C.Revision!=Revision || C.Holding || C.Draft.Count || C.Lead.A)
        {
            *this={};
            C.Note="Switch travel interrupted";
            return true;
        }
        Blade.To(double(Goal),23.,Seconds);
        const bool Closed=C.Built.Parts[C.Active].Closed;
        const bool Contact=Closed ? Blade.At>.93 : Blade.At>=.97;
        if (Contact!=Closed && Contact==Goal)
        {
            C.ThrowSwitch();
            if (Revision==C.Revision) Goal=Closed;
            Revision=C.Revision;
        }
        Pending=Blade.Moving(double(Goal));
        return true;
    }
};
}
