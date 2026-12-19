#pragma once
#include "Verdant/Ecoregions/Traverse.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

namespace R=Verdant::Ecoregions::Traverse;
namespace J=Verdant::CoveSelection;
namespace E=Verdant::Ecoregions;
#define EXPECT_V15(expr) do { if (!(expr)) { std::printf("FAIL %d %s\n",__LINE__,#expr); std::exit(1); } } while(false)

inline R::Trees Parents(const R::V::World& W,const std::string& Folder)
{
    const char* Name=W.Digest==J::Wildwood.Digest?"Wildwood":W.Digest==J::Corrie.Digest?"Corrie":"Ridge";
    std::ifstream Input(Folder+"/"+Name+"Mixed.csv");
    std::string Row;
    EXPECT_V15(std::getline(Input,Row));
    R::Trees T;
    while (std::getline(Input,Row))
    {
        std::replace(Row.begin(),Row.end(),',',' ');
        std::istringstream Fields(Row);
        Verdant::Wildwood::Stem P{};
        EXPECT_V15(Fields>>P.Id>>P.Form>>P.X>>P.Y>>P.Z>>P.Scale>>P.Yaw);
        EXPECT_V15(T.Add(P));
    }
    EXPECT_V15(Input.eof() && T.Freeze(W));
    std::printf("%08x parents %zu %016llx\n",W.Digest,T.Count(),(unsigned long long)T.Snapshot());
    EXPECT_V15(R::Signed(W,T));
    return T;
}
