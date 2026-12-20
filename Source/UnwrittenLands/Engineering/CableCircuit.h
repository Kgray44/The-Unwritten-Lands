#pragma once
#include "CableEnds.h"

namespace Ingenuity::Forge::Cable
{
// A routed run has already passed its own clearance checks. Submit these
// measured cuts directly to the electrical host. Layout::LengthM fits a
// different physical shape (a single free lead with two fixed boots).
// Empty and one-ended conductors stay on Ends for inspection and editing.
template<class Owner>
bool Collect(const Ends& E,const Layout& L,Owner& Host,std::array<Wire,6>& Out,int& Count)
{
    if (!E.Check(E.Seen(),L,Host)) return false;
    std::array<Wire,6> Wires{};
    int Used=0;
    for (int Number=1;Number<=E.Count();++Number)
    {
        const auto& A=*E.Read(0,Number);
        const auto& B=*E.Read(1,Number);
        if (!A.PartId || !B.PartId) continue;
        Wires[Used++]={0,A.PartId,B.PartId,A.Pin,B.Pin,E.CutCm(Number),E.Gauge(Number)};
    }
    Out=Wires;
    Count=Used;
    return true;
}
}
