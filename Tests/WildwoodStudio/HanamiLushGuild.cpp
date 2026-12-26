#include "../../Source/UnwrittenLands/WildwoodStudio/ForestArt.h"
#include <cassert>
#include <cstdio>
namespace W=WildwoodStudio;namespace A=W::ForestArt;namespace L=W::HanamiLushGuild;
int main(){
 A::CrownMetrics M{{10.,10.,7.},{5.,4.,3.}};M.CC0Production=true;M.HanamiSpringHabitatV8=true;M.HanamiGroundGuildRecovery=true;M.HanamiLushGuild=true;
 // Exact measured d533 native STUDIO_HANAMI_GUILD_SOURCE dimensions/LOD0 triangles, not optical coverage.
 M.Scans[4][0]={0.551941,0.613421,0.286804};M.HabitatRecoveryLod0[4][0]=517;
 M.Scans[4][1]={0.989747,0.893690,0.427695};M.HabitatRecoveryLod0[4][1]=1096;
 M.Scans[4][2]={0.874326,0.765226,0.349020};M.HabitatRecoveryLod0[4][2]=1321;
 M.Scans[4][3]={0.572782,0.593278,0.213088};M.HabitatRecoveryLod0[4][3]=537;
 M.Scans[5][0]={0.317009,0.326559,0.146689};M.HabitatRecoveryLod0[5][0]=1553;
 M.Scans[5][1]={0.284097,0.275740,0.169263};M.HabitatRecoveryLod0[5][1]=1357;
 M.Scans[5][2]={0.278791,0.255070,0.142347};M.HabitatRecoveryLod0[5][2]=1381;
 M.Scans[5][3]={0.215615,0.221378,0.217744};M.HabitatRecoveryLod0[5][3]=1172;
 M.Scans[5][4]={0.187789,0.201029,0.177722};M.HabitatRecoveryLod0[5][4]=676;
 M.Scans[5][5]={0.192331,0.202855,0.144636};M.HabitatRecoveryLod0[5][5]=775;
 M.Scans[5][6]={0.184840,0.162313,0.140427};M.HabitatRecoveryLod0[5][6]=599;
 M.Scans[5][7]={0.165957,0.189892,0.099895};M.HabitatRecoveryLod0[5][7]=520;
 M.Scans[5][8]={0.160956,0.158531,0.322546};M.HabitatRecoveryLod0[5][8]=255;
 M.Scans[5][9]={0.149948,0.134790,0.285663};M.HabitatRecoveryLod0[5][9]=256;
 M.Scans[5][10]={0.153031,0.128157,0.236256};M.HabitatRecoveryLod0[5][10]=256;
 M.Scans[5][11]={0.067348,0.073769,0.112453};M.HabitatRecoveryLod0[5][11]=79;
 M.Scans[5][12]={0.023570,0.034399,0.060208};M.HabitatRecoveryLod0[5][12]=28;
 M.Scans[5][13]={0.016031,0.029004,0.082389};M.HabitatRecoveryLod0[5][13]=40;
 M.Scans[5][14]={0.043040,0.088582,0.047827};M.HabitatRecoveryLod0[5][14]=32;
 M.Scans[5][15]={0.085266,0.074152,0.049451};M.HabitatRecoveryLod0[5][15]=62;
 M.Scans[5][16]={0.055196,0.068890,0.047075};M.HabitatRecoveryLod0[5][16]=60;
 M.Scans[14][0]={1.066114,1.333455,1.372436};M.HabitatRecoveryLod0[14][0]=7590;
 M.Scans[14][1]={0.902158,1.040040,1.224005};M.HabitatRecoveryLod0[14][1]=5242;
 M.Scans[14][2]={1.435656,1.856804,1.068358};M.HabitatRecoveryLod0[14][2]=9234;
 M.Scans[14][3]={0.877784,0.892220,0.998859};M.HabitatRecoveryLod0[14][3]=5188;
 auto sample=[](double X,double Y){A::Site h;h.Valid=true;h.HeightM=0.;h.NormalZ=1.;h.Slope=.0471;h.CanopyPotential=.877;h.FernPotential=1.;h.RockPotential=0.;h.Moisture=.981;h.Exposure=.118;h.DrainageDistanceM=0.;h.Biome.Active=true;h.Biome.Grass=h.Biome.Fern=h.Biome.Shrub=.85;if(X<2.||Y<2.){h.Wet=true;h.WaterDepthM=.02;}return h;};
 const auto H=sample(4.,4.);const auto Shade=L::Respond(H,.30,.8),Open=L::Respond(H,.9,.8);assert(Shade.Fern>0.&&Open.Grass>Shade.Grass&&Open.Fern>0.);assert(L::Respond(sample(1.,1.),.4,.8).Fern==0.);
 A::TilePlan B;B.X=B.Y=0;A::Placement P;P.Id=7;P.Kind=A::Role::Fern;P.Variant=1;P.X=P.Y=8.;P.Scale=1.;P.HeelRadiusM=.18;P.Interaction=A::Contact::Rooted;B.Items.push_back(P);auto Trial=B;const auto Clear=[](const A::Placement& Q){return Q.X>3.&&Q.Y>3.;};
 A::AppendLushGuild(Trial,92461,sample,Clear,M,{},{});assert(Trial.HabitatLush&&Trial.HabitatLushRoots>0&&Trial.HabitatLushAfterCells>Trial.HabitatLushBeforeCells&&Trial.HabitatLushRoots<=L::ExtraRoots&&Trial.HabitatLushTriangles<=L::ExtraTriangles&&Trial.Items.size()<=A::TileBudget);assert(Trial.Items.front()==P);
 auto Again=B;A::AppendLushGuild(Again,92461,sample,Clear,M,{},{});assert(Again.Items==Trial.Items&&Again.HabitatLushAfterCells==Trial.HabitatLushAfterCells);
 unsigned fern=0;for(const auto& Q:Trial.Items)if(Q.HabitatLushRoot){assert(Q.X>3.&&Q.Y>3.&&Q.Scale==1.&&Q.HabitatRecoveryTriangles>0&&Q.Id!=P.Id);fern+=Q.Kind==A::Role::Fern;for(const auto& Other:Trial.Items)if(Q.Id!=Other.Id)assert(!A::PhysicalConflict(Q,Other));}assert(fern>0);
 auto Disabled=B;M.HanamiLushGuild=false;A::AppendLushGuild(Disabled,92461,sample,Clear,M,{},{});assert(Disabled.Items==B.Items&&!Disabled.HabitatLush);
 std::printf("LUSH_GUILD synthetic actual source dimensions dry-bank roots=%u fern=%u before=%u after=%u eligible=%u triangle=%u optical=0\n",Trial.HabitatLushRoots,fern,Trial.HabitatLushBeforeCells,Trial.HabitatLushAfterCells,Trial.HabitatLushEligibleCells,Trial.HabitatLushTriangles);
}
