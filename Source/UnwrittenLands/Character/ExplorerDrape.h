#pragma once

#include "ExplorerDynamics.h"
#include "ExplorerTunic.h"
#include <array>
#include <limits>

// Distances in centimetres in a translating, yawing shoulder frame.
// Store inertia in world space (expressed in the moving basis). No forces
// are returned to the pawn or to its network prediction.
namespace ExplorerDrape
{
struct Point
{
    float x = 0, y = 0, z = 0;
    Point operator+(Point b) const { return {x+b.x,y+b.y,z+b.z}; }
    Point operator-(Point b) const { return {x-b.x,y-b.y,z-b.z}; }
    Point operator*(float k) const { return {x*k,y*k,z*k}; }
    float Square() const { return x*x+y*y+z*z; }
    Point Limit(float n) const { return Square() > n*n ? (*this)*(n/std::sqrt(Square())) : *this; }
    float Dot(Point b) const { return x*b.x+y*b.y+z*b.z; }
    Point Cross(Point b) const { return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x}; }
    Point Turn(float c, float s) const { return {c*x+s*y,c*y-s*x,z}; }
};

inline float Sun(float light, float altitude, float cloud, float rain)
{
    return std::clamp(light/8.f,0.f,1.f)*std::clamp(altitude/12.f,0.f,1.f)*
        (1-std::clamp(2*cloud,0.f,.9f))*(1-.85f*std::clamp(rain,0.f,1.f));
}

inline float Evaporation(float sun, float wind)
{
    return .008f + .038f*sun + .0015f*std::clamp(wind,0.f,16.f);
}

// One-sided contact with a moving, padded sleeve segment. In the plane
// of the back, a parabola encloses the round sleeve and gives a smooth
// release at its edges. Minimise along the segment once per contact.
struct Sleeve
{
    Point Start, Axis;
    float Radius=0.f, InvPlane=0.f, InvDiameter=0.f, Back=0.f;
    float MinY=0.f, MaxY=0.f, MinZ=0.f, MaxZ=0.f;

    void Fit(Point a, Point b, float r)
    {
        Start=a;
        Axis=b-a;
        Radius=r;
        InvPlane=1.f/std::max(.0001f,Axis.y*Axis.y+Axis.z*Axis.z);
        InvDiameter=.5f/r;
        Back=std::min(a.x,b.x)-r;
        const float extent=3.5f*r;
        MinY=std::min(a.y,b.y)-extent;
        MaxY=std::max(a.y,b.y)+extent;
        MinZ=std::min(a.z,b.z)-extent;
        MaxZ=std::max(a.z,b.z)+extent;
    }

    float Clearance(Point p,float limit) const
    {
        if (limit<=Back || Radius<=0 || p.y<MinY || p.y>MaxY || p.z<MinZ || p.z>MaxZ) return limit;
        const Point d=p-Start;
        const float slope=Axis.y*d.y+Axis.z*d.z-Radius*Axis.x;
        const float t=std::clamp(slope*InvPlane,0.f,1.f);
        const float y=d.y-Axis.y*t,z=d.z-Axis.z*t;
        return std::min(limit,Start.x+Axis.x*t-Radius+(y*y+z*z)*InvDiameter);
    }
};

// Temporary seat-local contact in cm. Shoulder yaw and hull roll are
// independent. Keep the correction horizontal in the cloth frame so it
// cannot lower a fold through the existing support under the pelvis.
struct RailContact
{
    Point Origin, Ahead, Across, Up;
    bool Active=false;

    void Fit(Point seat,Point forward,Point right,Point up,float offset)
    {
        Active=up.z>.7f && right.y>.7f && std::isfinite(offset) && std::abs(offset)<100.f;
        if (!Active) return;
        Origin=seat-forward*offset;
        Ahead=forward;
        Across=right;
        Up=up;
    }

    float Width(Point p) const
    {
        const Point d=p-Origin;
        const float h=d.Dot(Up);
        if (h>68.f) return 200.f;
        const float t=std::min(1.f,std::abs(d.Dot(Ahead))*(1.f/234.f));
        const float t2=t*t,tip=t2*t2;
        // Inset from the cedar ribs, using a conservative 2.5 power
        // instead of 2.55. Leave space between adjacent warp threads
        // when several columns contact the same side. Above the rim
        // gradually release the cloth back into the air.
        const float beam=46.45f-46.f*t2*std::sqrt(t);
        // Convert bench height to keel datum. The new cedar section
        // rounds inward below the rail. Use the same cubic profile as
        // the hull, with room for the ribs and the folds between samples.
        const float keel=2.f*t2+7.5f*tip+31.f*tip*tip;
        const float rim=42.f+21.f*tip;
        const float below=std::clamp((rim-31.f-h)/(rim-keel),0.f,1.f);
        const float hull=beam*.98954f*std::sqrt(1.f-below*below*below);
        const float lift=std::max(0.f,h-20.f-21.f*tip);
        return std::max(10.f,hull-6.f)+lift*.76f;
    }
};

struct Frame
{
    std::array<Sleeve,4> Sleeves{};
    std::array<Sleeve,4> Shins{};
    bool Boots=false;
    Point Velocity, Wind, Current;
    // In a run only the yoke and seam follow the full shoulder yaw.
    // The free panel and its contact surface face the runner's heading.
    const Tunic* Collar = nullptr;
    float SeamCos=1.f, SeamSin=0.f;
    Point AcrossRun;
    Point FromShoulders(Point p) const { return p.Turn(SeamCos,-SeamSin); }
    Point ToShoulders(Point p) const { return p.Turn(SeamCos,SeamSin); }
    Point Hips{0,0,-52};
    Point Knees[2]{{0,-10,-92},{0,10,-92}};
    Point Ankles[2]{{0,-10,-135},{0,10,-135}};
    float YawRate = 0, ShoulderTilt = 0, MantleLift = 0;
    float CapLift[2]{};
    float RearEase = 0.f;
    float Floor = -170, Sea = -500;
    float Gust = 0, HemGust = 0, Rain = 0, Dry = .02f, Catch = 1;
    float Flutter = 1.f;
    bool Aerodynamics = true;
    bool Pack = false;
    bool Chair=false;
    float ChairX=0.f, ChairSlope=0.f;
    RailContact Rail;
    const Tunic* Shirt = nullptr;
    float Separation = 1.f;

    float BackLimit(float y,float z) const
    {
        return Shirt ? Shirt->Behind(y,z,Separation) : Tunic::Empty;
    }

    // Shoulder, elbow and wrist per side. Refit the two segments around
    // one shared elbow at each fixed step rather than jumping to the last
    // animation pose for every substep of a slow render frame.
    using Arms=std::array<Point,6>;
    // Raise the back and sleeve caps when both arms go up together. Keep
    // the front fold close to the throat. Use exactly the same transform
    // on the pinned row and yoke, even though their widths differ.
    static constexpr double FrontPivot=15.;
    // Carry the rounded sleeve lift around to the back. The outer
    // attachment points have to travel with the rear of the mantle
    // during a jump. Keep the neck and pin inside the quiet center.
    static double CapWeight(double x,double y,double rearEase=0.)
    {
        auto ease=[](double t){t=std::clamp(t,0.,1.);return t*t*(3.-2.*t);};
        const double width=std::abs(y);
        // Move most of the bend outside the sewn row so the edge is
        // not pumped vertically on each arm reversal.
        const double shoulder=ease((width-11.5)/(14.+ease((x+4.)/10.)));
        const double base=.54*shoulder+.46*ease((width-19.)/10.);
        if (rearEase<=0. || x>=0. || width<=11.5) return base;
        // Carry more lift over the back of a raised sleeve. Keep the
        // neck, clasp, front and maximum rise fixed. Both curves are
        // monotone in |y|. Use the same blend at the sewn attachment.
        const double support=ease((width-11.5)/12.5);
        // Full interpolation stretched the outer seam by over 30%
        // at maximum roll. Keep 40% of the change at full setting.
        return base+(support-base)*ease(-x/8.)*(.4*rearEase);
    }

    double Rise(double x,double y,double cap) const
    {
        return MantleLift*(1.-x/FrontPivot)+double(ShoulderTilt)*y/22.+CapLift[y>0.]*cap;
    }

    double Rise(double x,double y) const { return Rise(x,y,CapWeight(x,y,RearEase)); }

    void FollowSleeves(float seconds,bool reset)
    {
        auto raised=[&](int i)
        {
            const float drop=-Sleeves[i].Axis.z;
            const float t=std::clamp((24.f-drop)/20.f,0.f,1.f);
            return t*t*(3.f-2.f*t);
        };
        // A single wave keeps the other side down. The independent roll
        // still follows the line between the two shoulder sockets.
        const float arms[2]={raised(0),raised(2)};
        const float shared=std::min(arms[0],arms[1]);
        const float rise=reset ? 1.f : 1.f-std::exp(-seconds*42.f);
        const float fall=reset ? 1.f : 1.f-std::exp(-seconds*21.f);
        auto follow=[&](float& out,float goal)
        {
            out+=(goal-out)*(goal>out ? rise : fall);
            if (goal==0.f && out<.001f) out=0.f;
        };
        follow(MantleLift,2.8f*shared);
        // The moving seam already lifts both shoulders in a jump.
        // Keep most of the additional ease on the active arm in a wave.
        for (int i=0;i<2;++i) follow(CapLift[i],9.4f*arms[i]-.25f*shared);
    }

    // A sprint can fold the shin nearly horizontal with the heel as
    // high as the knee. Interpolating x by height then misses the foot.
    // Use the same continuous rear support as the sleeve and wrist.
    void FitBoot(int i,Point ball)
    {
        Shins[2*i].Fit(Knees[i],Ankles[i],10.f);
        Shins[2*i+1].Fit(Ankles[i],ball,13.5f);
    }

    void FitSleeves(const Arms& prior,const Arms& current,float alpha)
    {
        auto joint=[&](int k){return prior[k]+(current[k]-prior[k])*alpha;};
        for (int arm=0;arm<2;++arm)
        {
            const int i=arm*3;
            const Point elbow=joint(i+1);
            Sleeves[2*arm].Fit(joint(i),elbow,10.f);
            Sleeves[2*arm+1].Fit(elbow,joint(i+2),8.5f);
        }
    }

    // Clearance adds a nonnegative term to the segment's x minus its
    // radius. Allow for cancellation in Start.x + (end.x - Start.x)*t
    // using the scale of the operands, not the rounded endpoint alone.
    float SleeveBack() const
    {
        float bound=std::numeric_limits<float>::max();
        for (const auto& s : Sleeves)
        {
            const float scale=1.f+std::abs(s.Start.x)+std::abs(s.Axis.x)+s.Radius;
            bound=std::min(bound,s.Back-8.f*std::numeric_limits<float>::epsilon()*scale);
        }
        return bound;
    }
};

// A fitting decision needs the current arm capsules in the tunic's
// shoulder frame. The last cape solve can lag a rendered turn and can
// deliberately use the runner's or boat's heading instead. Inputs are
// world-axis offsets from neck_01 in cm, with world translation removed.
inline bool FitShoulders(const Frame::Arms& offsets,Frame& pose,Point& forward)
{
    pose=Frame{};
    forward={};
    for (const auto& joint:offsets)
        if (!std::isfinite(joint.Square())) return false;
    const Point across=offsets[3]-offsets[0];
    const float width=std::hypot(across.x,across.y);
    if (!(width>1.f)) return false;
    for (int i:{0,1,3,4})
        if ((offsets[i+1]-offsets[i]).Square()<1.f) return false;
    forward={across.y/width,-across.x/width,0.f};
    Frame::Arms local;
    for (int i=0;i<6;++i) local[i]=offsets[i].Turn(forward.x,forward.y);
    pose.ShoulderTilt=std::clamp(across.z*.42f,-4.f,4.f);
    pose.FitSleeves(local,local,1.f);
    return true;
}

// Trapezoidal cut. Store warp, weft, bias and bending lengths only at fit
// time. The top edge is sewn inside the mantle. The sides and hem are free.
struct Cloth
{
    static constexpr int W=21, H=21, N=W*H;
    static constexpr float Step=1.f/90.f;
    struct Thread { int a, b; float length, strength, loose; };
    std::array<Point,N> Position{}, Previous{}, Rest{};
    std::array<float,N> Moisture{}, Tether{};
    std::array<Point,N> Wave{}, AirLoad{};
    float TravelPhase=0.f, EddyPhase=0.f, UnloadTime=0.f;
    std::array<Thread,6*N> Threads{};
    int Count = 0;
    std::array<double,W> PinWeights{};
    float FittedEase = -1.f;

    void Fit(float drop, float span, float wet)
    {
        Count=0;
        FittedEase=-1.f;
        for (int j=0; j<H; ++j)
        for (int i=0; i<W; ++i)
        {
            const float u=2.f*i/(W-1)-1, v=float(j)/(H-1);
            const float pleat = std::cos(14.f*u+.7f*v)+.32f*std::sin(23.f*u-1.5f*v);
            const int k=j*W+i;
            Rest[k]={-13.f+4.f*u*u-12.f*v-(.95f+2.7f*v)*pleat,
                     (19.f+(span*.5f-19.f)*v)*u,
                     -3.f-3.f*u*u-v*(drop-8.f*u*u)+.55f*pleat*v};
            // Precompute material distance along and across the cut for
            // two convected pressure lobes. These never set a position.
            const float phase=8.35f*v+2.65f*u+.75f*pleat;
            Wave[k]={std::cos(phase),std::sin(phase),u};
            Tether[k]=1.035f*std::sqrt((Rest[k]-Rest[i]).Square());
            auto sew=[this,k,v](int a, float strength)
            {
                const float bend=strength<.4f ? .78f : strength<.9f ? .36f : 0.f;
                // Bias shear and bending soften towards the hem. Preserve
                // the full axial stiffness in both yarn directions.
                const float scale=strength<.4f ? .42f : strength<.9f ? .68f : 1.f;
                Threads[Count++]={a,k,std::sqrt((Rest[a]-Rest[k]).Square()),strength,scale*(strength*(1.f-bend*v))};
            };
            if (j) sew(k-W,1.f);
            if (i) sew(k-1,.96f);
            if (j && i) sew(k-W-1,.52f);
            if (j && i<W-1) sew(k-W+1,.52f);
            if (j>1) sew(k-2*W,.36f);
            if (i>1) sew(k-2, .12f);
        }
        Moisture.fill(wet);
        Reset();
    }

    void Reset() { Position=Previous=Rest; TravelPhase=EddyPhase=UnloadTime=0.f; }

    void AirPressure(const Frame& f,float c,float s)
    {
        // Advance by the air that actually passes the moving shoulders.
        // No flow, no shedding. Keep the wake in material coordinates,
        // applying pressure to the current surface, never animating points.
        const Point relative=f.Wind*(.58f+.64f*f.Gust)-f.Velocity;
        const float speed=std::min(std::sqrt(relative.x*relative.x+relative.y*relative.y),1400.f);
        TravelPhase=std::fmod(TravelPhase+speed*Step*.019f,6.2831853f);
        const float a=std::cos(TravelPhase), b=std::sin(TravelPhase);
        // Flow separates around the shoulders. The slower pulse moves
        // through the pocket behind the tunic and opens it from inside.
        EddyPhase=std::fmod(EddyPhase+speed*Step*.0107f,6.2831853f);
        const float lift=std::sin(EddyPhase), roll=std::cos(EddyPhase);
        const float following=std::clamp(relative.x/640.f,0.f,1.f);
        const float head=std::min(.0021f*speed*speed,1450.f)*f.Flutter;
        // Freeze geometry for the entire pressure pass. An in-place
        // integration would give neighboring rows different normals.
        for (int k=W;k<N;++k)
        {
            const int i=k%W;
            const float v=float(k/W)/(H-1);
            const Point across=Position[i==W-1 ? k : k+1]-Position[i ? k-1 : k];
            const Point down=Position[k+W<N ? k+W : k]-Position[k-W];
            const Point area=down.Cross(across).Turn(c,s);
            const Point normal=area*(1.f/std::sqrt(std::max(.01f,area.Square())));
            const Point velocity=(Position[k]-Previous[k]).Turn(c,s)*(1.f/Step);
            const float gust=f.Gust+(f.HemGust-f.Gust)*v;
            const Point flow=f.Wind*(.58f+.64f*gust)-velocity;
            const float through=flow.Dot(normal);
            const float wet=Moisture[k];
            const auto& w=Wave[k];
            // The lee side sheds alternating pressure. Wet wool is heavier
            // and gathers into larger folds. A trailing wind lays it down.
            const float wake=head*(.22f+1.09f*v)*((b*w.x-a*w.y)+.45f*w.z*(a*w.x+b*w.y))
                *(1.f-.76f*wet)*(relative.x>0.f ? .89f : 1.f);
            const float pressure=through*std::min(3.2f,.0044f*std::abs(through));
            const Point shear={flow.x*.26f,flow.y*.81f,flow.z*.24f};
            // A tailwind presses the centre against the back. At the
            // edges air spills around both faces of the free cloth. The
            // pressure there reverses with the same convected wake even
            // when normal drag at the middle has already saturated.
            const Point broad=((normal*(pressure+wake)+shear)*(f.Catch/(1.f+1.65f*wet))).Limit(3100.f);
            const float spill=w.z*w.z*v*std::clamp(relative.x/750.f,0.f,1.f);
            const float shed=(a*w.x+b*w.y)*.83f+.41f*(b*w.x-a*w.y);
            const float force=spill*head*3.2f*(1.f-.65f*wet)*shed;
            const Point edge={-force,force*.9f*w.z,force*.14f};
            const float pocket=following*v*(2.f-v)*((1.f-w.z*w.z)*(1.f-w.z*w.z));
            const float eddy=(lift*w.x-roll*w.y)+.38f*(a*w.x+b*w.y);
            const float billow=head*pocket*(1.f-.58f*wet)*(.41f+1.09f*eddy);
            const Point under={-billow,.31f*billow*w.z,.14f*billow};
            AirLoad[k]=(broad*(1.f-.45f*spill-.44f*pocket)+(edge+under)*f.Catch).Limit(3100.f);
        }
    }

    void Expose(const Frame& frame, double seconds)
    {
        for (int k=0; k<N; ++k)
        {
            const float soak = std::clamp((frame.Sea-Position[k].z+1.f)/5.f,0.f,1.f);
            const float sky = 1.f-.32f*float(k/W)/(H-1);
            Moisture[k]=float(ExplorerDynamics::Wetness(Moisture[k],1.,seconds,
                .205f*frame.Rain*sky+3.4f*soak,frame.Dry*(1.f-soak)));
        }
    }

    // A one-sided back surface stops the cloth wrapping through the body on
    // a reversal. Two tapered leg guards follow animation independently.
    static void Project(Point& p, const Frame& f, float sleeveBack=std::numeric_limits<float>::lowest(),float depth=0.f)
    {
        p.z=std::max(p.z,f.Floor+2);
        const float hips=std::clamp(-p.z/std::max(22.f,-f.Hips.z),0.f,1.f);
        const float side=std::clamp(std::abs(p.y)*.04f,0.f,1.f);
        // Add ease over the padded shoulder blades and raised sleeve seams.
        const float padding=std::clamp((-p.z-4.f)*.11f,0.f,1.f)*(1.f-.55f*hips);
        const float back=(f.Hips.x-4)*hips-12+5*side*side-5.6f*padding;
        const float drop=f.Hips.z-p.z;
        float limit=back+std::clamp(drop*.3f,0.f,10.f);
        // The tunic flares below the belt. Enclose the skirt even when the
        // shoulders twist against the pelvis. Release below the split hem.
        const float flare=std::clamp((drop+26.f)/24.f,0.f,1.f)*std::clamp((44.f-drop)/16.f,0.f,1.f);
        const float offset=std::clamp((p.y-f.Hips.y)/28.f,-1.f,1.f);
        if (flare>0.f)
            limit=std::min(limit,back+flare*(f.Hips.x-26.f+6.f*offset*offset-back));
        // An optional loaded pack sits over the cape. Hold the upper cloth
        // against the back and release it just below the leather bottom.
        if (f.Pack && depth<75.f && p.z > f.Hips.z+2 && std::abs(p.y)<18)
        {
            // The material overhanging the pack can turn up in a
            // headwind. Release it with the remaining free length.
            const float release=std::max(0.f,f.Hips.z+13-p.z)+std::max(0.f,depth-49.f)*1.55f;
            p.x=std::max(p.x,back-2.f-release);
        }
        if (p.z<f.Hips.z+10)
        {
            for (int i=0;i<2;++i)
            {
                const Point knee=f.Knees[i];
                const Point a=p.z>knee.z ? f.Hips : knee;
                const Point b=p.z>knee.z ? knee : f.Ankles[i];
                const Point axis=a+(b-a)*std::clamp((a.z-p.z)/std::max(1.f,a.z-b.z),0.f,1.f);
                const float lateral=std::max(0.f,std::abs(p.y-axis.y)-8);
                limit=std::min(limit,axis.x-12.f+lateral*.85f);
            }
        }
        // Test after the pack has had a chance to push the cloth forward.
        if (p.z>-87.f && std::min(limit,p.x)>=sleeveBack)
            for (const auto& sleeve : f.Sleeves) limit=sleeve.Clearance(p,limit);
        if (f.Shirt) limit=std::min(limit,f.BackLimit(p.y,p.z));
        if (f.Boots && p.z<f.Hips.z+18.f)
            for (const auto& boot:f.Shins)
                if (std::min(p.x,limit)>boot.Back) limit=boot.Clearance(p,limit);
        p.x=std::min(limit,p.x);
    }

    // Use a plane tilted back from the shoulders for layer separation.
    // Two overlapping folds in the rear view may have opposite normals.
    // A fold turning up must have enough actual depth behind its neighbour.
    static constexpr float Slope=.74f, Gap=.56f;
    static float Height(Point p) { return p.z+Slope*p.x; }

    static bool Unstack(Point& p,Point upper,float ground)
    {
        const float pinch=Height(p)-Height(upper)+Gap;
        if (pinch<=0.f) return false;
        const float down=std::min(pinch/(1.f+Slope*Slope),std::max(0.f,p.z-ground));
        p.z-=down;
        p.x-=(pinch-down)/Slope;
        return true;
    }

    // Under the pack the free direction is down the panel, not back into
    // the leather. Recheck the new height against the sleeve and shirt.
    static void ClearPackFold(Point& p,Point upper,const Frame& f,float bound,float depth,bool display)
    {
        float excess=Height(p)-Height(upper)+Gap;
        if (excess<=0.f) return;
        if (display && depth<75.f && p.z>f.Hips.z+2.f && std::abs(p.y)<18.f)
        {
            for (int pass=0;pass<2 && excess>0.f;++pass)
            {
                p.z=std::max(f.Floor+2.f,p.z-excess);
                Project(p,f,bound,depth);
                excess=Height(p)-Height(upper)+Gap;
            }
        }
        if (excess>0.f) p.x-=excess/Slope;
    }

    using Grid=std::array<Point,N>;

    // Gather from the hem up. If a point must tuck in at the rail,
    // leave the rows above room to follow it during layer separation.
    // An isolated clamp at the end of the solve can invert whole strips.
    void Tuck(Grid& surface,Point* prior,const Frame& f,float sleeveBack) const
    {
        const RailContact& rail=f.Rail;
        constexpr float spacing=.62f;
        float lo=-999.f,hi=999.f;
        for (int j=H-1;j>=1;--j)
        {
            for (int i=0;i<W;++i)
            {
                const Point p=surface[j*W+i];
                const float mid=p.y-(p-rail.Origin).Dot(rail.Across)/rail.Across.y;
                const float w=rail.Width(p);
                lo=std::max(lo,mid-w-spacing*i);
                hi=std::min(hi,mid+w+spacing*(W-1-i));
            }
            float last=lo-spacing;
            for (int i=0;i<W;++i)
            {
                const int k=j*W+i;
                Point& p=surface[k];
                last=std::clamp(p.y,last+spacing,std::max(last+spacing,hi-spacing*(W-1-i)));
                if (p.y==last) continue;
                // The new lateral position may meet a different sleeve,
                // boot or tunic panel. Recheck the back limit without
                // drawing free material up under an optional pack.
                const Point before=p;
                p.y=last;
                Project(p,f,sleeveBack,-Rest[k].z);
                p.x=std::min(p.x,before.x);
                if (prior) prior[k]=prior[k]+(p-before);
            }
        }
    }

    Point Seam(int i,const Frame& f,double weight) const
    {
        Point p=Rest[i];
        p.z+=float(f.Rise(p.x,p.y,weight));
        const auto* support=f.Collar ? f.Collar : f.Shirt;
        if (support) p.x=std::min(p.x,support->Behind(p.y,p.z,f.Separation));
        return f.FromShoulders(p);
    }

    // Transfer a free sample into the new frame. Large cuts in yaw sweep
    // the body past the cloth in bounded arcs rather than projecting
    // a point from the opposite side straight through the torso. Each
    // fraction of the displacement is expressed in its destination basis.
    // A render may have no solve. Retain the unwrapped signed remainder,
    // rather than reducing two same-direction turns to a small reverse turn.
    static double SplitTurn(double& pending,double delta,double tail,bool solved,bool reset)
    {
        const double total=reset ? 0. : pending+delta;
        pending=solved ? delta*tail : total;
        return total;
    }

    struct Passage
    {
        float Cos=1.f, Sin=0.f;
        static constexpr float MaxArc=.2618f;
        int Count=1;
        Point Shift[48];
        Passage(float angle,Point travel)
        {
            Count=std::clamp(int(std::ceil(std::abs(angle)/MaxArc)),1,48);
            const float arc=angle/float(Count);
            Cos=std::cos(arc);
            Sin=std::sin(arc);
            Shift[Count-1]=travel*(1.f/float(Count));
            for (int i=Count-2;i>=0;--i) Shift[i]=Shift[i+1].Turn(Cos,-Sin);
        }
        Point Carry(Point p,const Frame& f,float bound,float depth) const
        {
            for (int i=0;i<Count-1;++i)
            {
                p=p.Turn(Cos,Sin)-Shift[i];
                Cloth::Project(p,f,bound,depth);
            }
            return p.Turn(Cos,Sin)-Shift[Count-1];
        }
    };

    // A loaded pack already holds the upper sheet against the torso.
    // Leave that contact model and discontinuous multi-arc sweeps alone.
    static float TurnLoad(const Frame& f)
    {
        const float arc=std::abs(f.YawRate*Step);
        if (f.Pack || !f.Aerodynamics || arc>Passage::MaxArc) return 0.f;
        return std::clamp((arc-.04f)/.06f,0.f,1.f);
    }

    // The animation can run ahead of the fixed cloth clock. Project
    // the submitted surface only. Do not turn a display correction into
    // movement on the next solve.
    void BetweenSteps(const Frame& f,Grid& surface,float angle=0.f,Point travel={},
                      float fraction=1.f,const Grid* from=nullptr) const
    {
        const float phase=std::clamp(fraction,0.f,1.f);
        const float hold=from ? 1.f-phase : 0.f;
        // Match the basis used for the display snapshot. Apply any change
        // of heading or speed since the solve, including zero-step reversals.
        const float carried=from ? phase*TurnLoad(f) : 0.f;
        const Passage pass(angle-carried*(Step*f.YawRate),travel-f.Velocity*(Step*carried));
        const bool moving=angle!=0.f || travel.Square()>0.f || hold>0.f || carried>0.f;
        const float bound=f.SleeveBack();
        bool changed=moving;
        for (int k=0;k<N;++k)
        {
            Point p=Position[k];
            if (k<W)
            {
                p=Seam(k,f,FittedEase==f.RearEase ? PinWeights[k] :
                    Frame::CapWeight(Rest[k].x,Rest[k].y,f.RearEase));
                changed|=p.y!=Position[k].y;
            }
            else if (moving)
            {
                // Blend completed shapes before live contact projection.
                // The seam above still follows the live shoulders.
                if (hold>0.f) p=p+((*from)[k]-p)*hold;
                p=pass.Carry(p,f,bound,-Rest[k].z);
                Project(p,f,bound,-Rest[k].z);
                const Point pin=surface[k%W];
                p=pin+(p-pin).Limit(Tether[k]);
                Project(p,f,bound,-Rest[k].z);
            }
            else if (f.Pack && p.z>f.Hips.z+2.f && std::abs(p.y)<18.f)
            {
                // Equip can arrive on a zero-step render. Project the same
                // loaded panel without touching the Verlet history.
                Project(p,f,bound,-Rest[k].z);
            }
            else
            {
                p.x=std::min(p.x,f.BackLimit(p.y,p.z));
                if (p.z>-87.f && p.x>=bound)
                    for (const auto& sleeve:f.Sleeves) p.x=sleeve.Clearance(p,p.x);
            }
            p.z=std::max(p.z,f.Floor+2.f);
            if (f.Boots && p.z<f.Hips.z+18.f)
                for (const auto& boot:f.Shins) p.x=boot.Clearance(p,p.x);
            surface[k]=p;
            changed|=p.x!=Position[k].x || p.z!=Position[k].z;
        }
        if (f.Rail.Active) Tuck(surface,nullptr,f,bound);
        if ((changed || f.Rail.Active) && f.Aerodynamics)
            SeparateLayers(surface,nullptr,f,bound,!moving && f.Pack);
        if (f.Chair) ClearChair(surface,nullptr,f);
    }

    // Stack the free hem above the cushion on contact. Clip both Verlet
    // samples so leaving the chair cannot launch a compressed fold. A
    // conflicting fitted shirt takes precedence over the backrest.
    static void ClearChair(Grid& surface,Point* prior,const Frame& f)
    {
        for (int k=W;k<N;++k)
        {
            Point& p=surface[k];
            const float above=std::max(0.f,p.z-f.Floor-52.f);
            const float wall=f.ChairX+f.ChairSlope*p.y-above*above*.16f;
            if (p.x>=wall) continue;
            const Point before=p;
            p.z=std::max(p.z,f.Floor+2.f+.66f*(H-1-k/W));
            p.x=std::min(wall,f.BackLimit(p.y,p.z));
            if (prior)
            {
                Point v=before-prior[k];
                const Point n{1.f,-f.ChairSlope,0.f};
                v=v-n*(std::min(0.f,v.Dot(n))/n.Square());
                prior[k]=p-v.Limit(3.f)*.48f;
            }
        }
    }

    // Imposing the pack constraint is a change in available space.
    // Move both Verlet samples together only inside the loaded panel.
    // Preserve the free skirt, wake phase, moisture and previous momentum.
    void FitPack(const Frame& f)
    {
        if (!f.Pack) return;
        const float bound=f.SleeveBack();
        for (int k=W;k<N;++k)
        {
            Point& p=Position[k];
            if (p.z<=f.Hips.z+2.f || std::abs(p.y)>=18.f) continue;
            const Point before=p;
            Project(p,f,bound,-Rest[k].z);
            Previous[k]=Previous[k]+(p-before);
        }
    }

    void SeparateFolds(const Frame& f,float sleeveBack)
    {
        SeparateLayers(Position,Previous.data(),f,sleeveBack);
    }

    // A single pinched triangle can pull an entire row toward the row
    // above it. Repeating that down the sheet can move the hem by half a
    // metre in one step. First let the high end of the offending edge
    // yield into available depth. Keep the original signed-area checks.
    void EaseEdge(Grid& surface,Point* prior,const Frame& f,float bound,int base,float load) const
    {
        for (int direction : {-1,1})
        for (int i=1;i<W;++i)
        {
            const int k=base+(direction>0 ? i : W-i);
            const Point left=surface[k-1], right=surface[k];
            const float rise=direction*(Height(right)-Height(left));
            if (rise<=.001f) continue;
            const float width=.75f*(right.y-left.y);
            // For either triangle, signed area is width * drop + lateral
            // shift * height change. Limit the opposing slope first.
            float allowed=rise;
            const float shift=right.y-surface[k-W].y;
            if (direction*shift<0.f)
                allowed=std::min(allowed,width*(Height(surface[k-W])-Height(right))/std::abs(shift));
            if (base+W<N)
            {
                const Point below=surface[k+W-1];
                const float next=below.y-left.y;
                // The next strip still has to settle. Reserve most of its
                // current drop for the final contact and separation pass.
                if (direction*next<0.f)
                    allowed=std::min(allowed,width*std::max(Gap,.30f*(Height(left)-Height(below)))/std::abs(next));
            }
            const float request=load*std::min(5.f,rise-allowed);
            if (request<.0001f) continue;
            const int index=direction>0 ? k : k-1;
            Point& p=surface[index];
            const Point before=p;
            // A drop D along the tilted normal consumes D / sqrt(1+slope^2)
            // of tether. Do not spend length needed by the floor or yoke.
            const float slack=Tether[index]-std::sqrt((p-surface[index%W]).Square());
            const float room=std::min(1.24f*slack,(p.z-(f.Floor+2.f))*(1.f+Slope*Slope));
            if (room<=0.f) continue;
            const float drop=std::min(request,room);
            const float down=drop/(1.f+Slope*Slope);
            p.z-=down;
            p.x-=(drop-down)/Slope;
            Project(p,f,bound,-Rest[index].z);
            if (prior) prior[index]=prior[index]+(p-before);
        }
    }

    void SeparateLayers(Grid& surface,Point* prior,const Frame& f,float sleeveBack,bool staticPack=false) const
    {
        const float load=TurnLoad(f);
        // Project each strip only where a triangle threatens to go
        // edge-on in this tilted plane. The upper row is already final.
        for (int j=1;j<H;++j)
        {
            const int base=j*W;
            Point* row=surface.data()+base;
            const Point* upper=row-W;
            for (int i=0;i<W;++i)
            {
                row[i].z=std::max(row[i].z,f.Floor+2.f);
                if (Unstack(row[i],upper[i],f.Floor+2.f)) Project(row[i],f,sleeveBack,-Rest[base+i].z);
                if (f.Pack) ClearPackFold(row[i],upper[i],f,sleeveBack,-Rest[base+i].z,staticPack);
            }
            if (load>0.f) EaseEdge(surface,prior,f,sleeveBack,base,load);
            for (int pass=0;pass<3;++pass)
            {
                float shear=1.f;
                for (int i=1;i<W;++i)
                {
                    const Point a=upper[i-1], b=upper[i], c=row[i-1], d=row[i];
                    const float w=b.y-a.y, left=Height(a)-Height(c), right=Height(b)-Height(d);
                    if (w<=0.f || left<=0.f || right<=0.f) { shear=0.f; break; }
                    const float lossL=(a.y-c.y)*(Height(b)-Height(a));
                    const float lossR=(c.y-a.y)*right-(d.y-b.y)*(Height(b)-Height(c));
                    if (lossL>.82f*w*left) shear=std::min(shear,.81f*w*left/lossL);
                    if (lossR>.82f*w*right) shear=std::min(shear,.81f*w*right/lossR);
                }
                if (shear==1.f) break;
                // A lateral correction may touch a different sleeve.
                // Recheck the strip, aligning it only as a last resort.
                if (pass==2) shear=0.f;
                for (int i=0;i<W;++i)
                {
                    Point& p=row[i];
                    const Point before=p;
                    p.y=upper[i].y+shear*(p.y-upper[i].y);
                    Project(p,f,sleeveBack,-Rest[base+i].z);
                    if (f.Pack) ClearPackFold(p,upper[i],f,sleeveBack,-Rest[base+i].z,staticPack);
                    if (prior) prior[base+i]=prior[base+i]+(p-before);
                }
            }
        }
    }

    void Advance(const Frame& f, bool initialFit=false, Point extraTravel={}, Grid* from=nullptr)
    {
        const float angle=Step*f.YawRate;
        const Passage transit(angle,f.Velocity*Step+extraTravel);
        const float load=TurnLoad(f);
        // Reserve the existing 3.5% strain allowance for resolving folds.
        const float reserve=1.f+.035f*load;
        const float c=transit.Count==1 ? transit.Cos : std::cos(angle);
        const float s=transit.Count==1 ? transit.Sin : std::sin(angle);
        const float sleeveBack=f.SleeveBack();
        if (FittedEase!=f.RearEase)
        {
            for (int i=0;i<W;++i)
                PinWeights[i]=Frame::CapWeight(Rest[i].x,Rest[i].y,f.RearEase);
            FittedEase=f.RearEase;
        }
        for (int i=0;i<W;++i) Position[i]=Seam(i,f,PinWeights[i]);
        if (f.Aerodynamics) AirPressure(f,c,s);
        // Once the wearer stops, ease displaced pleats toward their cut
        // depth. A squat can otherwise leave the skirt folded onto itself
        // long after the load comes off. Fade out under airflow or movement.
        if (f.Pack) UnloadTime=3.f;
        else if (UnloadTime>0.f) UnloadTime=std::max(0.f,UnloadTime-Step);
        const float calm=f.Aerodynamics && UnloadTime>0.f && !f.Pack && !f.Chair && !f.Rail.Active ?
            std::min(1.f,UnloadTime)*
            std::max(0.f,1.f-(f.Wind.Square()+f.Velocity.Square())/(90.f*90.f)-std::abs(f.YawRate)) : 0.f;
        for (int k=W;k<N;++k)
        {
            const float v=float(k/W)/(H-1);
            const float wet=Moisture[k];
            const float underwater=std::clamp((f.Sea-Position[k].z)*.12f,0.f,1.f);
            const Point p=transit.Carry(Position[k],f,sleeveBack,-Rest[k].z);
            // During rapid turns blend the two completed local shapes.
            // Carrying a full step of rotation into an already compressed
            // display strip can repeat the shear collapse. Physical inertia
            // still uses the full world-space displacement p below.
            if (from) (*from)[k]=load==0.f ? p : load==1.f ? Position[k] : p+(Position[k]-p)*load;
            const Point velocity=(Position[k]-Previous[k]).Turn(c,s)*(1.f/Step);
            const float gust=f.Gust+(f.HemGust-f.Gust)*v;
            const Point slip=f.Wind*(.58f+.64f*gust)-velocity;
            const float pressure=std::min(3.5f,.42f+.00245f*std::abs(slip.x))*f.Catch/(1+1.45f*wet);
            Point air={slip.x,slip.y*.62f,slip.z*.53f};
            const Point drag=(f.Aerodynamics ? AirLoad[k] : (air*pressure).Limit(2450.f))*(1-underwater)+
                (f.Current-velocity).Limit(460.f)*(8.f*underwater);
            // Gravity hangs the skirt. Keep the shoulder crease and let
            // the pleats recover gently when the air is still.
            const float collar=std::max(0.f,1.f-3.5f*v);
            const float quiet=std::max(0.f,1.f-slip.Square()/(f.Aerodynamics ? 112000.f : 160000.f));
            const float recovery=f.Aerodynamics ? 34.f*collar*collar+52.f*quiet*quiet : 10.f+38.f*(1-v)*(1-v)+46.f*quiet+24.f*quiet*quiet;
            Point fold=(Rest[k]-p)*recovery;
            fold.x+=calm*quiet*quiet*(Rest[k].x-p.x)*52.f*v*(1.f-underwater);
            const Point gravity={0,0,-980.f+1090.f*underwater};
            const float friction=f.Aerodynamics ? 1.95f-.87f*v : 2.65f;
            Point damping=(f.Velocity-velocity)*(friction+1.55f*wet+(f.Aerodynamics ? 5.3f : 4.f)*quiet*quiet);
            // As the cut approaches horizontal its projected area to
            // vertical motion increases. Dissipate upward recoil on landing.
            const float lift=std::clamp((p.z-Rest[k].z)/std::max(6.f,-Rest[k].z),0.f,1.f);
            damping.z+=std::min(0.f,f.Velocity.z-velocity.z)*((f.Aerodynamics ? 5.f : 13.f)*lift);
            // Dissipate fast lateral motion across the runner's wake.
            // Low-speed folds feel little resistance. Air pressure and
            // the individual point velocities still drive the free edge.
            const float sway=velocity.Dot(f.AcrossRun);
            damping=damping-f.AcrossRun*(sway*std::min(38.f,.0625f*std::abs(sway))*v);
            Previous[k]=p;
            Position[k]=p+velocity.Limit(1750.f)*Step+(drag+fold+gravity+damping)*(Step*Step);
        }
        const float pressing=std::clamp((f.Wind.x-f.Velocity.x)/480.f,0.f,1.f);
        const float width=.12f+.05f*pressing;
        for (int pass=0;pass<4;++pass)
        {
            for (int i=0;i<Count;++i)
            {
                const Thread& link=Threads[(pass&1) ? Count-i-1 : i];
                if (link.b<W) continue;
                Point& a=Position[link.a];
                Point& b=Position[link.b];
                const Point d=b-a;
                const float length=std::sqrt(std::max(.0001f,d.Square()));
                // Preserve warp and weft. Give the lower folds room to
                // bend and shear without softening the sewn attachment.
                const float strength=f.Aerodynamics ? link.loose : link.strength;
                const Point delta=d*((1-link.length/length)*strength*(link.a<W ? 1.f : .5f));
                if (link.a>=W) a=a+delta;
                b=b-delta;
            }
            // Long-range strain limits keep a free corner from stretching
            // several times its cut length in rapid compound rotations.
            // Work from each row's center to both edges to avoid
            // imparting a lateral impulse just from scanning left to right.
            for (int index=W;index<N;++index)
            {
                const int pair=index%W;
                const int side=(pair&1) ? -1 : 1;
                const int k=f.Aerodynamics ? index-pair+W/2+side*((pair+1)/2) : index;
                const Point anchor=Position[k%W];
                Position[k]=anchor+(Position[k]-anchor).Limit(load>0.f ? Tether[k]/reserve : Tether[k]);
                // The folded yoke resists bending back over the neck.
                // Limit the angle relative to the sewn edge, allowing more
                // freedom towards the hem. Floor contact takes precedence.
                // A sleeve can pull the seam up without lifting the whole
                // rear skirt over the belt. Fade the extra allowance with
                // drop, restoring the rest limit below the knee.
                const float ease=.125f*std::max(0.f,90.f+Rest[k].z);
                const float origin=std::min(anchor.z,Rest[k%W].z+ease);
                const float length=origin-Rest[k].z;
                const float rise=origin-.21f*length-.38f*std::min(20.f,length);
                Position[k].z=std::min(Position[k].z,rise);
                if (f.Aerodynamics)
                {
                    if (pair)
                    {
                        const float gap=(Rest[k].y-Rest[k-side].y)*width;
                        const float limit=Position[k-side].y+gap;
                        Position[k].y=side>0 ? std::max(Position[k].y,limit) : std::min(Position[k].y,limit);
                    }
                }
                const float before=Position[k].x;
                if (f.Aerodynamics)
                {
                    Position[k].z=std::max(Position[k].z,f.Floor+2.f);
                    Unstack(Position[k],Position[k-W],f.Floor+2.f);
                }
                const float unfolded=Position[k].x;
                Project(Position[k],f,sleeveBack,-Rest[k].z);
                if (f.Aerodynamics && pass==3)
                {
                    // Layer separation is not a moving elbow. Remove
                    // only its projection from the integrated velocity.
                    if (Position[k].x<unfolded)
                        Previous[k].x=Position[k].x-f.Velocity.x*Step;
                    else if (unfolded<before)
                        Previous[k].x+=unfolded-before;
                }
            }
        }
        if (f.Rail.Active) Tuck(Position,Previous.data(),f,sleeveBack);
        if (f.Aerodynamics) SeparateFolds(f,sleeveBack);
        if (f.Chair) ClearChair(Position,Previous.data(),f);
        // The initial collision projection fits the pattern over the current
        // body. It is not travel over 1/90 s. Start from rest in this pose.
        if (initialFit) Previous=Position;
    }
};
}
