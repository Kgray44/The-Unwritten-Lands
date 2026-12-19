#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class USceneComponent;
namespace Ingenuity::Reel { struct Report; }

namespace Tether
{
enum class ERefitPiece : uint8 { None, Cover, Driver, Driven, Drum, Cord, Load };

// One local view owned by the existing Workshop session. No input, energy,
// inventory or permission is transferred by displaying or picking a part.
class FRefitTable
{
public:
    FRefitTable();
    ~FRefitTable();
    FRefitTable(const FRefitTable&) = delete;
    FRefitTable& operator=(const FRefitTable&) = delete;
    bool Build(USceneComponent* Root, UMaterialInterface* Finish, const FTransform& StationFrame,
        const Ingenuity::Reel::Report& Installed);
    // PaidM is the line still out on the marked track. A fresh trial starts
    // at TrialM. Seconds advances presentation only.
    bool Present(const Ingenuity::Reel::Report& Shown, bool Open, double PaidM, double Seconds);
    // One call by the host after a successful TryLoad publication. No quotes.
    void Trial(const Ingenuity::Reel::Report& Run);
    ERefitPiece Pick(FVector Eye, FVector Direction) const;
    FVector Centre(ERefitPiece Piece) const;
    void Clear();

private:
    struct FLayout;
    TUniquePtr<FLayout> Layout;
};
}
