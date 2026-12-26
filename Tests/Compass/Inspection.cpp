#include "../../Source/UnwrittenLands/Compass/Inspector.h"
#include <cassert>
using namespace Compass;
static Definition Make(Id id,Privacy privacy=Privacy::Ordinary){Definition d;d.Id=std::move(id);d.Owner="NativeOwner";d.Category=d.Id.rfind("Graphics.",0)==0?"Graphics":"Private";d.Label=d.Id;d.Description="Actual setting";d.Increase="Enable";d.Decrease="Disable";d.Recommendation="Default";d.Cost="Unknown";d.Classification=privacy;if(privacy!=Privacy::Ordinary){d.Portable=false;d.PresetEligible=false;d.LockEligible=false;}return d;}
int main(){
    Registry r;assert(r.Add(Make("Graphics.Rays")));assert(r.Add(Make("Graphics.Lights")));assert(r.Add(Make("Device.LocalOnly",Privacy::LocalOnly)));assert(r.Add(Make("Privacy.Consent",Privacy::Consent)));assert(r.Add(Make("Private.Secret",Privacy::Secret)));assert(r.Seal());
    unsigned calls=0,privateReads=0;Adapter a;a.Read=[&](const Id& id)->std::optional<Value>{++calls;if(id=="Device.LocalOnly"||id=="Privacy.Consent"||id=="Private.Secret")++privateReads;return Value(true);};a.Requested=a.Read;
    Adapters owners{{"NativeOwner",a}};Profile profile;profile.Key="local";profile.Label="Local";Context context;context.ProfileId=profile.Key;
    Session session(r,owners,profile,context);assert(!Inspection::Inspect(r,session,"",true).Authorized&&calls==0);
    context.Developer=true;session.UpdateContext(context);assert(!Inspection::Inspect(r,session,"",false).Authorized&&calls==0);
    auto view=Inspection::Inspect(r,session,"",true,1);assert(view.Authorized&&view.Rows.size()==1&&view.Matching==3&&privateReads==0);
    auto display=Inspection::Inspect(r,session,"graphics",true,2);assert(display.Rows.size()==2&&display.Rows[0].Effective&&calls>0&&privateReads==0);
    auto local=Inspection::Inspect(r,session,"Device",true);assert(local.Rows.size()==1&&local.Rows[0].MetadataOnly&&!local.Rows[0].Effective&&privateReads==0);
    auto hidden=Inspection::Inspect(r,session,"Privacy",true);assert(hidden.Rows.empty()&&privateReads==0);
}
