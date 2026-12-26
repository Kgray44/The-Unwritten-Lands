#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <cstdio>
namespace A=WildwoodStudio::ForestArt;
namespace R=WildwoodStudio::HanamiBeachRose;
static A::Site Ground(){A::Site S;S.Valid=true;S.NormalZ=1.;S.Moisture=.60;S.Exposure=.66;S.CanopyPotential=.72;S.RockPotential=.10;S.DrainageDistanceM=5.;S.Biome.Active=true;S.Biome.HanamiFloor=.95;S.Biome.Shrub=1.;return S;}
int main(){
    static_assert(R::Forms==4&&R::NativeBones[0]==553&&R::NativeBones[3]==260&&R::NativeBranchParents[0]==99&&R::PerNearTileCap==4);
    assert(A::Variants(A::Role::BeachRose)==4&&!A::Mature(A::Role::BeachRose));
    auto G=Ground();assert(R::Habitat(G,.76,.86));assert(!R::Habitat(G,.30,.86)&&!R::Habitat(G,.99,.86));G.Wet=true;assert(!R::Habitat(G,.76,.86));G=Ground();G.Biome.HanamiFloor=.30;assert(!R::Habitat(G,.76,.86));G=Ground();G.DrainageDistanceM=1.;assert(!R::Habitat(G,.76,.86));G=Ground();G.Biome.Shrub=0.;assert(!R::Habitat(G,.76,.86));
    // SIMULATED future approved profiles. No actual native approvals in source.
    const R::Form F{true,-.34,.34,-.36,.36,-.004,.846,.06,.10,.004};assert(F.Valid());auto Held=F;Held.Approved=false;assert(!Held.Valid());
    assert(R::Fits(F,1.44,1.86,1.068,1.,.20));assert(!R::Fits(F,.60,1.86,1.068,1.,.20));assert(!R::Fits(F,1.44,.60,1.068,1.,.20));assert(!R::Fits(F,1.44,1.86,.70,1.,.20));assert(!R::Fits(F,1.44,1.86,1.068,1.,.08));assert(!R::Fits(Held,1.44,1.86,1.068,1.,.20));
    A::CrownMetrics M;M.CC0Production=true;M.Yoshino=true;M.HanamiSpringHabitatV8=true;M.Scans[unsigned(A::Role::ShrubMiddle)][0]={1.43565567,1.85680443,1.06835803}; // genuine prior fresh native CC0 shrub_c dimensions
    const auto Sample=[](double,double){return Ground();};const auto Clear=[](const A::Placement&){return true;};
    unsigned Total=0,Skipped=0;for(int Y=-3;Y<=3;++Y)for(int X=-3;X<=3;++X){
        A::TilePlan Before;Before.X=X;Before.Y=Y;
        for(int I=0;I<16;++I){A::Placement P;P.Id=A::Key(X*16+I,Y,71,9);P.AssemblyId=P.ParentId=P.Id^99u;P.Group=A::Assembly::RiverShelf;P.Kind=I%4?A::Role::ShrubMiddle:A::Role::Grass;P.Interaction=A::Contact::Rooted;P.Variant=0;P.X=16.*X+2.+4.*(I%4);P.Y=16.*Y+2.+4.*(I/4);P.HeelRadiusM=.20;P.EmbedM=.004;P.Z=-.004;P.Yaw=.13*I;Before.Items.push_back(P);}
        auto Disabled=Before;A::ApplyBeachRose(Disabled,291,Sample,Clear,M,{},{});assert(Disabled.Items==Before.Items&&Disabled.BeachRoseCount==0);
        auto Trial=M;Trial.BeachRoseTrial=true;Trial.BeachRoseForms[1]=F;Trial.BeachRoseForms[3]=Held;
        auto Replaced=Before,Repeat=Before;A::ApplyBeachRose(Replaced,291,Sample,Clear,Trial,{},{});A::ApplyBeachRose(Repeat,291,Sample,Clear,Trial,{},{});
        assert(Replaced.Items==Repeat.Items&&Replaced.Items.size()==Before.Items.size()&&Replaced.BeachRoseCount<=R::PerNearTileCap);
        for(std::size_t I=0;I<Before.Items.size();++I){const auto& Old=Before.Items[I];const auto& New=Replaced.Items[I];
            if(New.Kind!=A::Role::BeachRose){assert(New==Old);++Skipped;continue;}
            assert(Old.Kind==A::Role::ShrubMiddle&&New.Variant==1&&New.Scale==1.&&New.Id==Old.Id&&New.AssemblyId==Old.AssemblyId&&New.ParentId==Old.ParentId&&New.X==Old.X&&New.Y==Old.Y&&New.Yaw==Old.Yaw&&New.HeelRadiusM==Old.HeelRadiusM&&New.Interaction==A::Contact::Rooted&&New.OriginalVisualRole==Old.Kind&&New.OriginalVisualVariant==Old.Variant&&New.BeachRoseSeatRadiusM==F.SeatRadius);
            ++Total;
        }
        auto NoRoute=Before;A::ApplyBeachRose(NoRoute,291,Sample,[](const A::Placement&){return false;},Trial,{},{});assert(NoRoute.Items==Before.Items);
        auto Wet=Before;A::ApplyBeachRose(Wet,291,[](double,double){auto S=Ground();S.Wet=true;return S;},Clear,Trial,{},{});assert(Wet.Items==Before.Items);
    }
    assert(Total>0&&Skipped>0);std::printf("HANAMI_BEACH_ROSE_SYNTHETIC signed_tiles=49 stable_native_scale_replacements=%u kept=%u actual_optical=0 actual_native=0\n",Total,Skipped);
}
