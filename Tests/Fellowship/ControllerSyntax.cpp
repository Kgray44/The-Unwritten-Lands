// MSVC /Zs with the installed engine and existing project-generated includes.
// No Unreal process, reflection generation, linking or module registration.
#include "../../Source/UnwrittenLands/Fellowship/ControllerVisit.h"

void FellowshipControllerSyntax(AHorizonController& PC,Fellowship::FControllerVisit& Endpoint,
                                 TSharedPtr<Fellowship::Visit> Principal,
                                 TSharedPtr<Fellowship::IVisitHost> Host,Fellowship::Descriptor Seen)
{
    using namespace Fellowship;
    if (Endpoint.Start(PC,{1,2,7},Principal,Host,100)==Admission::Waiting &&
        Endpoint.Present(Endpoint.Id(),Seen)==Admission::Ready && Endpoint.MaySpawn())
    {
        Endpoint.Admit();
        Endpoint.Submit(Endpoint.Id(),{Action::Observe,1,Seen.Generation,500,11});
    }
    Endpoint.Close();
}
