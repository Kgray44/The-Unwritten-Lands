template<class Ground>
static double SupportedRim(const Coast::StoneSite& s,double pitch,const Ground& bed)
{
    const double yaw=s.Yaw*std::numbers::pi/180.,roll=s.Roll*std::numbers::pi/180.;
    const double centre=bed(s.X,s.Y)-.15*s.Scale;
    auto transform=[&](V::Footing::Point p)
    {
        const double right=p.Y*s.ScaleY*std::cos(roll)+p.Z*s.ScaleZ*std::sin(roll);
        return V::Footing::Point{s.X+p.X*s.Scale*std::cos(yaw)-right*std::sin(yaw),
            s.Y+p.X*s.Scale*std::sin(yaw)+right*std::cos(yaw),
            centre+p.Z*s.ScaleZ*std::cos(roll)-p.Y*s.ScaleY*std::sin(roll)};
    };
    auto a=transform(V::Footing::Rim[17]);
    double depth=1.e6;
    for (auto p:V::Footing::Rim)
    {
        const auto b=transform(p);
        auto check=[&](double t)
        {
            depth=std::min(depth,bed(std::lerp(a.X,b.X,t),std::lerp(a.Y,b.Y,t))-std::lerp(a.Z,b.Z,t));
        };
        check(1.);
        for (int axis=0;axis<3;++axis)
        {
            const double u=(axis==0?a.X:axis==1?a.Y:a.X+a.Y)/pitch;
            const double v=(axis==0?b.X:axis==1?b.Y:b.X+b.Y)/pitch;
            for (double line=std::floor(std::min(u,v))+1.;line<std::max(u,v);++line)
                check((line-u)/(v-u));
        }
        a=b;
    }
    return depth;
}

// Reconstruct the Creek.cpp node precision and BedAt split around each
// retained stream obstacle. These sites are well upstream of the extension.
static double Seated(const V::World& w,const Coast::Rill& river,const Coast::StoneSite& s)
{
    auto node=[&](int i,int j)
    {
        double x=i*river.Pitch,y=j*river.Pitch;
        auto v=river.Vertex(w.Field,x,y,w.At(x,y)->ElevationM);
        return .01*double(float(100.*(v.Bed+v.Depth))-float(100.*v.Depth));
    };
    auto bed=[&](double x,double y)
    {
        const auto f=Coast::RillFace(x/river.Pitch,y/river.Pitch);
        return f.At(node(f.X,f.Y),node(f.X+f.Step,f.Y),node(f.X,f.Y+f.Step));
    };
    const double yaw=s.Yaw*std::numbers::pi/180.,roll=s.Roll*std::numbers::pi/180.;
    const double centre=bed(s.X,s.Y)-.15*s.Scale;
    auto transform=[&](V::Footing::Point p)
    {
        const double right=p.Y*s.ScaleY*std::cos(roll)+p.Z*s.ScaleZ*std::sin(roll);
        return V::Footing::Point{s.X+p.X*s.Scale*std::cos(yaw)-right*std::sin(yaw),
            s.Y+p.X*s.Scale*std::sin(yaw)+right*std::cos(yaw),
            centre+p.Z*s.ScaleZ*std::cos(roll)-p.Y*s.ScaleY*std::sin(roll)};
    };
    auto a=transform(V::Footing::Rim[17]);
    double depth=1.e6;
    for (auto p:V::Footing::Rim)
    {
        const auto b=transform(p);
        auto check=[&](double t)
        {
            depth=std::min(depth,bed(std::lerp(a.X,b.X,t),std::lerp(a.Y,b.Y,t))-std::lerp(a.Z,b.Z,t));
        };
        check(1.);
        for (int axis=0;axis<3;++axis)
        {
            const double u=(axis==0?a.X:axis==1?a.Y:a.X+a.Y)/river.Pitch;
            const double v=(axis==0?b.X:axis==1?b.Y:b.X+b.Y)/river.Pitch;
            for (double line=std::floor(std::min(u,v))+1.;line<std::max(u,v);++line)
                check((line-u)/(v-u));
        }
        a=b;
    }
    return depth;
}
