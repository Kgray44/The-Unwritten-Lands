#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <cstdio>
namespace A=WildwoodStudio::ForestArt;
namespace H=WildwoodStudio::HanamiSpringHabitat;
static A::Site Ground(){A::Site S;S.Valid=true;S.NormalZ=1.;S.Moisture=.70;S.Exposure=.38;S.CanopyPotential=.68;S.FernPotential=.65;S.RockPotential=.10;S.DrainageDistanceM=5.;S.Biome.Active=true;S.Biome.HanamiFloor=.95;S.Biome.Shrub=1.;S.Biome.Fern=0.;S.Biome.Grass=1.;return S;}
int main(){
    auto S=Ground();
    assert(!H::Shade(S,.45)&&!H::ShadeGuild(S,.45,0));
    assert(H::ShadeGuild(S,.45,1)&&H::ShadeGuild(S,.45,2)&&H::ShadeGuild(S,.45,3));
    assert(H::ShadeGuild(S,.70,1)&&H::ShadeGuild(S,.70,2)&&H::ShadeGuild(S,.70,3));
    assert(!H::ShadeGuild(S,.80,1)&&!H::ShadeGuild(S,.80,2)&&!H::ShadeGuild(S,.80,3));
    assert(!H::ShadeGuild(S,.10,1)&&H::ShadeGuild(S,.10,2)&&!H::ShadeGuild(S,.10,3));
    S.Moisture=.45;assert(H::ShadeGuild(S,.45,1)&&!H::ShadeGuild(S,.45,3));
    S=Ground();S.Biome.Shrub=0.;S.Biome.Fern=.8;assert(H::ShadeGuild(S,.45,0)&&!H::ShadeGuild(S,.45,1)&&!H::ShadeGuild(S,.45,2)&&!H::ShadeGuild(S,.45,3));
    S=Ground();S.Wet=true;for(unsigned I=0;I<4;++I)assert(!H::ShadeGuild(S,.45,I));
    S=Ground();S.Channel=true;for(unsigned I=0;I<4;++I)assert(!H::ShadeGuild(S,.45,I));
    S=Ground();S.Biome.HanamiFloor=.30;for(unsigned I=0;I<4;++I)assert(!H::ShadeGuild(S,.45,I));
    // Real native fresh LOD0 bounds in metres, exact source variant order.
    // Native receipt SHA256 c1362534edbee0bed23a3eb72486791fca8e23c92b0c52d5eec7b0449eb5fbec.
    const A::ScanDimensions Middle[]={{1.06611439,1.33345547,1.37243566},{.90215836,1.04003971,1.22400510},{1.43565567,1.85680443,1.06835803},{.87778381,.89222008,.99885876}};
    const A::ScanDimensions Fringe[]={{.13586506,.10860004,.19504899},{.14279757,.16642027,.20770247},{.15615089,.16856992,.28044902},{.21784805,.18692018,.27335808}};
    const A::ScanDimensions Nettle[]={{.07728661,.08906330,.13149078},{.06548275,.06616484,.10457506},{.06419258,.04345796,.06256603},{.05972580,.03850907,.02172186},{.10359125,.09005751,.21677492},{.08232342,.09468342,.19272820}};
    for(const auto& D:Middle)for(double Scale:{H::ShadeScale(0.),H::ShadeScale(1.)}){
        assert(!H::ShadeHeightAllowed(false,1,D.HeightM,Scale));
        assert(H::ShadeHeightAllowed(true,1,D.HeightM,Scale));
        assert(!H::ShadeHeightAllowed(true,0,D.HeightM,Scale));
    }
    assert(!H::ShadeHeightAllowed(true,1,2.,1.));
    const double Flat=H::MediumShrubRadius(1.,1.4,1.3,.92,0.,0.,1.),Lean=H::MediumShrubRadius(1.,1.4,1.3,.92,.30,0.,std::sqrt(.91));assert(Flat>0.&&Lean>Flat);
    const auto ClearRoute=[&](H::RoutePoint P,double R){return H::MediumShrubRouteClear(P,R,{0.,0.},{12.,0.},{0.,0.},{12.,0.},{12.,12.});};
    assert(!ClearRoute({6.,.90+Flat},Flat)&&ClearRoute({6.,.91+Flat},Flat));
    assert(!ClearRoute({6.,.91+Flat},Lean)); // actual ground tilt broadens physical projection
    assert(!ClearRoute({12.1,6.},Flat)&&!ClearRoute({0.,1.},Flat));
    assert(ClearRoute({-6.,-6.},Flat));
    assert(!H::MediumShrubRouteClear({-6.,-6.},Flat,{0.,0.},{0.,0.},{0.,0.},{12.,0.},{12.,12.}));
    A::CrownMetrics M;M.CC0Production=true;M.HanamiSpringHabitatV8=true;
    for(unsigned I=0;I<4;++I){M.Scans[unsigned(A::Role::ShrubMiddle)][I]=Middle[I];M.Scans[unsigned(A::Role::ShrubFringe)][I]=Fringe[I];}
    for(unsigned I=0;I<6;++I)M.Scans[unsigned(A::Role::Nettle)][I]=Nettle[I];
    M.Scans[unsigned(A::Role::Yoshino)][0]={8.8,8.2,9.0}; // deterministic illustrative canopy; no native render claim
    const auto G=M;M.HanamiUnderstoryGuilds=true;
    const auto Sample=[](double,double){return Ground();};
    const auto Clearance=[&](const A::Placement& P){
        if(!A::BiomeAdmits(Sample(P.X,P.Y),P))return false;
        if(P.Kind!=A::Role::ShrubMiddle)return true;
        const auto& D=Middle[P.Variant];const auto R=H::MediumShrubRadius(D.WidthM,D.DepthM,D.HeightM,P.Scale,P.NX,P.NY,P.NZ);
        return ClearRoute({P.X,P.Y},R);
    };
    std::array<unsigned,4> Counts{};
    for(int Y=-3;Y<=3;++Y)for(int X=-3;X<=3;++X){
        std::vector<A::Placement> Crowns;
        for(int J=0;J<2;++J)for(int I=0;I<2;++I){A::Placement P;P.Id=A::Mix(unsigned((Y+3)*100+(X+3)*4+I+2*J));P.Kind=A::Role::Yoshino;P.Interaction=A::Contact::Trunk;P.X=16.*X+4.+8.*I;P.Y=16.*Y+4.+8.*J;P.HeelRadiusM=.60;Crowns.push_back(P);}
        A::TilePlan Old,New,Repeat;Old.X=New.X=Repeat.X=X;Old.Y=New.Y=Repeat.Y=Y;
        A::AppendShadeUnderstory(Old,291,Sample,Clearance,G,Crowns,{});
        A::AppendShadeUnderstory(New,291,Sample,Clearance,M,Crowns,{});
        A::AppendShadeUnderstory(Repeat,291,Sample,Clearance,M,Crowns,{});
        assert(Old.Items.empty()); // baseline wrongly requires fern availability
        assert(New.Items==Repeat.Items&&New.ShadeUnderstoryAccepted<=H::ShadeCap&&New.ShadeUnderstoryRoles[1]<=4&&New.ShadeUnderstoryRoles[2]<=6&&New.ShadeUnderstoryRoles[3]<=6);
        for(const auto& P:New.Items){assert(Clearance(P)&&A::Owns(P,X,Y)&&P.Kind!=A::Role::Fern&&P.Scale>=.86&&P.Scale<=.960001&&P.Interaction==A::Contact::Rooted);}
        for(unsigned I=0;I<4;++I)Counts[I]+=New.ShadeUnderstoryRoles[I];
    }
    assert(Counts[0]==0&&Counts[1]>0&&Counts[2]>0&&Counts[3]>0);
    std::printf("HANAMI_UNDERSTORY_GUILD_SOURCE signed_tiles=49 medium=%u fringe=%u nettle=%u native=0 optical=0\n",Counts[1],Counts[2],Counts[3]);
}
