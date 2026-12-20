#pragma once
#include "Verdant/Relics/Bodies.h"
#include <cassert>
#include <fstream>
#include <iomanip>
#ifdef NDEBUG
#error Enable checks before exporting the body fixture
#endif

// Separate test output. Never reuse the original 83-row Segments.txt.
inline void ExportFittedBodies()
{
    namespace B=Verdant::Relics::Bodies;
    static_assert(B::OverturnBody.Count==56 && B::MapleBody.Count==33 && B::ArchBody.Count==20);
    std::ofstream out("Tests/Verdant/Relics/Build/A33/Segments3302.txt");
    assert(out);
    out<<std::setprecision(17);
    for (const unsigned code:{451u,452u,454u})
    {
        assert(B::Covered(code));
        for (const auto& c:B::For(code)->All())
            out<<code<<" "<<c.A.X<<" "<<c.A.Y<<" "<<c.A.Z<<" "<<c.B.X<<" "<<c.B.Y<<" "<<c.B.Z<<" "<<c.Radius<<"\n";
    }
    out.close();
    assert(out);
}
