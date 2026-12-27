#pragma once

#include "CoreMinimal.h"
#include "ExplorerReading.h"

class ACharacter;
class UProceduralMeshComponent;

// One transient, blank book per reader. Three rigid pieces share a hinge.
// No collision, tick, input, replication or source of journal data.
struct FExplorerBook
{
    FGuid Ticket;
    double SeatStart=-1.;
    ExplorerReading::Cue Cue;
    float Turn=-1.f;
    double Reach=0.;
    TWeakObjectPtr<UProceduralMeshComponent> Parts[3];

    bool Build(ACharacter& Walker);
    void Place(const FQuat& Surface,const FVector& Palm,const ExplorerReading::Book& Book,double Blend,double Page);
#if WITH_EDITOR
    double ContactGap(int32 Side,double Pinch,const FVector& Centre) const;
#endif
    void Hide();
    void Remove();
    bool Ready() const;
};
