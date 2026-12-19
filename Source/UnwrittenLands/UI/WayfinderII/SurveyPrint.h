#pragma once
#include "../../Equipment/FieldAtlas.h"
#include "../../Equipment/FieldCamera.h"

// Private album lookup used only by the selected survey page.
namespace WayfinderII
{
struct FSurveyPrint
{
    TOptional<FBlake3Hash> Hash;
    TOptional<FFieldPrint> Lens;
    TOptional<FieldAtlas::FFrame> Preview;
    FDateTime Modified;
};
FSurveyPrint ReadSurveyPrint(const FString& Folder,const FString& Collection,const FString& Leaf,
    const FGuid& Id,const std::atomic<bool>& Cancel);
}
