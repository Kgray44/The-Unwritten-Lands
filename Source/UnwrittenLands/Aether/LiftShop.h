#pragma once
#include <string>
#include <string_view>
#include "Custody.h"
#include "../Artisan/Workshop.h"

namespace Aether {
// Machine progress and component provenance only. All stock and connections
// reside in the current pack. The bank rig remains the sole flight supply.
struct LiftShop {
    Artisan::BatchJob job{};
    std::vector<Quartermaster::ItemHistory> history;
    bool clamped=false,reversed=false,proved=false;
    int pairs=0;
    bool sail=false;
    double crankJ=0,lossJ=0,wireJ=0,brakeJ=0;
    bool active()const{return job.World!=0;}
    static bool action(std::string_view c);
    bool open(Custody& s,Id seed);
    bool intact(const Custody& s)const;
    bool work(const std::string& c,Custody& s);
    std::string report()const;
};
}
