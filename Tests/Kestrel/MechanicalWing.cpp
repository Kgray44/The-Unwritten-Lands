#include "../../Source/UnwrittenLands/Kestrel/MechanicalWing.h"
#include "../../Source/UnwrittenLands/Kestrel/Assembly.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
using namespace Kestrel;
using namespace Kestrel::Mechanical;
void Check(bool b,const char*why){if(!b){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
void CheckMesh(const MeshSet& Set){for(const auto& M:Set){Check(M.Vertices.size()<30000&&M.Indices.size()%3==0,"bounded geometry");for(const auto& V:M.Vertices)Check(V.P.Finite(4000)&&V.N.Finite(2)&&std::isfinite(V.U)&&std::isfinite(V.V)&&V.Tangent.Finite(2)&&std::abs(V.N.Length()-1.)<1.e-6,"finite normalized geometry");for(auto I:M.Indices)Check(I<M.Vertices.size(),"mesh index bounds");}}
int main(int argc,char**argv){
    const auto R=Derive(Example(Archetype::Sparrow)).R;
    const auto Closed=Pose(R,0),Open=Pose(R,1);Check(Closed.Valid&&Open.Valid,"valid pose");
    Check(std::abs(Open.Leading[1][3].y-Open.Leading[0][3].y-R.SpanM*100.)<1.e-6,"full span matches actual rig");
    double Area=0;for(std::size_t s=0;s<2;++s){Area+=std::abs(Open.Leading[s][0].y)*(Open.Leading[s][0]-Open.Trailing[s][0]).Length();for(std::size_t i=0;i<3;++i){const auto chord0=(Open.Leading[s][i]-Open.Trailing[s][i]).Length(),chord1=(Open.Leading[s][i+1]-Open.Trailing[s][i+1]).Length();Area+=(chord0+chord1)*.5*std::abs(Open.Leading[s][i+1].y-Open.Leading[s][i].y);}}
    Check(std::abs(Area/10000.-R.AreaM2)<1.e-6,"wing planform matches flight area");
    const auto FoldedSupports=Supports(Closed),LoadedSupports=Supports(Open);
    Check(LoadedSupports.size()==3,"exactly three supporting mechanisms");
    for(std::size_t I=0;I<3;++I){
        const auto& S=LoadedSupports[I];const auto& F=FoldedSupports[I];
        Check((S.Tip-S.Base).Length()>(F.Tip-F.Base).Length()+20.,"jointed support unfolds mechanically");
        const Vec Target=I<2?SupportCollar(Open)+Skin(Open,I,0,.52,0.):SupportCollar(Open)+SpineHinge(Open);
        Check((S.Tip-Target).Length()<1.e-8,"three load stays attach to actual wing geometry");
        for(const auto& P:{F,S}) {
            Check(std::abs((P.Knee1-P.Base).Length()-P.LinkLength)<1.e-7,"first rigid link");
            Check(std::abs((P.Knee2-P.Knee1).Length()-P.LinkLength)<1.e-7,"middle rigid link");
            Check(std::abs((P.Tip-P.Knee2).Length()-P.LinkLength)<1.e-7,"last rigid link");
        }
        Check(std::abs(S.LinkLength-F.LinkLength)<1.e-8,"link lengths do not telescope");
        Check((F.Knee1-F.Base).Cross(F.Knee2-F.Knee1).Length()>10.,"closed mechanism has a real articulated bend");
    }
    Check(LoadedSupports[0].Tip.y<-30&&LoadedSupports[1].Tip.y>30&&std::abs(LoadedSupports[2].Tip.y)<1.e-8&&LoadedSupports[2].Tip.x<LoadedSupports[0].Tip.x-30,"left right and back center support positions");
    for(int F=0;F<=100;++F){
        const auto P=Pose(R,F/100.,{550,2.2,.8,F*.03,.45,.7});
        const auto A=Supports(P);
        for(std::size_t I=0;I<3;++I){
            const auto& S=A[I];const auto L=LoadedSupports[I].LinkLength;
            Check(S.Knee1.Finite(1000)&&S.Knee2.Finite(1000),"finite hinge path");
            Check(std::abs((S.Knee1-S.Base).Length()-L)<1.e-7&&std::abs((S.Knee2-S.Knee1).Length()-L)<1.e-7&&std::abs((S.Tip-S.Knee2).Length()-L)<1.e-7,"unchanging rigid links through articulation and gust");
            Check((S.Tip-(I<2?SupportCollar(P)+Skin(P,I,0,.52,0.):SupportCollar(P)+SpineHinge(P))).Length()<1.e-8,"exact joint connection through motion");
        }
    }
    auto Fit=HarnessBody{};auto Bent=Fit;Bent.Leg[0][2].z+=9.;
    Check(Fit.Shoulder[0].size()>=8&&Fit.Leg[0].size()>=9,"straps wrap around side of torso and thighs instead of cutting directly through");
    for(std::size_t I=0;I<2;++I){
        const auto Shoulder=RibbonSamples(Fit.Shoulder[I],Fit.ShoulderOut[I]);
        const auto Leg=RibbonSamples(Fit.Leg[I],Fit.LegOut[I]);
        Check(Shoulder.size()>Fit.Shoulder[I].size()&&Leg.size()>Fit.Leg[I].size(),"rounded continuous strap sampling");
        for(const auto& S:Shoulder){Check(S.Center.Finite(1000)&&S.Side.Finite(2)&&S.Normal.Finite(2),"valid shoulder surface frame");Check(std::abs(S.Side.Length()-1)<1.e-7&&std::abs(S.Side.Dot(S.Normal))<1.e-7,"consistent shoulder width without twisting");}
        for(const auto& S:Leg){Check(S.Center.Finite(1000)&&S.Side.Finite(2)&&S.Normal.Finite(2),"valid thigh surface frame");Check(std::abs(S.Side.Length()-1)<1.e-7&&std::abs(S.Side.Dot(S.Normal))<1.e-7,"consistent thigh width without twisting");}
        Check((Shoulder.front().Center-Fit.Shoulder[I].front()).Length()<1.e-8&&(Shoulder.back().Center-Fit.Shoulder[I].back()).Length()<1.e-8,"exact attachment ends");
    }
    const auto Fitted=Harness(Open,Fit),BentMesh=Harness(Open,Bent);
    Check(Fitted[std::size_t(Surface::Leather)].Vertices.size()==BentMesh[std::size_t(Surface::Leather)].Vertices.size(),"deforming shoulder and leg straps retain topology");
    Check(Fitted[std::size_t(Surface::Leather)].Vertices[0].P.Finite(1000),"webbing geometry finite");
    bool Changed=false;for(std::size_t I=0;I<Fitted[std::size_t(Surface::Leather)].Vertices.size();++I)if((Fitted[std::size_t(Surface::Leather)].Vertices[I].P-BentMesh[std::size_t(Surface::Leather)].Vertices[I].P).Length()>.01)Changed=true;
    Check(Changed,"leg strap follows moving body fit");
    const auto Baseline=Wing(Closed);const auto H0=Harness(Closed);
    double MinZ=1000,MaxY=0,MinX=1000;for(const auto& M:Baseline)for(const auto& V:M.Vertices){MinZ=std::min(MinZ,V.P.z);MaxY=std::max(MaxY,std::abs(V.P.y));MinX=std::min(MinX,V.P.x);}
    Check(MinZ>-140&&MaxY<50&&MinX>-45,"folded frame fits back-mounted envelope");
    for(int F=0;F<=100;++F){const auto P=Pose(R,F/100.);const auto W=Wing(P),H=Harness(P);CheckMesh(W);CheckMesh(H);
        // Rear cloth root must actually meet a rigid centre keel/crossbar at every pose.
        const auto Rear=(P.Trailing[0][0]+P.Trailing[1][0])*.5;
        double Gap=1e9;for(const auto& v:W[std::size_t(Surface::Timber)].Vertices)Gap=std::min(Gap,(v.P-Rear).Length());
        if(Gap>3.0){std::fprintf(stderr,"rear linkage separated at %d%%: %.2f cm\n",F,Gap);return 1;}for(std::size_t s=0;s<2;++s)for(std::size_t i=0;i<3;++i)Check(std::abs((P.Spars[s][i].B-P.Spars[s][i].A).Length()-(Closed.Spars[s][i].B-Closed.Spars[s][i].A).Length())<1.e-6,"rigid spar length across animation");for(std::size_t i=0;i<Sections;++i){Check(W[i].Vertices.size()==Baseline[i].Vertices.size()&&W[i].Indices==Baseline[i].Indices,"fixed wing topology");Check(H[i].Vertices.size()==H0[i].Vertices.size()&&H[i].Indices==H0[i].Indices,"fixed pack topology");if(i==std::size_t(Surface::Canvas)||i==std::size_t(Surface::CanvasDark))for(std::size_t j=0;j<W[i].Vertices.size();++j)Check(W[i].Vertices[j].U==Baseline[i].Vertices[j].U&&W[i].Vertices[j].V==Baseline[i].Vertices[j].V,"stable rest cloth UV at every pose");}}
    auto Calm=Pose(R,1,{20,.3,.1,1}),Gust=Pose(R,1,{600,2,.8,1}),GustLater=Pose(R,1,{600,2,.8,1.3});
    Check(Gust.Tension>Calm.Tension&&Gust.Leading[1][3].z>Calm.Leading[1][3].z,"gust tension and frame flex");
    Check((Skin(Gust,1,1,.5,.5)-Skin(GustLater,1,1,.5,.5)).Length()>1.e-4,"time-driven flutter");
    for(std::size_t s=0;s<2;++s)for(std::size_t i=0;i<3;++i)Check(std::abs((Gust.Spars[s][i].B-Gust.Spars[s][i].A).Length()-(Closed.Spars[s][i].B-Closed.Spars[s][i].A).Length())<1.e-6,"gust preserves spar lengths");
    const auto Flat=Pose(R,1),Raise=Pose(R,1,{0,0,0,0,-.31}),Flare=Pose(R,1,{0,0,0,0,.66});
    Check((SpineHinge(Flat)-SpineHinge(Flare)).Length()<1.e-9&&(SpineHinge(Flat)-SpineHinge(Raise)).Length()<1.e-9,"fixed spine hinge");
    Check((Skin(Flat,1,1,.5,.4)-Skin(Flare,1,1,.5,.4)).Length()<1.e-9,"forward sail stays rigid");
    Check(RearAnchor(Flare).z<RearAnchor(Flat).z-20&&RearAnchor(Raise).z>RearAnchor(Flat).z+10,"actual trailing edge raises and lowers");
    for(const auto P:{Flat,Raise,Flare}){
        const auto Geo=Wing(P);CheckMesh(Geo);double Gap=1e9;
        for(const auto& v:Geo[std::size_t(Surface::Timber)].Vertices)Gap=std::min(Gap,(v.P-RearAnchor(P)).Length());
        Check(Gap<=3.,"moving rear flap still joined to articulated keel");
        Check(std::abs((RearAnchor(P)-SpineHinge(P)).Length()-(RearAnchor(Flat)-SpineHinge(Flat)).Length())<1.e-6,"rigid aft linkage length");
    }
    CheckMesh(Wing(Gust));CheckMesh(Wing(GustLater));
    Check(!Pose(R,NAN).Valid&&!Pose(R,-.01).Valid,"invalid phase rejected");
    std::printf("Mechanical wing: full span %.2f m, area %.2f m2; folded envelope y +/- %.1f cm, bottom %.1f cm, aft %.1f cm. 101 posed meshes passed.\n",R.SpanM,Area/10000.,MaxY,MinZ,MinX);
    if(argc>=2){std::ofstream Out(argv[1]);std::uint32_t Start=1; const bool Anim=argc==3;std::vector<int> Frames{0,35,100};if(Anim){Frames.clear();for(int I=0;I<48;++I)Frames.push_back(I);}for(int f:Frames){const double t=f/15.;const double Opening=Anim?std::clamp(t<1.05?t/1.05:(t<2.2?1.:(3.2-t)/1.),0.,1.):f/100.;const double WindGust=Anim&&t>=1.05&&t<2.2?.75+.25*std::sin(t*13.):0.;const auto P=Pose(R,Opening,Anim?VisualLoad{Opening*(210+200*WindGust),Opening*(1.+WindGust*.6),WindGust,t}:VisualLoad{});auto Parts=Wing(P),H=Harness(P);Out<<"o pose_"<<f<<'\n';for(int which=0;which<2;++which){const auto& Set=which?H:Parts;for(std::size_t g=0;g<Sections;++g){const auto& M=Set[g];Out<<"g pose_"<<f<<"_"<<which<<"_"<<g<<'\n';for(const auto& V:M.Vertices){const auto Pos=V.P+(which?Vec{}:Vec{-20,0,60+P.Lift});Out<<"v "<<Pos.x<<' '<<Pos.y<<' '<<Pos.z<<'\n';}for(std::size_t i=0;i<M.Indices.size();i+=3)Out<<"f "<<Start+M.Indices[i]<<' '<<Start+M.Indices[i+1]<<' '<<Start+M.Indices[i+2]<<'\n';Start+=static_cast<std::uint32_t>(M.Vertices.size());}}}}
}
