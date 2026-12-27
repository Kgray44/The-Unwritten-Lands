// Compile-only. Instantiate the fitting group against the active UE headers
// and the ordinary fitting factories' argument types. No viewport or travel.
#include "CoreMinimal.h"
#include "Tailor/Swatches.h"
#include "Tailor/NativeHarness.h"
#include "UI/WayfinderII/FieldInk.h"

namespace Tailor::NativeCheck
{
using ButtonFactory=TFunctionRef<TSharedRef<SWidget>(WayfinderII::FitKey,FString,TFunction<void()>,
    bool,TArray<FLinearColor>,bool,TSharedPtr<SWidget>)>;
using TextFactory=TFunctionRef<TSharedRef<SWidget>(FString,FLinearColor,int)>;

TSharedRef<SWidget> Build(const TryOn& Draft,TConstArrayView<FNamedBath> Palette,
    const Quote& Seen,Advice Fit,bool Shown,SwatchKeys& Keys,const WayfinderII::FFieldInk& Ink,
    ButtonFactory Button,TextFactory Text,TFunction<void(Action,Bath,const Quote&)> Dispatch)
{
    return FittingGroup(Draft,Palette,Seen,Fit,Shown,Keys,Ink,Button,Text,MoveTemp(Dispatch));
}
}
