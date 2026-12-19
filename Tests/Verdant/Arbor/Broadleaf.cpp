// Offline only. Feed ordered (parent, hex id) pairs from the survey.
#include "../../../Source/UnwrittenLands/Verdant/Arbor/Broadleaf.h"
#include <iostream>

int main()
{
    using namespace Verdant::Arbor::Stand;
    for (const auto& M : Broadleaf)
    {
        const auto* P=Find(M.Code);
        const auto* A=MeshFor(M.Code);
        if (!P || !A || P->Intent!=Collision::ExistingProxy || !M.Slot || CrownFor(M.Code,0)) return 1;
        for (const auto& N : Broadleaf)
            if (&M!=&N && ((N.Code==M.Code && N.Slot==M.Slot) ||
                std::string_view(N.Name)==M.Name)) return 2;
        std::cout<<M.Code<<" "<<M.Slot<<" "<<M.Name;
        for (auto t : M.Triangles) std::cout<<" "<<t;
        for (int x : A->MinCm) std::cout<<" "<<x;
        for (int x : A->MaxCm) std::cout<<" "<<x;
        std::cout<<" "<<P->CrownM<<" "<<P->ClearanceM<<"\n";
    }
    std::uint32_t form=0;
    std::uint64_t id=0;
    while (std::cin>>std::dec>>form>>std::hex>>id)
    {
        if (!id || !Find(form)) return 3;
        const auto* M=CrownFor(form,id);
        std::cout<<std::hex<<id<<" "<<(M ? M->Name : "-")<<"\n";
    }
    return std::cin.eof() ? 0 : 4;
}
