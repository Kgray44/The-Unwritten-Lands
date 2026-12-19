// 118-WildwoodWalkCorriesA. Measure physical exposure at fixed recorded
// eyes. These terrain-only rays ignore occluders and water shading.
struct Station
{
    Vec Eye; // cm
    double Pitch,Yaw;
    Vec Direction(double px,double py,double fov=83.) const
    {
        // BookRoute.cpp specifies 83 degrees at both detached eyes.
        // Use the same reference lens for the recorded pawn position.
        const double focal=640./std::tan(fov*std::numbers::pi/360.);
        const double u=(px-640.)/focal,v=(360.-py)/focal;
        const double pitch=Pitch*std::numbers::pi/180.,yaw=Yaw*std::numbers::pi/180.;
        const double x=std::cos(pitch)-v*std::sin(pitch);
        return {x*std::cos(yaw)-u*std::sin(yaw),x*std::sin(yaw)+u*std::cos(yaw),
            std::sin(pitch)+v*std::cos(pitch)};
    }

    // Visit cells in order. Intersect the final indexed triangles,
    // then cross-check primitive ID, contact plane and parent weights.
    struct Intersection {int Slot;double Distance;};
    std::optional<Intersection> First(std::span<const Vec> p,std::span<const int> f,
                                     std::span<const int> cells,Vec d) const
    {
        const auto& e=Eye;
        double start=0.;
        for(int step=0;step<512;++step)
        {
            auto owner=[&](double q,double rate){return int(std::floor((q+(start+1.e-7)*rate)/400.));};
            const int i=owner(e.X,d.X),j=owner(e.Y,d.Y);
            if (i< -120 || j< -120 || i>=120 || j>=120) break;
            const auto edge=[](double q,double rate,int k){
                return rate==0.?1.e9:((k+int(rate>0.))*400.-q)/rate;};
            const double end=std::min(edge(e.X,d.X,i),edge(e.Y,d.Y,j));
            const int cell=(j+128)*256+i+128;
            double best=1.e9;
            int slot=-1;
            for (int k=cells[cell];k<cells[cell+1];k+=3)
            {
                const auto& a=p[f[k]];const auto& b=p[f[k+1]];const auto& c=p[f[k+2]];
                const Vec u{b.X-a.X,b.Y-a.Y,b.Z-a.Z},v{c.X-a.X,c.Y-a.Y,c.Z-a.Z};
                const Vec normal{v.Y*u.Z-v.Z*u.Y,v.Z*u.X-v.X*u.Z,v.X*u.Y-v.Y*u.X};
                const double denominator=normal.X*d.X+normal.Y*d.Y+normal.Z*d.Z;
                if (denominator>=0.) continue;
                const double t=(normal.X*(a.X-e.X)+normal.Y*(a.Y-e.Y)+normal.Z*(a.Z-e.Z))/denominator;
                if (t<start || t>end || t>=best) continue;
                const double x=e.X+t*d.X-a.X,y=e.Y+t*d.Y-a.Y;
                const double r=v.X*y-v.Y*x,l=u.Y*x-u.X*y;
                if (r<0. || l<0. || r+l>normal.Z) continue;
                best=t;slot=k;
            }
            if (slot>=0) return Intersection{slot,best};
            start=end;
        }
        return {};
    }

    V::Cove::GroundHit Hit(const Surface& s,const T::Stamp& key,Vec d) const
    {
        const auto hit=First(s.Positions(),s.Indices(),s.CellOffsets(),d);
        assert(hit);
        const auto h=s.SampleCm(key,Eye.X+d.X*hit->Distance,Eye.Y+d.Y*hit->Distance);
        assert(h && h->Slot==hit->Slot && std::abs(h->HeightCm-Eye.Z-hit->Distance*d.Z)<1.e-6);
        return *h;
    }

    void Window(const char* name,const Surface& s,const T::Stamp& id,int left,int top,int right,int bottom,
        int expectedSlope) const
    {
        const auto p=s.Positions();
        const auto f=s.Indices();
        int changed=0,total=0,slope=0,refined=0;
        double maxCm=0.,sum=0.,peak=0.;
        for (int y=top+4;y<bottom;y+=8)
        for (int x=left+4;x<right;x+=8)
        {
            ++total;
            const auto h=Hit(s,id,Direction(x,y));
            if (!h.Refined) continue;
            ++refined;
            const auto dz=[&](int k)
            {
                const int index=f[h.Slot+k];
                const auto m=*s.Material(index);
                return p[index].Z-m.Mix(p[m.A].Z,p[m.B].Z,p[m.C].Z);
            };
            const double lift=std::abs(dz(0)*(1.-h.U-h.V)+dz(1)*h.U+dz(2)*h.V);
            changed+=lift>1.;
            maxCm=std::max(lift,maxCm);
            sum+=lift;
            const auto& a=p[f[h.Slot]];
            const auto& b=p[f[h.Slot+1]];
            const auto& c=p[f[h.Slot+2]];
            const double v=b.Z-a.Z-dz(1)+dz(0),w=c.Z-a.Z-dz(2)+dz(0);
            const auto n=Terra::Ground::Direction{(c.Y-a.Y)*v-(b.Y-a.Y)*w,(b.X-a.X)*w-(c.X-a.X)*v,
                (c.X-a.X)*(b.Y-a.Y)-(b.X-a.X)*(c.Y-a.Y)}.Unit();
            const double angle=std::acos(std::clamp(n.X*h.NX+n.Y*h.NY+n.Z*h.NZ,-1.,1.))*180./std::numbers::pi;
            slope+=angle>2.;
            peak=std::max(peak,angle);
        }
        std::printf("%s probes=%d refined=%d cm>1=%d deg>2=%d mean/max=%.3f/%.3fcm max-angle=%.3f\n",
            name,total,refined,changed,slope,sum/total,maxCm,peak);
        if (expectedSlope<0) assert(refined==0);
        else assert(slope>=expectedSlope && changed>0);
    }
};

static void Windows(const Surface& floor,const T::Stamp& key)
{
    const Station north{{4771.8,346.3,932.86},20.55028,90.};
    const Station bank{{8977.6318,-4409.6169,642.1471},-20.743933,-65.890258};
    const Station walker{{4801.07,6.23,890.38},-72.,12.};
    north.Window("16 apron",floor,key,480,440,960,536,90);
    north.Window("16 upper",floor,key,600,204,960,300,430);
    bank.Window("18 channel",floor,key,480,350,944,414,-1);
    walker.Window("34 foot",floor,key,100,104,880,416,1000);
}
