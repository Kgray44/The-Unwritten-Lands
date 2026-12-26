#include "../../Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Contract.h"
using namespace WildwoodStudio::HanamiPreview02;
static_assert(Transformation==399&&TransformationControl==257&&Composed==15&&Control==1);
static_assert(UsesMeso(Control)&&UsesMeso(Composed)&&!UsesMeso(Transformation)&&!UsesMeso(TransformationControl));
constexpr Request FixtureRequest(Mask m){return {Fixture,m,true,true,true,true,true,false,true,false};}
constexpr Request OwnerRequest(Mask m){return {Owner,m,true,true,true,true,false,false,true,true};}
static_assert(Admit(FixtureRequest(Transformation))==Transformation);
static_assert(Admit(FixtureRequest(TransformationControl))==TransformationControl);
static_assert(Admit(OwnerRequest(Transformation))==Off&&Admit(OwnerRequest(TransformationControl))==Off);
static_assert(Admit(OwnerRequest(Composed))==Composed);
static_assert(MeadowGeographyControl==518&&MeadowGeographyCandidate==1542);
static_assert(Admit(FixtureRequest(MeadowGeographyControl))==MeadowGeographyControl&&Admit(FixtureRequest(MeadowGeographyCandidate))==MeadowGeographyCandidate);
static_assert(Admit(OwnerRequest(MeadowGeographyControl))==Off&&Admit(OwnerRequest(MeadowGeographyCandidate))==Off);
static_assert(!UsesMeso(MeadowGeographyControl)&&!UsesMeso(MeadowGeographyCandidate));
static_assert(Admit(FixtureRequest(MeadowGeographyCandidate|PhysicalRelief))==Off&&Admit(FixtureRequest(MeadowGeographyCandidate|ForestHummocks))==Off);
static_assert(NextGroupPhase(MeadowGeographyCandidate,GroupPhase::Long)==GroupPhase::None);
static_assert(Admit(FixtureRequest(Transformation|16u))==Off);
static_assert(NextGroupPhase(Transformation,GroupPhase::Long)==GroupPhase::Geography);
static_assert(NextGroupPhase(TransformationControl,GroupPhase::Long)==GroupPhase::Forest);
static_assert(NextGroupPhase(Transformation,GroupPhase::Geography)==GroupPhase::Forest);
constexpr bool Pacing(){
 bool next=true;unsigned d=0,p=0;
 for(unsigned i=0;i<200;++i){const auto turn=SelectFloorTurn(true,next);if(turn.Dense==turn.Petals)return false;d+=turn.Dense;p+=turn.Petals;}
 if(d!=100||p!=100)return false;
 for(unsigned i=0;i<100;++i){const auto turn=SelectFloorTurn(false,next);if(turn.Dense||!turn.Petals)return false;}
 return next;
}
static_assert(Pacing());
int main(){return 0;}
