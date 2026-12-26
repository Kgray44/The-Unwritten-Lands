#include "../../Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Contract.h"
#include "../../Source/UnwrittenLands/WildwoodStudio/BermudaSharedSeatAtlas.h"
#include <cassert>
#include <cstdio>
using namespace WildwoodStudio::HanamiPreview02;
namespace G=WildwoodStudio::Ecology::BermudaSharedSeatAtlas;
static_assert(Admit({Owner03,GroundGuildCandidate,true,true,true,true,false,false,true,true})==GroundGuildCandidate);
static_assert(Admit({Owner03,GroundGuildCandidate,true,true,true,true,true,false,true,true})==Off);
static_assert(Admit({Owner03,GroundGuildCandidate,true,true,true,true,false,false,true,false})==Off);
static_assert(Admit({Owner03,GroundGuildCandidate,true,true,true,true,false,false,false,true})==Off);
static_assert(Admit({Owner03,GroundGuildCandidate,true,true,true,true,false,true,true,true})==Off);
static_assert(Admit({Owner03,Composed,true,true,true,true,false,false,true,true})==Off);
static_assert(Admit({Owner,GroundGuildCandidate,true,true,true,true,false,false,true,true})==Off);
static_assert(Admit({Owner,Composed,true,true,true,true,false,false,true,true})==Composed);
int main(){
    G::OwnerUploadLease R{9,7,3,3,true,true,false};
    assert(!G::CommitOwnerUpload(R,6,9)&&!G::CommitOwnerUpload(R,7,8)&&G::CommitOwnerUpload(R,7,9)&&!G::CommitOwnerUpload(R,7,9));
    for(unsigned I=0;I<3;++I){G::OwnerUploadLease L{9,7,3,3,true,true,false};if(I==0)L.ResourceValidated=false;if(I==1)L.FenceComplete=false;if(I==2)L.VerifiedRoots=2;assert(!G::CommitOwnerUpload(L,7,9));}
    G::RowLease Fixture{9,7,3,3,false,false};assert(!G::Commit(Fixture,7,9));Fixture.GPUVerified=true;assert(G::Commit(Fixture,7,9));
    std::puts("ACTUAL_PREVIEW03_OWNER_POLICY_AND_DISTINCT_UPLOAD_LEASE_PASS_SOURCE_ONLY");
}
