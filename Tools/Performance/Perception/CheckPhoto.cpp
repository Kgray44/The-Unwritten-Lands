// MSVC C++20, synthetic inputs against the actual GazeProjection bridge.
// No engine, screenshot, filesystem or timing dependencies.
#include "../../../Source/UnwrittenLands/Performance/Perception/PhotoWindow.h"
#include <cstdio>
#include <cstdlib>

using namespace Unwritten::Perception;
using State=FPhotoAdvice::EState;
using Role=Unwritten::Observatory::EViewRole;
static unsigned Checks{};
static void Check(bool Ok,int Line)
{
    ++Checks;
    if (!Ok) { std::fprintf(stderr,"FAIL at %d\n",Line); std::exit(1); }
}
#define EXPECT(x) Check(bool(x),__LINE__)
constexpr FPhotoSource Host{25,7,Role::Host}, Peer{25,8,Role::Peer};
constexpr std::uint64_t Start=(1ull<<32)+17;
constexpr FMask Shadow=Bit(EChannel::Shadow);
constexpr FMask Visual=Bit(EChannel::Visual);
constexpr FMask Base=Bit(EChannel::Gpu)|Bit(EChannel::Component)|Bit(EChannel::Asset)|
                     Bit(EChannel::Cpu)|Bit(EChannel::Prepared);
struct FSize { int X,Y; };
struct FHint
{
    std::uint32_t Generation=4;
    bool Released{}, Raising{}, Capturing{};
    FSize Output{640,482};
    double ExpiresAt=1.35;
    float DesiredHorizontal=39.6f;
};
struct FEye
{
    std::uint64_t Frame=Start;
    bool bObstructed{};
    float HorizontalFov=39.6f;
};
struct FGaze
{
    FEye Current, Predicted;
    FSize OutputPixels{640,482};
    bool bCut{}, bEquipment=true;
};
static FreeGaze::FCameraFrustum Lens(double Fov,double Pan=0.,double Aspect=640./482.)
{
    FProjection::FMatrix M{};
    M[0][0]=FreeGaze::ZoomScale(90.,Fov);
    M[1][1]=M[0][0]*Aspect;
    M[2][3]=1.;
    M[3][2]=10.;
    M[3][0]=-100.*Pan*M[0][0];
    FreeGaze::FCameraFrustum Out;
    EXPECT(Out.Set(M,{Pan*100.,0.,0.}));
    return Out;
}
struct FTrial
{
    FPhotoWindow Window;
    FHint Hint;
    FGaze Gaze;
    FreeGaze::FViewPair Pair{Lens(39.6),Lens(39.6),Start,false};
    std::array<FPhotoRegion,2> Fields{{
        {1,{{0,0,10},{1,1,0}},0,Visual|Base,true,true},
        {2,{{16,0,10},{1,1,0}},Shadow,Shadow|Base,true,true}
    }};
    FPhotoSurvey Survey;
    std::uint64_t Frame=Start;
    explicit FTrial(FPhotoSource Source=Host)
        : Window(Source),Survey{{Source,Start,4,640,482},Fields,true,true,true} {}
    void SetSize(int X,int Y)
    {
        Hint.Output=Gaze.OutputPixels={X,Y};
        Survey.Stamp.Width=X;
        Survey.Stamp.Height=Y;
    }
    void Step()
    {
        ++Frame;
        Pair.Frame=Survey.Stamp.Frame=Gaze.Current.Frame=Gaze.Predicted.Frame=Frame;
    }
    bool Receive(double Now=1.) { return Window.Receive(Survey.Stamp.Source,Hint,Now,Frame); }
    FPhotoAdvice Review(double Now=1.) { return Window.Review(Gaze,Pair,Survey,Now,Frame); }
};

static void Projection()
{
    FTrial T;
    T.Pair.Current=Lens(90.);
    T.Gaze.Current.HorizontalFov=90.f;
    T.Hint.Raising=true;
    T.Fields[0].DetailVerified=false;
    EXPECT(T.Receive());
    auto A=T.Review();
    EXPECT(A.State==State::Preview && A.Candidate==1 && A.Until==1.35);
    EXPECT(A.PredictedPixels>A.CurrentPixels && A.CurrentPixels>0);
    EXPECT(A.Required==(Base|Visual|Shadow) && A.Missing==0);
    FTrial Large(Peer);
    Large.SetSize(1623,1104);
    Large.Pair.Current=Large.Pair.Predicted=Lens(39.6,0.,1623./1104.);
    EXPECT(Large.Receive());
    const auto B=Large.Review();
    EXPECT(B.CurrentPixels>A.PredictedPixels && !B.Candidate);
    FTrial FourK;
    FourK.SetSize(3840,2160);
    FourK.Pair.Current=FourK.Pair.Predicted=Lens(39.6,0.,3840./2160.);
    EXPECT(FourK.Receive());
    const auto C=FourK.Review();
    EXPECT(C.CurrentPixels>B.CurrentPixels && C.CurrentPixels<3840*2160);
    std::printf("synthetic 640x482 90/39.6 %llu/%llu, 1623x1104 %llu, 3840x2160 %llu\n",
                A.CurrentPixels,A.PredictedPixels,B.CurrentPixels,C.CurrentPixels);
    T.Pair.Predicted=Lens(39.6,16.);
    T.Fields[0].DetailVerified=true;
    EXPECT(T.Review().Candidate==2); // reflection/shadow-only now, possible direct next
    T.Pair.Predicted=Lens(39.6);
    T.Fields[1].Box.Center.X=7.;
    EXPECT(T.Review().Candidate==2); // in the wide view only
    T.Pair.Current=T.Pair.Predicted;
    EXPECT(!T.Review().Candidate);
    T.Fields[1].IndirectKnown=false;
    T.Fields[0].DetailVerified=false;
    A=T.Review();
    EXPECT((A.Required&Lighting)==Lighting && !A.Candidate && (A.Missing&Lighting)==(Lighting&~Shadow));
    EXPECT(!(A.Required&(PhysicalChannels|Bit(EChannel::Replication))));
    // Dedicated authority needs no photographic window.
    FPlayer Authority{{16,0,10},1.};
    FInputs WorldInputs{};
    WorldInputs.AuthorityPlayers=std::span<const FPlayer>(&Authority,1);
    EXPECT(!(Evaluate(T.Fields[1].Box,WorldInputs).Required&PhysicalChannels));
    Authority.Position=T.Fields[1].Box.Center;
    const auto D=Evaluate(T.Fields[1].Box,WorldInputs);
    EXPECT((D.Required&PhysicalChannels)==PhysicalChannels && !(D.Required&Visual));
}

static void Shutter()
{
    FTrial T, O(Peer);
    T.Hint.Capturing=true;
    EXPECT(T.Receive() && O.Receive());
    EXPECT(T.Review().State==State::Covered && O.Review().State==State::Preview);
    EXPECT(T.Window.Review(O.Gaze,O.Pair,O.Survey,1.,O.Frame).State==State::Stock);
    EXPECT(!T.Window.Receive(Peer,O.Hint,1.,O.Frame));
    EXPECT(T.Review().State==State::Covered);
    T.Step();
    T.Hint.ExpiresAt=1.50;
    EXPECT(T.Receive(1.15) && T.Review(1.15).State==State::Stock); // still verifying
    T.Hint.Capturing=false;
    EXPECT(T.Receive(1.16));
    T.Step();
    T.Hint.Capturing=true;
    EXPECT(T.Receive(1.17) && T.Review(1.17).State==State::Covered);
    T.Fields[1].Resident&=~Shadow;
    auto A=T.Review(1.17);
    EXPECT(A.State==State::Stock && A.Missing==Shadow && !A.Candidate);
    T.Fields[1].Resident|=Shadow;
    T.Fields[0].Resident&=~Bit(EChannel::Component);
    EXPECT(T.Review(1.17).Missing==Bit(EChannel::Component));
    T.Fields[0].Resident|=Base;
    T.Fields[0].DetailVerified=false;
    EXPECT(T.Review(1.17).State==State::Stock);
}

static void Window()
{
    FTrial T;
    T.Fields[0].DetailVerified=false;
    EXPECT(!T.Window.Open(1.,Start));
    EXPECT(T.Receive() && T.Review().Candidate);
    EXPECT(T.Window.Open(1.,Start) && T.Window.Stamp()==T.Survey.Stamp);
    auto Engine=T.Pair.Current.MetresToClip;
    for (int R=0;R<3;++R)
        for (auto& V:Engine[R]) V*=.01;
    EXPECT(FPhotoWindow::Matches(T.Pair,Engine));
    for (int R=0;R<4;++R)
        for (int C=0;C<4;++C)
        {
            auto Changed=Engine;
            Changed[R][C]+=.0001;
            EXPECT(!FPhotoWindow::Matches(T.Pair,Changed));
            Changed[R][C]=std::numeric_limits<double>::quiet_NaN();
            EXPECT(!FPhotoWindow::Matches(T.Pair,Changed));
        }
    T.Step();
    T.Hint.ExpiresAt=1.5;
    T.Hint.DesiredHorizontal=65.f;
    EXPECT(T.Receive(1.15));
    EXPECT(T.Review(1.349).Until==1.35);
    EXPECT(!T.Review(1.35).Candidate);
    EXPECT(T.Review(1.5).State==State::Stock);
    EXPECT(!T.Window.Open(1.5,T.Frame) && !T.Window.Stamp().Frame);
    T.Hint.ExpiresAt=1.8;
    EXPECT(!T.Receive(1.51));
    ++T.Hint.Generation;
    ++T.Survey.Stamp.Generation;
    EXPECT(T.Receive(1.52));
    auto Old=T.Hint;
    --Old.Generation;
    Old.Released=true;
    EXPECT(!T.Window.Receive(Host,Old,1.52,T.Frame));
    EXPECT(T.Review(1.52).Candidate);
    T.Hint.Released=true;
    EXPECT(!T.Receive(1.53) && T.Review(1.53).State==State::Stock);
    T.Hint.Released=false;
    EXPECT(!T.Receive(1.53));
    ++T.Hint.Generation;
    ++T.Survey.Stamp.Generation;
    EXPECT(T.Receive(1.54));
    T.SetSize(1920,1080);
    EXPECT(!T.Receive(1.55) && !T.Review(1.55).Candidate);
    FTrial Cut;
    EXPECT(Cut.Receive());
    Cut.Pair.Cut=true;
    EXPECT(Cut.Review().State==State::Stock);
    Cut.Pair.Cut=false;
    EXPECT(!Cut.Receive());
}

static void Fallbacks()
{
    for (int I=0;I<35;++I)
    {
        FTrial T;
        T.Hint.Capturing=true;
        double Now=1.;
        std::array<FPhotoRegion,33> Excess{};
        if (I==0) T.SetSize(4096,4096);
        if (I==1) T.Hint.ExpiresAt=1.351;
        if (I==2) T.Hint.ExpiresAt=std::numeric_limits<double>::quiet_NaN();
        if (I==3) T.Hint.Generation=0;
        if (I==4) T.Hint.DesiredHorizontal=std::numeric_limits<float>::infinity();
        if (I==5) T.SetSize(8193,2);
        if (I==6) T.SetSize(-1,200);
        if (I==7) T.Hint.Raising=true;
        const bool Accepted=T.Receive();
        EXPECT(Accepted==(I>=7));
        switch (I)
        {
        case 8: T.Survey.FullFrameMono=false; break;
        case 9: T.Survey.Complete=false; break;
        case 10: T.Survey.Admitted=false; break;
        case 11: T.Survey.Regions={}; break;
        case 12: T.Survey.Regions=Excess; break;
        case 13: ++T.Survey.Stamp.Generation; break;
        case 14: ++T.Survey.Stamp.Frame; break;
        case 15: ++T.Survey.Stamp.Source.Epoch; break;
        case 16: ++T.Survey.Stamp.Source.Key; break;
        case 17: T.Survey.Stamp.Source.Role=Role::Peer; break;
        case 18: T.Gaze.Current.bObstructed=true; break;
        case 19: T.Gaze.bCut=true; break;
        case 20: T.Gaze.bEquipment=false; break;
        case 21: T.Gaze.Current.HorizontalFov=90.f; break;
        case 22: --T.Gaze.Current.Frame; break;
        case 23: --T.Gaze.Predicted.Frame; break;
        case 24: --T.Pair.Frame; break;
        case 25: T.Pair.Current={}; break;
        case 26: T.Pair.Predicted={}; break;
        case 27: --T.Gaze.OutputPixels.X; break;
        case 28: T.Fields[0].Box.Center.Z=.1; break;
        case 29: T.Fields[1].IndirectKnown=false; break;
        case 30: T.Fields[1].Indirect=PhysicalChannels; break;
        case 31: T.Fields[1].Ordinal=1; break;
        case 32: T.Fields[1].Box.Half.X=-1.; break;
        case 33: Now=.999; break;
        case 34: Now=std::numeric_limits<double>::quiet_NaN(); break;
        }
        const auto A=T.Review(Now);
        EXPECT(A.State==State::Stock && !A.Candidate);
    }
}
int main()
{
    Projection();
    Shutter();
    Window();
    Fallbacks();
    std::printf("PASS %u assertions, window %zu, output %zu, region %zu bytes\n",
        Checks,sizeof(FPhotoWindow),sizeof(FPhotoAdvice),sizeof(FPhotoRegion));
}
