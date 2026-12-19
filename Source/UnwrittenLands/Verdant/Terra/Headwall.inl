// Included inside Terra::Valley::Terrain::Build. Only the independent
// high-shoulder revision calls this pass after the normal dry solve.
namespace Beds
{
struct Cut
{
    double Base;
    int Previous,Mm,Down;
    double Z() const {return Base+.1*(Previous+Mm);}
};

inline bool Interior(const Mask& mask,int i,int j)
{
    if (i<2 || j<2 || i>Cells-2 || j>Cells-2) return false;
    for (int y=j-2;y<j+2;++y)
    for (int x=i-2;x<i+2;++x)
        if (!mask[x+Cells*y]) return false;
    return true;
}

// Follow the exposed section and the cross-joints already used by the
// ground. A plucked recess has a steep rear face and a long worn lip.
// Phase bends with local relief, while strength follows actual substrate.
inline int Profile(const World& w,const Cove::Point& p,double z)
{
    using Coast::Ramp;
    if (z<=11. || (p.X>=-16 && p.X<=68 && std::abs(p.Y)<=12)) return 0;
    const auto b=Weights(p.X,p.Y);
    const auto field=[&](auto member){return b.Mix(w.Nodes[b.A].*member,w.Nodes[b.B].*member,w.Nodes[b.C].*member);};
    const double x=p.X,y=p.Y;
    const double exposure=Ramp(.18,.78,field(&Node::Bedrock));
    const double rock=Ramp(11.,22.,z)*Ramp(24.,38.,field(&Node::ChannelM))*
        (.22+.78*exposure)*(.66+.65*field(&Node::Hardness));
    if (!rock) return 0;
    const auto& f=w.Field;
    const double fold=f.Noise(x+.32*y,y,24.,18231);
    const double plane=z-.118*y+.09*x+1.37*fold;
    const double joint=x+.32*y-.17*z+2.7*fold;
    const double dip=plane/8.3+.17*f.Noise(joint,plane,13.,18232);
    const double band=dip-std::floor(dip);
    const double lip=1.8*(Ramp(.14,.42,band)-band)-.28;
    const double split=std::abs(f.Noise(joint,.33*plane,7.6,18233));
    const double chute=1.-Ramp(.045,.33,split);
    const double shoulder=f.Noise(joint,.48*plane,12.,18234);
    const double offset=(1.48*lip+.97*shoulder-.92*chute)*rock;
    return int(std::round(1000.*std::clamp(offset,-1.8,1.65)));
}

// Measure the steepest descent from a talus seat over this triangle.
// The gradient lies inside the sector or the maximum is on an edge.
// Older bare facets may be steeper. Never steepen an existing unstable
// sector, and do not push a stable deposit past its repose tangent.
inline double DrainAngle(const Cove::Point& a,const Cove::Point& b,const Cove::Point& c,
                         double base,double u,double v)
{
    const double bx=b.X-a.X,by=b.Y-a.Y,cx=c.X-a.X,cy=c.Y-a.Y;
    const double det=bx*cy-by*cx;
    const double x=((base-u)*cy-(base-v)*by)/det;
    const double y=((base-v)*bx-(base-u)*cx)/det;
    if ((x*cy-y*cx)*det>=0. && (bx*y-by*x)*det>=0.) return .01*std::hypot(x,y);
    return .01*std::max({0.,(base-u)/std::hypot(bx,by),(base-v)/std::hypot(cx,cy)});
}

inline bool Talus(const World& w,const Cove::Point& a,const Cove::Point& b,const Cove::Point& c,
                  const Cut& x,const Cut& y,const Cut& z)
{
    if (a.Index>=Count || w.Nodes[a.Index].TalusM<=0.f) return true;
    const double limit=std::max(.62,DrainAngle(a,b,c,x.Base,y.Base,z.Base));
    return DrainAngle(a,b,c,x.Z(),y.Z(),z.Z())<=limit+1.e-9;
}

// Sample the four surrounding profiles with shared cardinal slopes.
// This removes the preferred direction of the coarse triangle diagonal.
// Blend an abraded shoulder into a shorter lee fracture where the joint
// crosses soft layers. The final limiter still owns drainage and grade.
inline int Shear(const World& w,const Cove::Point& p,double z,int previous)
{
    using Coast::Ramp;
    const auto b=Weights(p.X,p.Y);
    const auto field=[&](auto member){return b.Mix(w.Nodes[b.A].*member,w.Nodes[b.B].*member,w.Nodes[b.C].*member);};
    const double bare=Ramp(.23,.74,field(&Node::Bedrock))*(1.-Ramp(.06,.39,field(&Node::TalusM)));
    const double cover=bare*Ramp(7.,15.,z)*Ramp(19.,32.,field(&Node::ChannelM));
    if (cover<=0.) return 0;
    const double x=p.X,y=p.Y;
    const int i=(p.X+Half)/Step,j=(p.Y+Half)/Step;
    const double u=(x-X(Index(i,j)))/Step,v=(y-Y(Index(i,j)))/Step;
    const auto cubic=[](double a,double c,double d,double e,double t)
    {
        return c+.5*t*(d-a+t*(2.*a-5.*c+4.*d-e+t*(3.*(c-d)+e-a)));
    };
    const auto along=[&](int dy)
    {
        const int k=Index(i,j+dy);
        return .01*cubic(w.HeightCm(k-1),w.HeightCm(k),w.HeightCm(k+1),w.HeightCm(k+2),u);
    };
    const double rounded=cubic(along(-1),along(0),along(1),along(2),v);
    const double fold=w.Field.Noise(x+.32*y,y,31.,18350);
    const double joint=x+.32*y-.17*rounded+3.6*fold;
    const double plane=rounded-.118*y+.09*x+1.4*fold;
    const double cut=std::abs(w.Field.Noise(joint,.38*plane,12.,18351));
    const double rib=w.Field.Noise(joint,.43*plane,6.2,18354);
    const double hard=field(&Node::Hardness);
    const double band=plane/6.6+.19*w.Field.Noise(joint,plane,9.,18355);
    const double f=band-std::floor(band);
    const double bed=Ramp(.055,.30,f)-f;
    const double rock=.45+.68*hard;
    const double block=rock*(.78*rib+1.45*bed-.73*(1.-Ramp(.01,.27,cut)));
    const double target=.94*(rounded-z)+block;
    return int(std::round(cover*(1000.*target-previous)));
}

inline bool Carve(const World& w,int west,int south,const Mask& mask,Cove::Change& change,
                  double walk,Counts& cost,bool tors)
{
    // The 4 m control is unchanged. If an interior anchor moves, the
    // final mesh references one new point there. The original remains
    // available for the boulder tests and material interpolation.
    constexpr int side=Cells+1;
    std::array<int,side*side> anchor{};
    std::vector<Cut> cuts;
    cuts.reserve(change.Points.size());
    bool any=false;
    for (auto& p:change.Points)
    {
        const auto b=Weights(p.X,p.Y);
        const double z=b.Mix(w.HeightCm(b.A),w.HeightCm(b.B),w.HeightCm(b.C));
        const int prev=int(std::round(10.*(p.Zcm-z)));
        int mm=tors?Shear(w,p,z*.01,prev):Profile(w,p,z*.01);
        if (p.Index<change.Id.Vertices)
        {
            const int i=(p.X-west)/Step,j=(p.Y-south)/Step;
            if ((tors && w.Nodes[p.Index].TalusM>0.f) || z<1800. || w.Nodes[p.Index].Bedrock<.45f || !Interior(mask,i,j)) mm=0;
            if (mm) anchor[i+j*side]=int(cuts.size())+1;
        }
        mm=std::clamp(mm,-1800-prev,1800-prev);
        any|=mm!=0;
        cuts.push_back({z,prev,mm,int(cuts.size())});
    }
    if (!any) return true;
    const auto& f=change.Indices;
    for(int k=0;k<int(f.size());k+=3)
    for(int j=0;j<3;++j)
    {
        auto& a=cuts[f[k+j]];
        for(int i=0;i<3;++i)
            if (cuts[f[k+i]].Base<cuts[a.Down].Base) a.Down=f[k+i];
    }

    // Use the same routed diagonals as Valley::Connect. The two-cell
    // margin includes every receiver which can see a changed anchor.
    Erosion::Grid coarse(side*side);
    // Apply a common cutback once per iteration. The order and number
    // of incident triangles must not independently erode the same lip.
    std::vector<unsigned char> shrink(tors?cuts.size():0);
    bool stable=false;
    for(int pass=0;pass<(tors?24:14) && !stable;++pass)
    {
        stable=true;
        const auto reduce=[&](Cut& a)
        {
            if (!a.Mm) return;
            if (tors && pass<10) shrink[&a-cuts.data()]=1;
            else a.Mm/=2;
            stable=false;
        };
        for (int j=0;j<side;++j)
        for (int i=0;i<side;++i)
        {
            const int l=i+j*side;
            const int k=Index((west+Half)/Step+i,(south+Half)/Step+j);
            coarse[l].Z=anchor[l]?cuts[anchor[l]-1].Z():w.HeightCm(k);
        }
        Erosion::Route<side,true>(coarse);
        for (int j=1;j<Cells;++j)
        for (int i=1;i<Cells;++i)
        {
            const int l=i+j*side,k=Index((west+Half)/Step+i,(south+Half)/Step+j);
            const int to=coarse[l].To;
            const int next=Index((west+Half)/Step+(l+to)%side,(south+Half)/Step+(l+to)/side);
            if (next==w.Nodes[k].Receiver) continue;
            for(int y=j-1;y<=j+1;++y)
            for(int x=i-1;x<=i+1;++x)
                if (anchor[x+y*side]) reduce(cuts[anchor[x+y*side]-1]);
        }
        for (auto& a:cuts)
        {
            auto& b=cuts[a.Down];
            if (a.Base>b.Base && a.Z()<=b.Z()) {reduce(a);reduce(b);}
        }
        for (int k=0;k<int(f.size());k+=3)
        {
            auto& p=cuts[f[k]];auto& q=cuts[f[k+1]];auto& r=cuts[f[k+2]];
            if (!p.Mm && !q.Mm && !r.Mm) continue;
            const auto& a=change.Points[f[k]];
            const auto& b=change.Points[f[k+1]];
            const auto& c=change.Points[f[k+2]];
            const int u=b.X-a.X,v=b.Y-a.Y,x=c.X-a.X,y=c.Y-a.Y;
            const double inv=.01/(x*v-u*y);
            const double gx=inv*((r.Base-p.Base)*v-(q.Base-p.Base)*y);
            const double gy=inv*((q.Base-p.Base)*x-(r.Base-p.Base)*u);
            const double tx=inv*((r.Z()-p.Z())*v-(q.Z()-p.Z())*y);
            const double ty=inv*((q.Z()-p.Z())*x-(r.Z()-p.Z())*u);
            const double old=std::hypot(gx,gy),grade=std::hypot(tx,ty);
            if ((old<=walk)==(grade<=walk) && std::abs(grade-walk)>.0001 &&
                std::hypot(tx-gx,ty-gy)<=(old<=walk?.13:1.48) && gx*tx+gy*ty>0. &&
                (!tors || (Talus(w,a,b,c,p,q,r) && Talus(w,b,c,a,q,r,p) && Talus(w,c,a,b,r,p,q)))) continue;
            reduce(p);reduce(q);reduce(r);
        }
        if (tors && pass<10)
            for (size_t i=0;i<cuts.size();++i)
                if (shrink[i]) {cuts[i].Mm/=2;shrink[i]=0;}
    }
    if (!stable) return false;
    int added=0;
    for (int i=0;i<int(cuts.size());++i)
    {
        const auto& s=cuts[i];
        auto& p=change.Points[i];
        const bool original=p.Index<change.Id.Vertices;
        if (!original || s.Mm) p.Index=change.Id.Vertices+added++;
        if (!s.Mm) continue;
        p.Zcm=s.Z();
        const int total=s.Previous+s.Mm;
        cost.Changed+=int(total!=0)-int(s.Previous!=0);
        cost.Shape=Coast::Scramble(cost.Shape^Coast::U32((p.X+512)*1024+p.Y+512));
        cost.Shape=Coast::Scramble(cost.Shape^Coast::U32(total));
    }
    change.Added=added;
    return true;
}
}
