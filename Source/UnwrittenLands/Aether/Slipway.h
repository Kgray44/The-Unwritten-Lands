#pragma once
#include <string>
#include <string_view>
#include "Custody.h"
#include "LiftShop.h"
#include "../Quartermaster/CargoJourney.h"
#include "../Quartermaster/MaterialClaims.h"

namespace Aether {
// Private bank study. One surveyed ForestToBench lot per journal.
// Membership and mass live in the same PackGraph as the rest of the bank.
struct Slipway {
    enum Step { Empty, Surveyed, Sling, Bench, Sawn, Carved, Ready, Mounted };
    Step step=Empty;
    LiftShop shop;
    Quartermaster::MaterialClaims claims{};
    Quartermaster::CargoJourney journey{};
    std::array<Quartermaster::ItemHistory,8> provenance{};
    bool check=false,stout=false;
    double yawInertia=0;
    double handlingJ=0;
    Id sawLoss=0,bladeLoss=0;

    static bool action(std::string_view c);
    bool make(const std::string& c,Custody& stock,Id seed);
    bool intact(const Custody& stock)const;
    double kilograms(const Custody& stock)const;
    std::string report(const Custody& stock)const;
};
}
